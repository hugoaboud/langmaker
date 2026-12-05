#pragma once

/*
    The live language server

    A language is written in the editor, and read by the editor as it is written: the server
    reads the manifest of the workspace, compiles the language which is selected out of the
    notations of it, and reads a document of the language with it. The language is compiled
    again whenever one of the files of it changes, so what the editor says of a document is
    what the language says of it as it is, and not as it was when the extension was built.

    The compiler is the module of the extension which reads a language at run time: it is
    written beside the modules of the languages, and loaded as one of them. The documents of
    the language which is selected are read as the live language, so the editor offers its
    diagnostics and the panel of the server shows its tree, until another language is selected
    and the documents are given back.
*/

namespace langmaker::vscode::assets {

    /** `src/live.ts`: the compiler of a language at run time, and the server which keeps it. */
    inline const char* const LIVE_TS = R"TS(import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";

import { EXTENSION } from "./config";
import { ParseError, State, diagnostics_of } from "./language";
import { Html, Panel, escape } from "./webview";
import { tree_html } from "./inspector";

/** What a project is declared in, which is the manifest of the languages of it. */
const MANIFEST = ".langmaker";

/** A language of the workspace: what it is called, and where its notations are. */
export interface LiveLanguage {
    /** The name of the language, as the manifest writes it. */
    display: string;
    /** The id the editor names it by, which the documents of it are read by. */
    id: string;
    /** The syntax of the language. */
    syntax: string;
    /** The semantics of it, or nothing for a language of its syntax alone. */
    semantics: string;
}

/** The answer of the compiler of a language. */
export interface Compiled {
    ok: boolean;
    /** Whether the language holds an ast, and not the cst of its notation alone. */
    ast: boolean;
    errors: ParseError[];
}

/** What the module of the compiler says of a language, and how a host calls it. */
interface Compiler {
    _langmaker_syntax(size: number): number;
    _langmaker_semantics(size: number): number;
    _langmaker_alloc(size: number): number;
    _langmaker_compile(): number;
    _langmaker_parse(): number;
    _langmaker_free(): void;
    UTF8ToString(pointer: number): string;
    stringToUTF8(text: string, pointer: number, size: number): void;
    lengthBytesUTF8(text: string): number;
}

/** The text of a file, or nothing when it cannot be read. */
function read(file: string): string | null {
    try {
        return fs.readFileSync(file, "utf8");
    } catch {
        return null;
    }
}

/** An entry of a manifest: the key of it, the text of it, and the entries written below it. */
interface Entry {
    key: string;
    text: string;
    entries: Entry[];
}

/** The entries of a manifest, which a key owns the lines written below it of. */
function entries_of(text: string): Entry[] {
    const root: Entry = { key: "", text: "", entries: [] };
    const held: { indent: number; entry: Entry }[] = [{ indent: -1, entry: root }];

    for (const line of text.split(/\r\n|\n|\r/)) {
        // a key is a name, a colon, and the text of it, and every other line is not a key
        const found = /^([ \t]*)([A-Za-z_][A-Za-z0-9_-]*)[ \t]*:(.*)$/.exec(line);
        if (found === null) continue;

        while (held.length > 1 && held[held.length - 1].indent >= found[1].length) held.pop();

        const one: Entry = { key: found[2], text: found[3].trim(), entries: [] };
        held[held.length - 1].entry.entries.push(one);
        held.push({ indent: found[1].length, entry: one });
    }

    return root.entries;
}

/** The entry a key names, and nothing when the entries hold none of that name. */
function entry_of(entries: Entry[], key: string): Entry | null {
    for (const one of entries) {
        if (one.key === key) return one;
    }
    return null;
}

/** The text of a key of an entry, and nothing when it holds none. */
function text_of(entry: Entry, key: string): string {
    const held = entry_of(entry.entries, key);
    return held === null ? "" : held.text;
}

/** The id a language is named by, which is the name of it in lower case and dashes. */
export function id_of(name: string): string {
    let id = "";
    for (const one of name) {
        if (/[a-z0-9]/.test(one)) id += one;
        else if (/[A-Z]/.test(one)) id += one.toLowerCase();
        else id += "-";
    }

    if (id === "") return "";
    if (!/[a-z0-9]/.test(id[0])) id = "lang-" + id;
    return id;
}

/** The languages a manifest declares: the ones which hold a syntax, which are the ones read. */
export function languages_of(folder: string, text: string): LiveLanguage[] {
    const languages = entry_of(entries_of(text), "languages");
    if (languages === null) return [];

    const out: LiveLanguage[] = [];
    for (const one of languages.entries) {
        // a language of a style sheet alone is styled by the patterns of its text, and holds
        // nothing for a parser to read
        const syntax = text_of(one, "syntax");
        if (syntax === "") continue;

        const semantics = text_of(one, "semantics");
        out.push({
            display: one.key,
            id: id_of(one.key),
            syntax: path.resolve(folder, syntax),
            semantics: semantics === "" ? "" : path.resolve(folder, semantics)
        });
    }

    return out;
}

/** A parser which the compiler of the extension built out of a language at run time. */
export class LiveParser {
    private readonly module: Compiler;

    private constructor(module: Compiler) {
        this.module = module;
    }

    /** Loads the compiler of the extension, which is a module beside the ones of its languages. */
    static async load(folder: string): Promise<LiveParser> {
        // a module is a commonjs one, as the extension is, so it is read as a file of it
        const held = require(path.join(folder, "compiler.js"));
        const factory = typeof held === "function" ? held : held.default;
        return new LiveParser(await factory());
    }

    /** Compiles a language out of the text of its notations, as they are written now. */
    compile(syntax: string, semantics: string): Compiled {
        this.write(this.module._langmaker_syntax, syntax);
        this.write(this.module._langmaker_semantics, semantics);

        const answer = JSON.parse(this.module.UTF8ToString(this.module._langmaker_compile()));
        return { ok: answer.ok === true, ast: answer.ast === true, errors: answer.errors ?? [] };
    }

    /** Reads a document with the language which was compiled last. */
    parse(version: number, text: string): State {
        this.write(this.module._langmaker_alloc, text);
        return new State(version, text, JSON.parse(this.module.UTF8ToString(this.module._langmaker_parse())));
    }

    /** Writes a text into the memory of the module, as the host of a module writes one. */
    private write(memory: (size: number) => number, text: string): void {
        const size = this.module.lengthBytesUTF8(text) + 1;
        this.module.stringToUTF8(text, memory(size), size);
    }

    dispose(): void {
        this.module._langmaker_free();
    }
}

/**
 * The live language server: the language of the workspace which is being written, and the
 * documents which the editor reads with it.
 */
export class LiveServer implements vscode.Disposable {
    /** The id the editor names the language of the live server by. */
    readonly id = EXTENSION.live;

    private readonly folder: string;
    private readonly changed = new vscode.EventEmitter<void>();

    private parser: LiveParser | null = null;
    private failure = "";
    private manifest: string | null = null;
    private held: LiveLanguage[] = [];
    private held_selected: LiveLanguage | null = null;
    private compiled: Compiled = { ok: false, ast: false, errors: [] };
    /** The documents which the live server reads, and the language they are of. */
    private switched = new Map<string, string>();

    constructor(folder: string) {
        this.folder = folder;
    }

    /** What the server says when the language it reads changed. */
    get onDidChange(): vscode.Event<void> {
        return this.changed.event;
    }

    /** The languages of the manifest of the workspace. */
    get languages(): LiveLanguage[] {
        return this.held;
    }

    /** The language which is selected, and which reads the documents of the live language. */
    get selected(): LiveLanguage | null {
        return this.held_selected;
    }

    /** What the compiler said of the language which is selected. */
    get state(): Compiled {
        return this.compiled;
    }

    /** Whether the tree of a document is its ast, and not the cst of its notation. */
    get ast(): boolean {
        return this.compiled.ast;
    }

    /** The manifest of the workspace, which is what its languages are declared in. */
    get manifest_path(): string | null {
        return this.manifest;
    }

    /** What the server could not do, when it could not load the compiler of the extension. */
    get error(): string {
        return this.failure;
    }

    /** Loads the compiler of the extension, and the manifest of the workspace. */
    async load(): Promise<void> {
        try {
            this.parser = await LiveParser.load(path.join(this.folder, "dist"));
        } catch (error) {
            this.failure = "the compiler of the extension is not built, so no language is read at run time: " + error;
        }

        await this.open();
    }

    /** Reads the manifest of the workspace again, and the languages it declares. */
    async open(): Promise<void> {
        const found = await vscode.workspace.findFiles("**/" + MANIFEST, "**/node_modules/**");
        this.manifest = found.length === 0 ? null : found[0].fsPath;
        this.held = [];

        if (this.manifest !== null) {
            const text = read(this.manifest);
            if (text === null) this.failure = "cannot read " + this.manifest;
            else this.held = languages_of(path.dirname(this.manifest), text);
        }

        // the language which was selected is selected again when the manifest still holds
        // it: the notations of it are read as they are now
        const id = this.held_selected === null ? null : this.held_selected.id;
        this.held_selected = this.held.find((one) => one.id === id) ?? null;
        if (this.held_selected !== null) this.compile();

        this.changed.fire();
    }

    /** Reads the documents of a language with it, and gives the others back. */
    async select(id: string | null): Promise<void> {
        await this.give_back();

        this.held_selected = this.held.find((one) => one.id === id) ?? null;
        this.compiled = { ok: false, ast: false, errors: [] };
        if (this.held_selected !== null) this.compile();

        for (const document of vscode.workspace.textDocuments) await this.adopt(document);
        this.changed.fire();
    }

    /** Reads a document of the language which is selected with the live language, and says
        what document reads it then. */
    async adopt(document: vscode.TextDocument): Promise<vscode.TextDocument | null> {
        if (this.held_selected === null) return null;
        if (document.languageId !== this.held_selected.id) return null;

        this.switched.set(document.uri.toString(), document.languageId);
        return await vscode.languages.setTextDocumentLanguage(document, this.id);
    }

    /** A document changed: the language of it is compiled again when it is one of its files. */
    refresh(document: vscode.TextDocument): void {
        const file = document.uri.fsPath;

        if (this.manifest !== null && file === this.manifest) {
            this.held = languages_of(path.dirname(this.manifest), document.getText());
            const id = this.held_selected === null ? null : this.held_selected.id;
            this.held_selected = this.held.find((one) => one.id === id) ?? null;
        }
        else if (this.held_selected === null) return;
        else if (file !== this.held_selected.syntax && file !== this.held_selected.semantics) return;

        this.compile();
        this.changed.fire();
    }

    /** The tree of a document, as the language which is selected reads it. */
    state_of(document: vscode.TextDocument): State {
        if (this.parser === null || !this.compiled.ok) {
            return new State(document.version, document.getText(), { ok: false, errors: [] });
        }
        return this.parser.parse(document.version, document.getText());
    }

    /** What the language which is selected could not read of a document. */
    diagnostics(document: vscode.TextDocument): vscode.Diagnostic[] {
        // a document of the live language is read by the language which is selected, and a
        // document nothing reads is one the editor says so of
        if (this.parser === null) return [this.mark(document, this.failure)];
        if (this.held_selected === null) {
            return [this.mark(document, "no language is selected: pick one in " + EXTENSION.name + ": Live Language Server")];
        }
        if (!this.compiled.ok) return [this.mark(document, this.held_selected.display + ": " + this.why())];

        return diagnostics_of(this.state_of(document), this.held_selected.display);
    }

    /** Gives the documents of the language which was selected back to it. */
    private async give_back(): Promise<void> {
        const held = [...this.switched];
        this.switched.clear();

        for (const [uri, id] of held) {
            const document = vscode.workspace.textDocuments.find((one) => one.uri.toString() === uri);
            if (document === undefined) continue;
            await vscode.languages.setTextDocumentLanguage(document, id);
        }
    }

    /** Compiles the language which is selected, as it is written now. */
    private compile(): void {
        if (this.held_selected === null) return;

        if (this.parser === null) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "NO_COMPILER", message: this.failure }] };
            return;
        }

        const syntax = this.text_of(this.held_selected.syntax);
        if (syntax === null) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "NO_SYNTAX", message: "cannot read " + this.held_selected.syntax }] };
            return;
        }

        const semantics = this.held_selected.semantics === "" ? "" : this.text_of(this.held_selected.semantics);
        if (semantics === null) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "NO_SEMANTICS", message: "cannot read " + this.held_selected.semantics }] };
            return;
        }

        try {
            this.compiled = this.parser.compile(syntax, semantics);
        } catch (error) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "COMPILER", message: String(error) }] };
        }
    }

    /** The text of a file of a language: what the editor holds of it, and what is on the disk
        of it otherwise, since a language which is not saved yet is a language being written. */
    private text_of(file: string): string | null {
        const document = vscode.workspace.textDocuments.find((one) => one.uri.fsPath === file);
        return document === undefined ? read(file) : document.getText();
    }

    /** Why the language which is selected was not compiled. */
    private why(): string {
        if (this.failure !== "") return this.failure;
        if (this.compiled.errors.length === 0) return "the language was not compiled";
        return this.compiled.errors[0].message;
    }

    /** The error of a document which nothing reads, marked where it starts. */
    private mark(document: vscode.TextDocument, message: string): vscode.Diagnostic {
        const at = new vscode.Position(0, 0);
        const one = new vscode.Diagnostic(new vscode.Range(at, at), message, vscode.DiagnosticSeverity.Error);
        one.code = this.id;
        one.source = EXTENSION.name + " Live";
        return one;
    }

    dispose(): void {
        this.changed.dispose();
        if (this.parser !== null) this.parser.dispose();
    }
}

/** The panel of the live server: the language which is read, and the tree of a document. */
export class LivePanel extends Panel {
    static current: LivePanel | null = null;

    private readonly server: LiveServer;

    private constructor(panel: vscode.WebviewPanel, server: LiveServer, document: vscode.TextDocument | null) {
        super(panel);
        this.server = server;
        this.document = document;

        this.render();
        panel.onDidDispose(() => {
            LivePanel.current = null;
        });
    }

    /** Opens the panel of the live server, or shows the one which is open again. */
    static show(server: LiveServer, document: vscode.TextDocument | null): LivePanel {
        if (LivePanel.current !== null) {
            LivePanel.current.update(document);
            LivePanel.current.panel.reveal(undefined, true);
            return LivePanel.current;
        }

        const panel = vscode.window.createWebviewPanel(
            "langmaker.live",
            EXTENSION.name + " Live",
            { viewColumn: vscode.ViewColumn.Beside, preserveFocus: true },
            { enableScripts: true, retainContextWhenHidden: true }
        );

        LivePanel.current = new LivePanel(panel, server, document);
        return LivePanel.current;
    }

    /** Says the panel of a document again, which is the one its tree is of. */
    update(document: vscode.TextDocument | null): void {
        this.document = document;
        this.render();
    }

    protected on_message(message: any): void {
        if (message !== null && typeof message === "object" && message.command === "select") {
            void this.server.select(message.language === "" ? null : String(message.language));
            return;
        }
        super.on_message(message);
    }

    protected html(): Html {
        const server = this.server;
        const selected = server.selected;

        const options = [`<option value="">No language</option>`];
        for (const one of server.languages) {
            const chosen = selected !== null && selected.id === one.id ? " selected" : "";
            options.push(`<option value="${escape(one.id)}"${chosen}>${escape(one.display)}</option>`);
        }

        // what the panel says of the language it reads, before it says the tree of a document
        let said = "";
        if (server.manifest_path === null) said = `<p class="empty">No manifest of a workspace was found: a project is declared in a \`${MANIFEST}\` file.</p>`;
        else if (server.error !== "") said = `<p class="error">${escape(server.error)}</p>`;
        else if (selected === null) said = `<p class="empty">No language is selected, so the documents of ${escape(EXTENSION.name)} Live are read by nothing.</p>`;
        else if (!server.state.ok) {
            for (const error of server.state.errors) said += `<p class="error">${escape(error.code)}: ${escape(error.message)}</p>`;
        }
        else said = `<p class="empty">${escape(selected.display)} is read as it is written: ${path.basename(selected.syntax)} was compiled.</p>`;

        const document = this.document;
        const tree = document === null
            ? `<p class="empty">No document is shown: switch one to ${escape(EXTENSION.name)} Live to read it with the language which is selected.</p>`
            : tree_html(server.state_of(document), server.ast);

        return {
            body: `<select id="language">${options.join("")}</select>\n`
                + `<div id="said">${said}</div>\n`
                + `<input id="filter" type="text" placeholder="Filter by rule or prop">\n`
                + `<div id="tree">${tree}</div>`,
            script: `const language = document.getElementById("language");
language.addEventListener("change", () => vscode.postMessage({ command: "select", language: language.value }));`
        };
    }
}
)TS";

}
