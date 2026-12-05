#pragma once

/*
    The extension itself

    A language of the extension is read by the module the cli built for it, and styled by the
    style sheet beside that module. The extension registers the providers of every language,
    marks what a parser could not read, and offers the two commands of it: the inspector of
    the trees, and the restart of the languages.
*/

namespace langmaker::vscode::assets {

    inline const char* const EXTENSION_TS = R"TS(import * as path from "path";
import * as vscode from "vscode";

import { EXTENSION } from "./config";
import { Language, read_style } from "./language";
import { Inspector } from "./inspector";

const DEBOUNCE_MS = 250;

let channel: vscode.OutputChannel | null = null;
let diagnostics: vscode.DiagnosticCollection | null = null;
/** Where the extension is, and where the modules of its languages were built. */
let root = "";
let folder = "";

const languages: Language[] = [];
const registrations: vscode.Disposable[] = [];
const timers = new Map<string, NodeJS.Timeout>();

function log(message: string): void {
    if (channel === null) return;
    channel.appendLine("[" + new Date().toISOString().substring(11, 19) + "] " + message);
}

function warn(message: string): void {
    log("ERROR: " + message);
    vscode.window.showWarningMessage(EXTENSION.name + ": " + message);
}

/** The language a document is written in, when the extension holds one. */
function language_of(document: vscode.TextDocument): Language | null {
    for (const language of languages) {
        if (language.id === document.languageId) return language;
    }
    return null;
}

/** What a language could not read of a document, marked in the editor. */
function refresh(document: vscode.TextDocument): void {
    const language = language_of(document);
    if (language === null || diagnostics === null) return;

    try {
        diagnostics.set(document.uri, language.diagnostics(document));
    } catch (error) {
        warn("could not read " + path.basename(document.fileName) + ": " + error);
    }
}

/** A document is read again this long after its last change. */
function schedule(document: vscode.TextDocument): void {
    const key = document.uri.toString();
    const timer = timers.get(key);
    if (timer !== undefined) clearTimeout(timer);

    timers.set(key, setTimeout(() => {
        timers.delete(key);
        refresh(document);
        if (Inspector.current !== null) Inspector.current.update(document);
    }, DEBOUNCE_MS));
}

/** Registers what a language offers of a document: its tokens, its definitions, its tests. */
function register(language: Language): void {
    const selectors = [{ language: language.id }];

    // the legend of the tokens is the one of the whole extension, so the types and the
    // modifiers a language does not use are declared and never said
    registrations.push(vscode.languages.registerDocumentSemanticTokensProvider(
        selectors,
        {
            provideDocumentSemanticTokens: (document) => language.tokens(document, EXTENSION.types, EXTENSION.modifiers)
        },
        new vscode.SemanticTokensLegend(EXTENSION.types, EXTENSION.modifiers)
    ));

    registrations.push(vscode.languages.registerDefinitionProvider(selectors, {
        provideDefinition: (document, position) => language.definition(document, position)
    }));

    log("registered " + language.id);
}

/** Loads the modules of every language, and reads the documents which are open. */
async function start(context: vscode.ExtensionContext): Promise<void> {
    for (const config of EXTENSION.languages) {
        const style = read_style(path.join(root, config.style));
        const language = new Language(config, style);

        try {
            await language.load(folder);
        } catch (error) {
            warn("could not load the module of " + config.id + ": " + error);
            continue;
        }

        languages.push(language);
        // a language which holds no parser is styled by the grammar of its text, which the
        // editor reads of the manifest of the extension
        if (language.parsed) register(language);
    }

    for (const document of vscode.workspace.textDocuments) refresh(document);
}

function stop(): void {
    for (const registration of registrations) registration.dispose();
    registrations.length = 0;

    for (const language of languages) language.dispose();
    languages.length = 0;

    for (const timer of timers.values()) clearTimeout(timer);
    timers.clear();

    if (diagnostics !== null) diagnostics.clear();
}

/** The trees of the document of the active editor. */
function inspect(): void {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined) {
        vscode.window.showInformationMessage(EXTENSION.name + ": open a document first");
        return;
    }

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

/** The languages are the modules they were loaded from, so restarting them loads them again. */
async function restart(context: vscode.ExtensionContext): Promise<void> {
    log(EXTENSION.name + " restarting");
    stop();
    await start(context);

    for (const document of vscode.workspace.textDocuments) refresh(document);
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
    log(EXTENSION.name + " activating, " + EXTENSION.languages.length + " languages");

    await start(context);

    context.subscriptions.push(
        vscode.workspace.onDidOpenTextDocument((document) => refresh(document)),
        vscode.workspace.onDidChangeTextDocument((event) => schedule(event.document)),
        vscode.workspace.onDidCloseTextDocument((document) => {
            if (diagnostics !== null) diagnostics.delete(document.uri);
        }),
        vscode.commands.registerCommand(EXTENSION.id + ".inspect", () => inspect()),
        vscode.commands.registerCommand(EXTENSION.id + ".restart", () => restart(context)),
        new vscode.Disposable(() => stop())
    );
}

export function deactivate(): void {
    stop();
}
)TS";

}
