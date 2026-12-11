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
    and the documents are given back. A document of a language of the extension is read by the
    module which was built for it, and the live language takes none of them: the language of a
    document is what the extension says it is, and not what the live server reads of it.
*/

namespace langmaker::vscode::assets {

    /** `src/live.ts`: the compiler of a language at run time, and the server which keeps it. */
    inline const char* const LIVE_TS = R"TS(import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";

import { EXTENSION } from "./config";
import { CstNode, NO_STYLE, ParseError, State, Style, definition_in, diagnostics_of, encode_spans, pattern_spans, style_of, tokens_in_lines, tokens_of } from "./language";
import { Offsets } from "./offsets";
import { Html, Panel, escape } from "./webview";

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
    /** The style sheet of it, or nothing for a language which styles nothing. */
    style: string;
    /** The lspec of its tests, or nothing for a language which holds none. */
    spec: string;
}

/** The answer of the compiler of a language. */
export interface Compiled {
    ok: boolean;
    /** Whether the language holds an ast, and not the cst of its notation alone. */
    ast: boolean;
    /** The notation of the language which was not read, when one was not: its syntax, or its
        semantics, which is the file an error of it is written in. */
    stage?: string;
    errors: ParseError[];
}

/** What a file of a language could not be read as, and which file of the language it is. */
export interface LanguageError {
    /** The file of the language which holds the error. */
    file: string;
    /** What that file is: the syntax of the language, its semantics, its style sheet, its spec. */
    what: string;
    code: string;
    message: string;
    start?: number;
    end?: number;
}

/** What a test of a spec says of a language, when it is run. */
export interface TestResult {
    ok: boolean;
    /** What the test could not read, when it could not read what it expected. */
    said: string;
}

/** A test of a spec: the code of it, and what running it said of the language. */
export interface SpecTest {
    kind: "test";
    /** The name of the test, as the spec writes it. */
    name: string;
    /** What the test expects of its code: `syntax error`, `semantics error`, or nothing. */
    tag: string;
    /** The code of the test, which is a document of the language. */
    code: string;
    /** Where the test is written, in the characters of the spec. */
    start: number;
    end: number;
    /** What the test said of the language the last time it was run, or nothing when it was not. */
    result: TestResult | null;
}

/** A section of a spec, which holds the tests of a part of a language. */
export interface SpecSection {
    kind: "section";
    name: string;
    start: number;
    end: number;
    entries: SpecEntry[];
}

/** A line of a spec: a test of it, or a section of its own. */
export type SpecEntry = SpecSection | SpecTest;

/** What reading a text with the language which was compiled last said of it. */
interface Read {
    ok: boolean;
    /** The step of the language a reading stopped at, which is its syntax or its semantics. */
    stage: string;
    /** The first thing the reading could not read. */
    said: string;
}

/** The style sheet of a language, as the compiler reads it. */
interface Styled {
    ok: boolean;
    style: Style;
    errors: ParseError[];
}

/** The tests of a spec document, as the compiler reads them. */
interface Specced {
    ok: boolean;
    spec: SpecSection | null;
    errors: ParseError[];
}

/** What the language of the workspace said of a document, and what that document is drawn
    with: a document is read once for each version of it, and again when the language which
    reads it is compiled again, which is what the generation of the language says. */
interface Held {
    version: number;
    generation: number;
    state: State;
    rows: number[][] | null;
    tokens: Uint32Array | null;
}

/** What the module of the compiler says of a language, and how a host calls it. */
interface Compiler {
    _langmaker_syntax(size: number): number;
    _langmaker_semantics(size: number): number;
    _langmaker_lss(size: number): number;
    _langmaker_alloc(size: number): number;
    _langmaker_compile(): number;
    _langmaker_style(): number;
    _langmaker_parse(): number;
    _langmaker_cst(): number;
    _langmaker_spec(): number;
    _langmaker_free(): void;
    UTF8ToString(pointer: number): string;
    stringToUTF8(text: string, pointer: number, size: number): void;
    lengthBytesUTF8(text: string): number;
}

/** What a document nothing read says of itself: no tree, and no error of one. */
function empty_state_of(document: vscode.TextDocument): State {
    return new State(document.version, document.getText(), { ok: false, errors: [] });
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
        // a style sheet is declared as the styling of a language, and its tests as its spec
        const styling = text_of(one, "styling") || text_of(one, "style");
        const spec = text_of(one, "spec");

        out.push({
            display: one.key,
            id: id_of(one.key),
            syntax: path.resolve(folder, syntax),
            semantics: semantics === "" ? "" : path.resolve(folder, semantics),
            style: styling === "" ? "" : path.resolve(folder, styling),
            spec: spec === "" ? "" : path.resolve(folder, spec)
        });
    }

    return out;
}

/** The name a prop of a node of a spec holds, which is the text of it. */
function name_of(data: any): string {
    return String(data?.text ?? "").trim();
}

/** The tests of a spec, as the tree of the ast of it says them: a section holds the tests of a
    part of a language, and where each of them is written is where a row of the panel is. */
function spec_of(spec: any, text: string): SpecSection {
    const offsets = new Offsets(text);

    const test_of = (node: any): SpecTest => {
        const props = node.props ?? {};
        return {
            kind: "test",
            name: name_of(props.name),
            tag: name_of(props.tag),
            code: String(props.code?.props?.text?.text ?? ""),
            start: offsets.toChar(node.start ?? 0),
            end: offsets.toChar(node.end ?? 0),
            result: null
        };
    };

    const section_of = (node: any): SpecSection => {
        const props = node.props ?? {};
        const entries: SpecEntry[] = [];

        for (const one of props.entries ?? []) {
            if (one === null || typeof one !== "object") continue;
            if (one.kind === "Section") entries.push(section_of(one));
            else if (one.kind === "Test") entries.push(test_of(one));
        }

        return {
            kind: "section",
            name: name_of(props.name),
            start: offsets.toChar(node.start ?? 0),
            end: offsets.toChar(node.end ?? 0),
            entries: entries
        };
    };

    // the root rule of a spec is the section which holds the tests of the language
    return section_of(spec?.props?.root ?? spec);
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
        return { ok: answer.ok === true, ast: answer.ast === true, stage: answer.stage ?? "", errors: answer.errors ?? [] };
    }

    /** Reads a document with the language which was compiled last. */
    parse(version: number, text: string): State {
        return new State(version, text, this.answer(text));
    }

    /** The cst of a text: the notation of it, which the ast of it was read out of. */
    cst(text: string): CstNode | null {
        const answer = this.answer(text);
        if (answer.ok !== true) return null;

        // a language of no semantics says the cst of a document as what it says of it
        if (answer.cst !== undefined) return answer.cst;

        // a module which was built before the notation of a document was said as well holds no
        // tree of it: the inspector says no cst of the document rather than fail on it
        if (typeof this.module._langmaker_cst !== "function") return null;

        const tree = JSON.parse(this.module.UTF8ToString(this.module._langmaker_cst()));
        return tree.ok === true ? (tree.cst ?? null) : null;
    }

    /** What reading a text said of it, which is how far the language read it: a text which
        stops at the syntax of a language is no document of it, and one which stops at the
        semantics of it is a document whose ast was not built. */
    read(text: string): Read {
        const answer = this.answer(text);
        const errors: ParseError[] = answer.errors ?? [];
        return { ok: answer.ok === true, stage: answer.stage ?? "", said: errors.length === 0 ? "" : errors[0].message };
    }

    /** The style sheet of a language, as the compiler reads it: the style of it, and the
        patterns of it which are no regex, which style nothing. */
    style(text: string): Styled {
        this.write(this.module._langmaker_lss, text);

        const answer = JSON.parse(this.module.UTF8ToString(this.module._langmaker_style()));
        const errors: ParseError[] = answer.errors ?? [];
        if (answer.ok !== true || answer.style === undefined) return { ok: false, style: NO_STYLE, errors };
        return { ok: true, style: style_of(answer.style), errors };
    }

    /** The tests of a spec document, as the compiler reads them. */
    spec(text: string): Specced {
        this.write(this.module._langmaker_alloc, text);

        const answer = JSON.parse(this.module.UTF8ToString(this.module._langmaker_spec()));
        if (answer.ok !== true || answer.spec === undefined) return { ok: false, spec: null, errors: answer.errors ?? [] };
        return { ok: true, spec: spec_of(answer.spec, text), errors: [] };
    }

    /** The answer of the module to a document, as the module says it. */
    private answer(text: string): any {
        this.write(this.module._langmaker_alloc, text);
        return JSON.parse(this.module.UTF8ToString(this.module._langmaker_parse()));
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
 *
 * The language which is selected is read as it is written: its syntax and its semantics are
 * compiled into the parser a document of it is read by, its style sheet is read into the types
 * the editor draws it with, and its spec is read into the tests of what it reads, which are run
 * again whenever a file of the language changes.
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
    private held_style: Style = NO_STYLE;
    private held_spec: SpecSection | null = null;
    /** What the files of the language which is selected could not be read as, and which file. */
    private held_errors: LanguageError[] = [];
    private counts = { passed: 0, failed: 0 };
    /** The documents which the live server reads, and the language they are of. */
    private switched = new Map<string, string>();
    /** What the language which is selected said of each document, by the uri of it, and what
        each of them is drawn with. */
    private held_documents = new Map<string, Held>();
    /** How often the language which is selected was compiled, and how often the sheet of it was
        read: what a document says of itself is what the language says now, and what it is drawn
        with is what the sheet of it says now. */
    private compiled_at = 0;
    private styled_at = 0;
    /** How often the spec of the language was read, and the language it was tested of. */
    private spec_at = 0;
    private tested_at = "";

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

    /** The name of the language which is selected, which a reader of a tree is told. */
    get display(): string {
        return this.held_selected === null ? EXTENSION.name + " Live" : this.held_selected.display;
    }

    /** Whether a document of the live language is read as its notation, which is a cst of it. */
    get cst(): boolean {
        return this.parser !== null && this.held_selected !== null;
    }

    /** Whether a document of the live language is read as its semantics, which is an ast. */
    get ast(): boolean {
        return this.compiled.ast;
    }

    /** The style sheet of the language which is selected, as it is written now. */
    get style(): Style {
        return this.held_style;
    }

    /** The tests of the spec of the language which is selected. */
    get spec(): SpecSection | null {
        return this.held_spec;
    }

    /** What the files of the language which is selected could not be read as, which is what the
        editor marks in each of them, and not in the document a language is read with. */
    get language_errors(): LanguageError[] {
        return this.held_errors;
    }

    /** How many tests of the spec passed, and how many did not, as the language is written now:
        the tests of a spec are run when they are asked for, since reading every document of a
        spec is no part of reading a document of the language. */
    get results(): { passed: number; failed: number } {
        this.run_tests();
        return this.counts;
    }

    /** Runs the tests of the spec of the language which is selected, when they were not run of
        the language as it is written now. */
    run_tests(): void {
        const now = this.compiled_at + ":" + this.styled_at + ":" + this.spec_at;
        if (this.tested_at === now) return;

        this.tested_at = now;
        this.counts = { passed: 0, failed: 0 };
        if (this.held_spec === null || !this.compiled.ok) return;

        // a test of a spec is a document of the language, which the language reads as it is now
        this.run(this.held_spec.entries);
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
        this.reload();

        this.changed.fire();
    }

    /** Reads the documents of a language with it, and gives the others back. */
    async select(id: string | null): Promise<void> {
        await this.give_back();

        this.held_selected = this.held.find((one) => one.id === id) ?? null;
        this.reload();

        for (const document of vscode.workspace.textDocuments) await this.adopt(document);
        this.changed.fire();
    }

    /** Reads a document of the language which is selected with the live language, and says
        what document reads it then. */
    async adopt(document: vscode.TextDocument): Promise<vscode.TextDocument | null> {
        if (this.held_selected === null) return null;
        if (document.languageId !== this.held_selected.id) return null;

        // a language of the extension reads the documents of it with the module which was built
        // for it, and says what they mean and what they are written as: the live language reads
        // the documents which are opened as it, and takes none from a language of the extension
        if (EXTENSION.languages.some((one) => one.id === document.languageId)) return null;

        this.switched.set(document.uri.toString(), document.languageId);
        return await vscode.languages.setTextDocumentLanguage(document, this.id);
    }

    /** A file changed: the part of the language which it is written in is read again, and the
        manifest is read again when it is the one which changed. A file of a language is read as
        what it is, so a sheet which is written again is no reason to compile the language, and
        a notation which is written again is no reason to read the sheet of it again. */
    refresh(document: vscode.TextDocument): void {
        const file = document.uri.fsPath;

        if (this.manifest !== null && file === this.manifest) {
            this.held = languages_of(path.dirname(this.manifest), document.getText());
            const id = this.held_selected === null ? null : this.held_selected.id;
            this.held_selected = this.held.find((one) => one.id === id) ?? null;

            this.reload();
            this.changed.fire();
            return;
        }

        const selected = this.held_selected;
        if (selected === null) return;

        if (file === selected.syntax || file === selected.semantics) this.reload_language(selected);
        else if (file === selected.style) this.reload_style(selected);
        else if (file === selected.spec) this.reload_spec(selected);
        else return;

        this.changed.fire();
    }

    /** Whether a document is a file of the language which is selected, or the manifest of the
        workspace: a file the live server reads is read again when it is written. */
    reads(document: vscode.TextDocument): boolean {
        const file = document.uri.fsPath;
        if (this.manifest !== null && file === this.manifest) return true;

        const selected = this.held_selected;
        if (selected === null) return false;

        return file === selected.syntax || file === selected.semantics || file === selected.style || file === selected.spec;
    }

    /** The cst of a document, which the language which is selected read the ast of it out of. */
    cst_of(document: vscode.TextDocument): CstNode | null {
        if (this.parser === null || !this.compiled.ok) return null;

        // a language of no semantics says the cst of a document as what it says of it
        const state = this.state_of(document);
        if (state.cst !== null) return state.cst;

        return this.parser.cst(document.getText());
    }

    /** The tree of a document, as the language which is selected reads it. */
    state_of(document: vscode.TextDocument): State {
        return this.held_of(document).state;
    }

    /** What a version of a document is drawn as: the version of it, read by the language which
        is selected as it is written now, and drawn with the sheet of it as that is written now. */
    signature(document: vscode.TextDocument): string {
        return this.compiled_at + ":" + this.styled_at + ":" + document.version;
    }

    /** Forgets a document, which is one the live server does not read anymore. */
    forget(document: vscode.TextDocument): void {
        this.held_documents.delete(document.uri.toString());
    }

    /** Whether the language which is selected is one which reads a document: a language which
        is being written is not one yet, and what it read of a document before it was written is
        what a document of it says. */
    get ready(): boolean {
        return this.parser !== null && this.compiled.ok;
    }

    /** What the language which is selected said of a document, which is read once for each
        version of it, and read again when the language of it is written again. */
    private held_of(document: vscode.TextDocument): Held {
        const key = document.uri.toString();
        const held = this.held_documents.get(key);

        // a language which is being written reads nothing: a document of it is held as the
        // language read it last, so a document is styled while the language of it is written
        if (!this.ready) {
            if (held !== undefined) return held;

            const empty: Held = { version: document.version, generation: this.compiled_at, state: empty_state_of(document), rows: null, tokens: null };
            this.held_documents.set(key, empty);
            return empty;
        }

        if (held !== undefined && held.version === document.version && held.generation === this.compiled_at) return held;

        const one: Held = {
            version: document.version,
            generation: this.compiled_at,
            state: this.read(document),
            rows: null,
            tokens: null
        };

        this.held_documents.set(key, one);
        return one;
    }

    /** What the language which is selected says of a document: what a language of a workspace
        reads is read at run time, so what it could not read of a document is an answer of the
        document, and not a failure of the server. */
    private read(document: vscode.TextDocument): State {
        if (this.parser === null) return empty_state_of(document);

        try {
            return this.parser.parse(document.version, document.getText());
        } catch (error) {
            const errors = [{ code: "PARSE", message: String(error) }];
            return new State(document.version, document.getText(), { ok: false, errors });
        }
    }

    /** The types of the tokens of a document of the live language: the ones of the sheet of the
        language which is selected, which are the ones of the extension as well. */
    get types(): string[] {
        const named = EXTENSION.types.slice();
        for (const one of this.held_style.types) if (!named.includes(one.name)) named.push(one.name);
        return named;
    }

    /** The modifiers of the tokens of a document of the live language. */
    get modifiers(): string[] {
        const named = EXTENSION.modifiers.slice();
        for (const one of this.held_style.modifiers) if (!named.includes(one.name)) named.push(one.name);
        return named;
    }

    /** The types of the tokens of the live language, as an editor names them. */
    get token_types(): string[] {
        return this.types.map((one) => EXTENSION.live + "." + one);
    }

    /** The modifiers of the tokens of the live language, as an editor names them. */
    get token_modifiers(): string[] {
        return this.modifiers.map((one) => EXTENSION.live + "." + one);
    }

    /** The rows the extension draws a document of the live language with: the tokens of the tree
        of it, and the text of it which the patterns of the sheet match. The rows of a version of
        a document are read once, since what is drawn again is drawn of the same version of it. */
    rows(document: vscode.TextDocument): number[][] {
        const held = this.held_of(document);
        if (this.held_selected === null || this.parser === null) return [];
        if (held.rows !== null) return held.rows;

        const spans = tokens_of(held.state, this.held_style, this.types, this.modifiers)
            .concat(pattern_spans(this.held_style, held.state.text, this.types, this.modifiers));

        held.rows = tokens_in_lines(spans, held.state.offsets, held.state.text);
        return held.rows;
    }

    /** The tokens of a document: the nodes its style sheet assigns a type to, as the sheet says
        it now, which is what the editor draws a document of the live language with. A name which
        the extension declares no token of is drawn as the extension draws it, and is no token of
        the legend of an editor, so it is no token the server says. */
    tokens(document: vscode.TextDocument): vscode.SemanticTokens {
        const types = EXTENSION.types;
        const none = new vscode.SemanticTokens(new Uint32Array(), types.length.toString());
        if (this.held_selected === null || this.parser === null) return none;

        const held = this.held_of(document);
        if (held.tokens === null) {
            const spans = tokens_of(held.state, this.held_style, types, EXTENSION.modifiers);
            held.tokens = encode_spans(spans, held.state.offsets, held.state.text);
        }

        return new vscode.SemanticTokens(held.tokens, types.length.toString());
    }

    /** Where in a document the declaration is written which the text under a position names, as
        the language which is selected reads the document as it is written. */
    definition(document: vscode.TextDocument, position: vscode.Position): vscode.Location | null {
        return definition_in(document, this.state_of(document), position);
    }

    /** The document of the spec of the language which is selected, when it is open. */
    spec_document(): vscode.TextDocument | null {
        const spec = this.held_selected === null ? "" : this.held_selected.spec;
        if (spec === "") return null;

        return vscode.workspace.textDocuments.find((one) => one.uri.fsPath === spec) ?? null;
    }

    /** What the language which is selected could not read: of a document of it, or of a file of
        the language itself, which is where an error of a language is marked. */
    diagnostics(document: vscode.TextDocument): vscode.Diagnostic[] {
        const selected = this.held_selected;

        // an error of a language is marked where the language is written, and an error of a
        // document where the document is: a syntax which is not one is no error of a document
        // which is read with it, and a document which is not one is no error of the language
        const held = this.held_errors.filter((one) => one.file === document.uri.fsPath);
        if (held.length > 0) {
            const errors: ParseError[] = held.map((one) => ({
                code: one.code,
                message: one.what + " of " + (selected === null ? "the language" : selected.display) + ": " + one.message,
                start: one.start,
                end: one.end
            }));

            const state = new State(document.version, document.getText(), { ok: false, errors });
            return diagnostics_of(state, EXTENSION.name + " Live");
        }

        if (document.languageId !== this.id) return [];

        // a document of the live language is read by the language which is selected, and a
        // document nothing reads is one the editor says so of
        if (this.parser === null) return [this.mark(document, this.failure)];
        if (selected === null) {
            return [this.mark(document, "no language is selected: pick one in " + EXTENSION.name + ": Live Language Server")];
        }

        // a language which is not compiled holds an error of its own, which is marked in the
        // file it is written in, and says nothing of the document which is read with it
        if (!this.compiled.ok) return [];

        return diagnostics_of(this.state_of(document), selected.display);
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

    /** Reads the language which is selected as it is written now: the notations of it, the
        style sheet of it, and the spec of its tests. What a document of it said of itself is
        what the language of it said before, so every document of it is read again. */
    private reload(): void {
        this.compiled = { ok: false, ast: false, errors: [] };
        this.held_style = NO_STYLE;
        this.held_spec = null;
        this.held_errors = [];
        this.counts = { passed: 0, failed: 0 };
        this.tested_at = "";

        // what a document was read as, and drawn with, is what the language said before it was
        // written again
        this.compiled_at++;
        this.styled_at++;
        this.spec_at++;
        // a language which is not selected reads nothing, and a document of it says so
        this.held_documents.clear();

        const selected = this.held_selected;
        if (selected === null) return;

        this.compile(selected);
        this.read_style(selected);
        this.read_spec(selected);
    }

    /** Compiles the notations of the language which is selected again, which is what a document
        of it is read as: what every document of it said of itself is what the language said
        before it was written, and none of them is drawn as it was. */
    private reload_language(language: LiveLanguage): void {
        this.compiled = { ok: false, ast: false, errors: [] };
        this.forget_errors(language.syntax);
        this.forget_errors(language.semantics);
        this.tested_at = "";

        this.compiled_at++;
        this.styled_at++;
        this.held_documents.clear();

        this.compile(language);
    }

    /** Reads the style sheet of the language which is selected again, which is what a document
        of it is drawn with: what a document says of itself is what the language read of it, so
        only what it is drawn with is read again. */
    private reload_style(language: LiveLanguage): void {
        this.held_style = NO_STYLE;
        this.forget_errors(language.style);
        this.styled_at++;

        for (const held of this.held_documents.values()) {
            held.rows = null;
            held.tokens = null;
        }

        this.read_style(language);
    }

    /** Reads the spec of the language which is selected again, which is which tests it holds:
        the tests of it are run when a reader of them asks for them. */
    private reload_spec(language: LiveLanguage): void {
        this.held_spec = null;
        this.counts = { passed: 0, failed: 0 };
        this.forget_errors(language.spec);
        this.tested_at = "";

        this.spec_at++;
        this.read_spec(language);
    }

    /** Forgets what a file of the language could not be read as, which is read again now. */
    private forget_errors(file: string): void {
        if (file === "") return;
        this.held_errors = this.held_errors.filter((one) => one.file !== file);
    }

    /** Compiles the language which is selected, as it is written now. */
    private compile(language: LiveLanguage): void {
        if (this.parser === null) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "NO_COMPILER", message: this.failure }] };
            return;
        }

        const syntax = this.text_of(language.syntax);
        if (syntax === null) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "NO_SYNTAX", message: "cannot read " + language.syntax }] };
            this.failed(language.syntax, "the syntax", this.compiled.errors);
            return;
        }

        const semantics = language.semantics === "" ? "" : this.text_of(language.semantics);
        if (semantics === null) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "NO_SEMANTICS", message: "cannot read " + language.semantics }] };
            this.failed(language.semantics, "the semantics", this.compiled.errors);
            return;
        }

        try {
            this.compiled = this.parser.compile(syntax, semantics);
        } catch (error) {
            this.compiled = { ok: false, ast: false, errors: [{ code: "COMPILER", message: String(error) }], stage: "syntax" };
        }

        if (this.compiled.ok) return;

        // a language which is not compiled says which of its notations it was not read from,
        // which is the file an error of it is written in
        const stage = this.compiled.stage ?? "";
        const file = stage === "semantics" ? language.semantics : language.syntax;
        this.failed(file, stage === "semantics" ? "the semantics" : "the syntax", this.compiled.errors);
    }

    /** Reads the style sheet of the language which is selected, as it is written now, which is
        what a document of it is styled with. */
    private read_style(language: LiveLanguage): void {
        if (language.style === "" || this.parser === null) return;

        const text = this.text_of(language.style);
        if (text === null) {
            this.failed(language.style, "the style sheet", [{ code: "NO_STYLE", message: "cannot read " + language.style }]);
            return;
        }

        // a style sheet with nothing in it styles nothing, which is a choice a language makes
        if (text.trim() === "") return;

        try {
            const read = this.parser.style(text);
            if (!read.ok) {
                this.failed(language.style, "the style sheet", read.errors);
                return;
            }

            this.held_style = read.style;

            // a pattern of the sheet which is no regex is marked in the sheet, and the patterns
            // the sheet does hold style a document of the language all the same
            this.failed(language.style, "the style sheet", read.errors);
        } catch (error) {
            this.failed(language.style, "the style sheet", [{ code: "STYLE", message: String(error) }]);
        }
    }

    /** Reads the spec of the language which is selected as it is written now, which is the tree
        of the tests of it: what the tests of it say of the language is read by `run_tests`. */
    private read_spec(language: LiveLanguage): void {
        if (language.spec === "" || this.parser === null) return;

        const text = this.text_of(language.spec);
        if (text === null) {
            this.failed(language.spec, "the spec", [{ code: "NO_SPEC", message: "cannot read " + language.spec }]);
            return;
        }

        try {
            const read = this.parser.spec(text);
            if (!read.ok || read.spec === null) {
                this.failed(language.spec, "the spec", read.errors);
                return;
            }

            // the tests of the spec are run when a reader asks for them, which is when the
            // panel of the server says them: a language which is written is compiled for every
            // document of it, and the tests of it are no part of what a document says
            this.held_spec = read.spec;
        } catch (error) {
            this.failed(language.spec, "the spec", [{ code: "SPEC", message: String(error) }]);
        }
    }

    /** Says what a file of the language could not be read as, which is the file it is marked in. */
    private failed(file: string, what: string, errors: ParseError[]): void {
        for (const one of errors) this.held_errors.push({ file, what, ...one });
    }

    /** Runs the tests of the entries of a spec, and the tests of the sections they hold. */
    private run(entries: SpecEntry[]): void {
        for (const one of entries) {
            if (one.kind === "section") {
                this.run(one.entries);
                continue;
            }

            one.result = this.run_test(one);
            if (one.result.ok) this.counts.passed++;
            else this.counts.failed++;
        }
    }

    /** What a test of a spec says of the language: the code of it is read with the language,
        and the tag of it says what that reading must say, as the cli reads it. */
    private run_test(test: SpecTest): TestResult {
        if (this.parser === null) return { ok: false, said: this.failure };
        if (!this.compiled.ok) return { ok: false, said: this.why() };

        let read: Read;
        try {
            read = this.parser.read(test.code);
        } catch (error) {
            return { ok: false, said: String(error) };
        }

        // a test of a syntax error holds a text which is not one of the language
        if (test.tag === "syntax error") {
            if (read.stage === "syntax") return { ok: true, said: "" };
            if (read.ok) return { ok: false, said: "a syntax error was expected, and the code of the test was read" };
            return { ok: false, said: read.said };
        }

        if (read.stage === "syntax") return { ok: false, said: read.said };
        if (!read.ok && read.stage !== "semantics") return { ok: false, said: read.said };

        // a language with no gsf holds no ast, so its syntax is all a test may say of it
        if (!this.compiled.ast) {
            if (test.tag === "semantics error") return { ok: false, said: "the language of the test holds no gsf, so no ast of it is built" };
            return { ok: true, said: "" };
        }

        // a test of a semantics error holds a document of the language, whose ast is not built
        if (test.tag === "semantics error") {
            if (read.stage === "semantics") return { ok: true, said: "" };
            return { ok: false, said: "a semantics error was expected, and the ast of the code was built" };
        }

        return read.ok ? { ok: true, said: "" } : { ok: false, said: read.said };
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

/** A test of a spec, as the panel says it: what it expects, and what the last run of it said. */
function test_html(test: SpecTest): string {
    const result = test.result;
    const badge = result === null
        ? `<span class="empty">not run</span>`
        : result.ok ? `<span class="pass">OK</span>` : `<span class="fail">FAIL</span>`;

    const tag = test.tag === "" ? "" : ` <span class="type">${escape(test.tag)}</span>`;
    const said = result === null || result.ok || result.said === "" ? "" : ` <span class="error">${escape(result.said)}</span>`;

    return `<div class="row" data-start="${test.start}" data-end="${test.end}">`
        + `${badge} <span class="prop">${escape(test.name)}</span>${tag}${said}</div>`;
}

/** A section of a spec, as the panel says it: a section is open, and holds what it holds. */
function section_html(section: SpecSection): string {
    let body = "";
    for (const one of section.entries) body += one.kind === "section" ? section_html(one) : test_html(one);

    return `<details open><summary><span class="kind">${escape(section.name)}</span></summary>${body}</details>`;
}

/** The panel of the live server: the language which is read, and the tests of its spec. */
export class LivePanel extends Panel {
    static current: LivePanel | null = null;

    private readonly server: LiveServer;

    private constructor(panel: vscode.WebviewPanel, server: LiveServer) {
        super(panel);
        this.server = server;
        this.document = server.spec_document();

        this.render();
        panel.onDidDispose(() => {
            LivePanel.current = null;
        });
    }

    /** Opens the panel of the live server, or shows the one which is open again. */
    static show(server: LiveServer): LivePanel {
        if (LivePanel.current !== null) {
            LivePanel.current.update();
            LivePanel.current.panel.reveal(undefined, true);
            return LivePanel.current;
        }

        const panel = vscode.window.createWebviewPanel(
            "langmaker.live",
            EXTENSION.name + " Live",
            { viewColumn: vscode.ViewColumn.Beside, preserveFocus: true },
            { enableScripts: true, retainContextWhenHidden: true }
        );

        LivePanel.current = new LivePanel(panel, server);
        return LivePanel.current;
    }

    /** Says what the server holds again: the tests of the spec of the language it reads. */
    update(): void {
        // a row of a test is revealed in the spec, which is the document the panel is on
        this.document = this.server.spec_document();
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

        // what the panel says of the language it reads, before it says the tests of it
        let said = "";
        if (server.manifest_path === null) {
            said = `<p class="empty">No manifest of a workspace was found: a project is declared in a \`${MANIFEST}\` file.</p>`;
        }
        else if (server.error !== "") {
            said = `<p class="error">${escape(server.error)}</p>`;
        }
        else if (selected === null) {
            said = `<p class="empty">No language is selected, so the documents of ${escape(EXTENSION.name)} Live are read by nothing.</p>`;
        }
        else {
            // a language declares the tests of what it reads with the lspec of it
            if (selected.spec === "") {
                said += `<p class="empty">${escape(selected.display)} names no spec: a language of the manifest names the lspec of its tests with \`spec\`.</p>`;
            }

            // what a file of the language could not be read as is said of that file
            for (const error of server.language_errors) {
                said += `<p class="error">${escape(path.basename(error.file))} (${escape(error.what)}): `
                    + `${escape(error.code)}: ${escape(error.message)}</p>`;
            }

            const counts = server.results;
            const all = counts.passed + counts.failed;
            if (server.spec !== null && all > 0) {
                said += `<p class="${counts.failed === 0 ? "pass" : "fail"}">`
                    + `${escape(path.basename(selected.spec))}: ${counts.passed} of ${all} tests passed</p>`;
            }
        }

        const spec = server.spec;
        const tree = spec === null ? "" : section_html(spec);

        return {
            body: `<select id="language">${options.join("")}</select>\n`
                + `<div id="said">${said}</div>\n`
                + `<input id="filter" type="text" placeholder="Filter by section or test">\n`
                + `<div id="tree">${tree}</div>`,
            script: `const language = document.getElementById("language");
language.addEventListener("change", () => vscode.postMessage({ command: "select", language: language.value }));`
        };
    }
}
)TS";

}
