#pragma once

/*
    The extension itself

    A language of the extension is read by the module the cli built for it, and styled by the
    style sheet beside that module. The extension registers the providers of every language,
    marks what a parser could not read, and offers the commands of it: the inspector of the
    trees, the output channel which says what it read, the live server of the language which is
    being written when it is written, and the restart of the languages.

    The live server reads a language of the workspace out of the notations of it, with the
    compiler of the extension, so a language is read by the editor as it is written, and not
    as it was when the extension was built: the documents of that language are read as the
    live language of the extension until another one is selected. A document of a language of
    the extension is read by the module of it, and the live language takes none of them. It is
    a tool for writing a language, so it is written only when `langmaker vscode` is asked for
    it with `--live`: the blocks of this source which are marked `#ifdef LIVE` are read only
    then, and a generated extension holds no code of it otherwise.
*/

namespace langmaker::vscode::assets {

    inline const char* const EXTENSION_TS = R"TS(import * as path from "path";
import * as vscode from "vscode";

import { boot } from "./boot";
import { EXTENSION } from "./config";
import { Language, State, read_style } from "./language";
import { Hover } from "./hover";
import { Inspector } from "./inspector";
// #ifdef LIVE
import { LivePanel, LiveServer } from "./live";
// #endif
import { Styler } from "./style";

/** How long after a change a document is drawn: what the editor waits for is the colors of the
    text it holds, so a document is drawn as soon as the editor is free to show it. */
const DRAW_MS = 0;

/** How long after a change a document says what it is: what it could not read, and what the
    language of it says of the workspace, which is said once the writing stopped. */
const SETTLE_MS = 150;

/** A document of more lines than this is drawn once the writing stopped, since a document of a
    language is read whole, and reading a large one is what the editor would wait for. */
const LARGE_LINES = 5000;

let channel: vscode.OutputChannel | null = null;
let diagnostics: vscode.DiagnosticCollection | null = null;
/** Where the extension is, and where the modules of its languages were built. */
let root = "";
let folder = "";

const languages: Language[] = [];
const registrations: vscode.Disposable[] = [];
/** What is drawn again in this frame, and what says what it is once the writing stopped. */
const drawing = new Map<string, NodeJS.Timeout>();
const settling = new Map<string, NodeJS.Timeout>();
/** The server of the language which is being written, when the extension could open one. */
// #ifdef LIVE
let live: LiveServer | null = null;
// #endif
/** What draws the patterns of the style sheet of the live language on a document of it. */
const styler = new Styler();
// #ifdef LIVE
/** What says the tokens of the live language are read again, when its sheet is written. */
const live_tokens = new vscode.EventEmitter<void>();
// #endif

function log(message: string): void {
    if (channel === null) return;
    channel.appendLine("[" + new Date().toISOString().substring(11, 19) + "] " + message);
}

function warn(message: string): void {
    log("ERROR: " + message);
    vscode.window.showWarningMessage(EXTENSION.name + ": " + message);
}

/** Runs what the extension says of a document, and says what failed of it: a document which
    cannot be read is no reason for the documents beside it to say nothing of themselves. */
function safely(what: string, run: () => void): void {
    try {
        run();
    } catch (error) {
        warn(what + ": " + error);
    }
}

/** Shows the output channel of the extension, which says what it read and what it could not. */
function show_output(): void {
    if (channel === null) return;
    channel.show(true);
}

/** The language a document is written in, when the extension holds one. */
function language_of(document: vscode.TextDocument): Language | null {
    for (const language of languages) {
        if (language.id === document.languageId) return language;
    }
    return null;
}

/** What the language of a document said of the tree of it, or nothing when no language of the
    extension reads the document: a document of a language is read once for each version of it,
    so a feature which walks the tree of a document reads what the extension read of it. */
function state_of(document: vscode.TextDocument): State | null {
    const language = language_of(document);
    if (language === null || !language.parsed) return null;
    return language.state_of(document);
}

/** Boots the custom features of the extension, which register what they offer of a document:
    what a feature registers is disposed when the languages of the extension are read again, so
    a feature is booted as many times as they are loaded. */
function register_impl(context: vscode.ExtensionContext): void {
    safely("could not boot the custom features of the extension", () => {
        boot({
            context,
            languages,
            language_of,
            state_of,
            register: (...disposables) => registrations.push(...disposables),
            log,
            warn
        });
    });
}

/** What a language could not read of a document, marked in the editor. */
function refresh(document: vscode.TextDocument): void {
    if (diagnostics === null) return;

    // #ifdef LIVE
    // the live language is not one of the languages of the extension: what reads a document
    // of it is the language of the workspace which the live server compiled
    if (document.languageId === EXTENSION.live) {
        safely("could not read " + path.basename(document.fileName), () => {
            diagnostics?.set(document.uri, live === null ? [] : live.diagnostics(document));
        });
        return;
    }
    // #endif

    // a file of the language which the live server reads says what the live server could not
    // read of it, which is marked where the file is and not in the document it reads
    const held: vscode.Diagnostic[] = [];
    const language = language_of(document);
    if (language !== null) {
        try {
            held.push(...language.diagnostics(document));
        } catch (error) {
            warn("could not read " + path.basename(document.fileName) + ": " + error);
        }
    }

    // #ifdef LIVE
    // a document of a language of the extension is read by the module of it, which says what it
    // could not read of the document as it is now: the live language says nothing of the
    // documents of another one, and holds only what is written as it
    if (language === null && live !== null) {
        try {
            held.push(...live.diagnostics(document));
        } catch (error) {
            warn("could not read " + path.basename(document.fileName) + ": " + error);
        }
    }

    // a file of the language which the live server reads holds what the live server said of it,
    // and every other document the extension does not read holds nothing
    if (language === null && held.length === 0 && (live === null || !live.reads(document))) return;
    // #endif

    if (held.length > 0) {
        log(document.languageId + ": " + held.length + " error(s) in " + path.basename(document.fileName));
        for (const one of held) log("  " + one.code + ": " + one.message);
    }

    diagnostics.set(document.uri, held);
}

/** Draws what the style sheet of a document says of it, as the sheet and the document are now:
    the tokens of the tree of it, and the text of it which the patterns of the sheet match. The
    colors of the sheet are drawn over the colors of the theme, which are never the colors of a
    document of a language of the extension.

    What a document is drawn with is what a signature of it says: a version of it drawn by a
    language, which is what a document drawn already is drawn no more of. */
function draw_document(document: vscode.TextDocument, force = false): void {
    const language = language_of(document);
    if (language !== null) {
        const signature = language.signature(document);
        if (force || styler.stale(document, signature)) {
            const rows = language.rows(document);
            log("drew " + language.id + " " + path.basename(document.fileName) + " with " + rows.length + " token(s)");
            styler.draw(document, signature, language.style, rows, language.types, language.modifiers);
        }
        draw_editors(document);
        return;
    }

    // #ifdef LIVE
    if (live === null || document.languageId !== EXTENSION.live) return;

    // a language which is being written is not one which reads a document yet, so a document of
    // it is drawn as the language read it last, and not as a language which reads nothing
    if (!live.ready) {
        draw_editors(document);
        return;
    }

    const signature = live.signature(document);
    if (force || styler.stale(document, signature)) {
        const rows = live.rows(document);
        log("drew " + live.id + " " + path.basename(document.fileName) + " with " + rows.length + " token(s)");
        styler.draw(document, signature, live.style, rows, live.types, live.modifiers);
    }
    draw_editors(document);
    // #endif
}

/** Sets what is drawn on the editors which show a document, and on every editor when there is
    no document to draw on. */
function draw_editors(document: vscode.TextDocument | null): void {
    for (const editor of vscode.window.visibleTextEditors) {
        if (document !== null && editor.document !== document) continue;
        styler.apply(editor);
    }
}

/** Draws every document the extension reads, and forgets the ones it does not. */
function draw_all(force = false): void {
    for (const document of vscode.workspace.textDocuments) {
        // #ifdef LIVE
        const read = language_of(document) !== null || (live !== null && document.languageId === EXTENSION.live);
        // #else
        const read = language_of(document) !== null;
        // #endif
        if (!read) {
            styler.forget(document);
            for (const language of languages) language.forget(document);
            continue;
        }

        // a document which cannot be drawn is no reason for the others to be drawn no more
        safely("could not draw " + path.basename(document.fileName), () => draw_document(document, force));
    }

    draw_editors(null);
}

/** Draws what the editors show, which is what a document of them says now: an editor which is
    opened, shown or split shows a document which is drawn of the version it holds. */
function draw_visible(): void {
    for (const editor of vscode.window.visibleTextEditors) {
        safely("could not draw " + path.basename(editor.document.fileName), () => draw_document(editor.document));
    }
    draw_editors(null);
}

/** Draws a document as soon as the editor is free, which is what the colors of the text are:
    a draw which waits is a draw of the text the document holds when it is read. */
function draw_soon(document: vscode.TextDocument): void {
    const key = document.uri.toString();
    if (drawing.has(key)) return;

    // a document of a language is read whole, and reading a large one is what the editor would
    // wait for: it is drawn once the writing stopped
    if (document.lineCount > LARGE_LINES) return;

    drawing.set(key, setTimeout(() => {
        drawing.delete(key);
        draw_document(document);
    }, DRAW_MS));
}

/** Says what a document is once the writing stopped: what it could not read, what the live server
    says of the language it is written in, and what the panels of the language say of it. */
function settle_soon(document: vscode.TextDocument): void {
    const key = document.uri.toString();
    const timer = settling.get(key);
    if (timer !== undefined) clearTimeout(timer);

    settling.set(key, setTimeout(() => {
        settling.delete(key);

        safely("could not settle " + path.basename(document.fileName), () => {
            // #ifdef LIVE
            // a document which is written again may be a language the live server reads, and a
            // language which is written again is read again by it, which is what a document of
            // the live language says of itself
            if (live !== null) live.refresh(document);
            // #endif

            refresh(document);

            // what a document is drawn with is drawn again once the language of it is read
            // again, which is what a document of the live language says
            draw_document(document);
            if (Inspector.current !== null) Inspector.current.update(document);
            // #ifdef LIVE
            if (LivePanel.current !== null && document.languageId === EXTENSION.live) LivePanel.current.update();
            // #endif
        });
    }, SETTLE_MS));
}

/** A document changed: it is drawn in this frame, and what it says of itself is said once the
    writing stopped. */
function schedule(document: vscode.TextDocument): void {
    draw_soon(document);
    settle_soon(document);
}

/** Registers what a language offers of a document: its tokens, its definitions, its tests. */
function register(language: Language): void {
    const selectors = [{ language: language.id }];

    // the tokens of a language are named by the language they are of, so a token of a document is
    // a name of the sheet of it, and no two languages name a token alike
    registrations.push(vscode.languages.registerDocumentSemanticTokensProvider(
        selectors,
        {
            provideDocumentSemanticTokens: (document) => language.tokens(document)
        },
        new vscode.SemanticTokensLegend(language.token_types, language.token_modifiers)
    ));

    registrations.push(vscode.languages.registerDefinitionProvider(selectors, {
        provideDefinition: (document, position) => language.definition(document, position)
    }));

    // a token says what node of the ast it is of, and what that node holds
    registrations.push(vscode.languages.registerHoverProvider(selectors, new Hover(language)));

    log("registered " + language.id);
}

// #ifdef LIVE
/** Registers what the live language offers of a document: the tokens of the style sheet of the
    language which is selected, which is read as the sheet is written. */
function register_live(): void {
    registrations.push(vscode.languages.registerDocumentSemanticTokensProvider(
        [{ language: EXTENSION.live }],
        {
            provideDocumentSemanticTokens: (document) => live === null ? null : live.tokens(document),
            onDidChangeSemanticTokens: live_tokens.event
        },
        // the live language reads the sheet of any of the languages of the extension, so its
        // legend is the one of every name the extension holds
        new vscode.SemanticTokensLegend(EXTENSION.types.map((one) => EXTENSION.live + "." + one), EXTENSION.modifiers.map((one) => EXTENSION.live + "." + one))
    ));

    // a document of the live language is read by the language of the workspace which the live
    // server compiled, which says what the tokens of it are, as a language of the extension does,
    // and where a reference of it goes to
    if (live !== null) {
        registrations.push(vscode.languages.registerHoverProvider([{ language: EXTENSION.live }], new Hover(live)));

        registrations.push(vscode.languages.registerDefinitionProvider([{ language: EXTENSION.live }], {
            provideDefinition: (document, position) => live === null ? null : live.definition(document, position)
        }));
    }

    log("registered " + EXTENSION.live);
}
// #endif

/** Loads the modules of every language, and reads the documents which are open. */
async function start(context: vscode.ExtensionContext): Promise<void> {
    for (const config of EXTENSION.languages) {
        log("loading " + config.id + ": " + config.style);
        const style = read_style(path.join(root, config.style));
        const language = new Language(config, style);

        try {
            await language.load(folder);
        } catch (error) {
            warn("could not load the module of " + config.id + ": " + error);
            continue;
        }

        languages.push(language);
        log("loaded " + config.id + ": " + language.types.length + " token type(s), " + (language.parsed ? "with a parser" : "as a grammar"));
        // a language which holds no parser is styled by the grammar of its text, which the
        // editor reads of the manifest of the extension
        if (language.parsed) register(language);
    }

    for (const document of vscode.workspace.textDocuments) refresh(document);
    draw_all();

    // the custom features of the extension are booted once the languages are read: they are
    // read again when the extension restarts, so they are booted again as well
    register_impl(context);
}

function stop(): void {
    for (const registration of registrations) registration.dispose();
    registrations.length = 0;

    for (const language of languages) language.dispose();
    languages.length = 0;

    for (const timer of drawing.values()) clearTimeout(timer);
    for (const timer of settling.values()) clearTimeout(timer);
    drawing.clear();
    settling.clear();

    // what a sheet which is not read anymore draws is drawn again when one is read
    styler.clear();

    if (diagnostics !== null) diagnostics.clear();
}

// #ifdef LIVE
/** A document which opens is read by the language the live server reads, when it is of it. */
async function adopt(document: vscode.TextDocument): Promise<void> {
    if (live === null) return;

    const switched = await live.adopt(document);
    const held = switched === null ? document : switched;

    refresh(held);
    draw_document(held);
}
// #endif

// #ifdef LIVE
/** The documents of the live language are read again when the language it reads changed: what
    the editor says of them, how it draws them, and what the tests of the spec of it say. */
function read_live(): void {
    if (live !== null) log("live: " + live.display + ", " + (live.ready ? "which reads its documents" : "which reads no document yet"));

    // the language which is selected was written again, so what a document of it is drawn with
    // is drawn again, and the tokens of it are read again by the editor
    safely("could not draw the documents of the live language", () => draw_all(true));
    live_tokens.fire();

    // what the language says of a document it reads changed, and what it could not read of its
    // own files changed as well: a document which cannot be read says so, and the ones beside
    // it are read all the same
    for (const document of vscode.workspace.textDocuments) {
        safely("could not read " + path.basename(document.fileName), () => refresh(document));
    }

    // the panel of the language says the tests of it, which are run when they are asked for
    if (LivePanel.current !== null) safely("could not say the tests of the live language", () => LivePanel.current?.update());
    if (Inspector.current !== null) safely("could not say the tree of the document", () => Inspector.current?.update(Inspector.current?.document_of() ?? null));
}
// #endif

/** The tree of the document of the active editor. */
function inspect(): void {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined) {
        vscode.window.showInformationMessage(EXTENSION.name + ": open a document first");
        return;
    }

    // #ifdef LIVE
    // a document the live server reads is read by the language of the workspace which it
    // compiled, and its tree is shown as the tree of a language of the extension is
    if (editor.document.languageId === EXTENSION.live) {
        if (live === null || live.selected === null) {
            vscode.window.showInformationMessage(EXTENSION.name + ": no language of the workspace is selected to read the document with");
            return;
        }

        Inspector.show(live, editor.document);
        return;
    }
    // #endif

    const language = language_of(editor.document);
    if (language === null) {
        vscode.window.showInformationMessage(EXTENSION.name + ": " + editor.document.languageId + " is not a language of this extension");
        return;
    }

    // a language which holds no parser holds no tree to show: its text is colored by the
    // grammar of it, and no node of it is read
    if (!language.parsed) {
        vscode.window.showInformationMessage(EXTENSION.name + ": " + language.display + " is styled by its text only, and holds no tree");
        return;
    }

    Inspector.show(language, editor.document);
}

// #ifdef LIVE
/** The panel of the live server: the language which is read as it is written, and its tests. */
async function inspect_live(): Promise<void> {
    if (live === null) {
        vscode.window.showInformationMessage(EXTENSION.name + ": the live server is not started");
        return;
    }

    // the manifest of the workspace is read again, so a language which was added to it is
    // one the panel offers, and the tests of the spec of it are run as the language is now
    await live.open();

    LivePanel.show(live);
}
// #endif

/** The languages are the modules they were loaded from, so restarting them loads them again. */
async function restart(context: vscode.ExtensionContext): Promise<void> {
    log(EXTENSION.name + " restarting");
    stop();
    await start(context);
    // #ifdef LIVE
    register_live();

    if (live !== null) {
        // the language which was selected is selected again, since the compiler of it is read
        // again as well
        const selected = live.selected === null ? null : live.selected.id;
        await live.load();
        if (selected !== null) await live.select(selected);
    }

    read_live();
    // #endif
    if (Inspector.current !== null) Inspector.current.update(Inspector.current.document_of());
    log(EXTENSION.name + " restarted");
}

export async function activate(context: vscode.ExtensionContext): Promise<void> {
    channel = vscode.window.createOutputChannel(EXTENSION.name);
    context.subscriptions.push(channel);

    diagnostics = vscode.languages.createDiagnosticCollection(EXTENSION.id);
    context.subscriptions.push(diagnostics);

    // the modules are built into `dist`, and the style sheets are bundled beside it
    root = context.extensionPath;
    folder = path.join(root, "dist");
    log(EXTENSION.name + " activating, version " + String(context.extension.packageJSON.version ?? "unknown") + ", " + EXTENSION.languages.length + " language(s)");

    await start(context);

    // #ifdef LIVE
    // the live server reads a language of the workspace with the compiler of the extension,
    // which is built beside the modules of the languages
    live = new LiveServer(root);
    context.subscriptions.push(live, live.onDidChange(() => read_live()));
    await live.load();
    register_live();
    // #endif

    context.subscriptions.push(
        vscode.workspace.onDidOpenTextDocument((document) => {
            log("opened " + document.languageId + ": " + path.basename(document.fileName));
            draw_document(document);
            // #ifdef LIVE
            void adopt(document);
            // #endif
        }),
        vscode.workspace.onDidChangeTextDocument((event) => schedule(event.document)),
        vscode.workspace.onDidCloseTextDocument((document) => {
            if (diagnostics !== null) diagnostics.delete(document.uri);
        }),
        // a document which is shown again is drawn with what the sheet says now, and the one an
        // editor which is opened holds is drawn before it is shown
        vscode.window.onDidChangeVisibleTextEditors(() => draw_visible()),
        vscode.window.onDidChangeActiveTextEditor((editor) => {
            if (editor !== undefined) draw_document(editor.document);
            draw_editors(null);
        }),
        vscode.commands.registerCommand(EXTENSION.id + ".inspect", () => inspect()),
        vscode.commands.registerCommand(EXTENSION.id + ".logs", () => show_output()),
        // #ifdef LIVE
        vscode.commands.registerCommand(EXTENSION.id + ".live", () => inspect_live()),
        // #endif
        vscode.commands.registerCommand(EXTENSION.id + ".restart", () => restart(context)),
        new vscode.Disposable(() => stop())
    );
}

export function deactivate(): void {
    stop();
    styler.dispose();
    // #ifdef LIVE
    live_tokens.dispose();
    if (live !== null) live.dispose();
    // #endif
}
)TS";

}
