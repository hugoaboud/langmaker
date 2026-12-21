#pragma once

/*
    The inspector of the trees of a document

    The tree of a document is what a language says of it: the ast which the semantics of the
    language built out of its cst, or the cst of a language which holds no semantics. The tree
    is written here, for every command which shows one, and what a panel is made of is written
    by the webview of the extension: a row is the name of a node, its props, and the button
    which focuses the editor on the range of it.
*/

namespace langmaker::vscode::assets {

    /** `src/inspector.ts`: the tree of a document, and the inspector of the command. */
    inline const char* const INSPECTOR_TS = R"TS(import * as path from "path";
import * as vscode from "vscode";

import { CstNode, Node, ParseError, State, Value, is_data, is_node } from "./language";
import { Html, Panel, escape } from "./webview";

/** The tree of a document: the cst of its notation, or the ast its semantics read of it. */
export type Tab = "cst" | "ast";

/** What says the tree of a document: a language of the extension, or the live parser of one. */
export interface TreeSource {
    /** The name of the language a document of it is read by. */
    readonly display: string;
    /** Whether a document of it is read as its notation, which is a cst of the text of it. */
    readonly cst: boolean;
    /** Whether a document of it is read as its semantics, which is an ast of the nodes of it. */
    readonly ast: boolean;
    /** The tree of a document, as the source reads it. */
    state_of(document: vscode.TextDocument): State;
    /** The cst of a document, which the ast of it was read out of. */
    cst_of(document: vscode.TextDocument): CstNode | null;
}

/**
 * What a tree of a document shows open: the rows a reader opened, and the ones it closed.
 *
 * A row is named by the place it holds in the tree of the document, and not by the text it is
 * of, so that a row which is open is open again when the document is written again, and when
 * the other tree of the document is shown and this one is shown again. The root of a tree is
 * open, and a row which is not said is left as the tree begins.
 */
export class Opened {
    private readonly held = new Map<string, boolean>();

    /** Whether a row of a tree is open, as the reader left it. */
    is_open(tab: Tab, at: string): boolean {
        return this.held.get(tab + ":" + at) ?? at === "";
    }

    /** Says what a reader did to a row of a tree. */
    set(tab: Tab, at: string, open: boolean): void {
        this.held.set(tab + ":" + at, open);
    }

    /** Forgets what a reader did, which is what the tree of another document begins with. */
    clear(): void {
        this.held.clear();
    }
}

/** The tree of a document: the cst of the notation of it, or the ast its semantics read of it. */
export function tree_html(state: State, cst: CstNode | null, tab: Tab, opened: Opened): string {
    const errors = errors_html(state.errors);

    // what a document means is the ast the semantics of the language read of it, and what it is
    // written as is the cst the syntax of the language read of it
    if (tab === "cst") {
        if (cst === null) return errors + `<p class="empty">The document is not read as a cst.</p>`;
        return errors + cst_html(state, cst, "", opened);
    }

    if (state.root === null) return errors + `<p class="empty">The document is not read as an ast.</p>`;
    return errors + node_html(state, state.root, name_html(state.root.kind), "", opened);
}

/** The place a row holds under the row of a node: the prop of it, and the place in a list. */
function under(at: string, key: string): string {
    return at === "" ? key : at + "." + key;
}

/** A row of a tree which holds rows, which a reader opens and closes as it reads them. */
function details_html(tab: Tab, at: string, opened: Opened, summary: string, body: string): string {
    const open = opened.is_open(tab, at) ? " open" : "";
    return `<details data-path="${escape(at)}"${open}><summary>${summary}</summary>${body}</details>`;
}

/** The longest text of a row a tree says, which the rest of it is left out of. */
const EXCERPT = 40;

/** The text of a span of a document, as a row of a tree says it: the space of it as one space,
    and the end of it left out when it is longer than a row reads. */
function excerpt_html(state: State, start: number, end: number): string {
    const offsets = state.offsets;
    const from = offsets.toChar(Math.max(0, Math.min(start, offsets.bytes)));
    const to = offsets.toChar(Math.max(0, Math.min(end, offsets.bytes)));

    const said = state.text.slice(from, to).replace(/\s+/g, " ").trim();
    if (said === "") return "";

    const held = said.length > EXCERPT ? said.slice(0, EXCERPT).trimEnd() + "..." : said;
    return `<span class="text">${escape(held)}</span>`;
}

/** A node of a cst: the rule it is, or the kind of it when a rule does not name it. */
function cst_html(state: State, node: CstNode, at: string, opened: Opened): string {
    const name = name_html(node.rule !== undefined && node.rule !== "" ? node.rule : node.kind);
    const button = reveal_html(node.start, node.end);
    const text = excerpt_html(state, node.start, node.end);

    const children = node.children ?? [];
    if (children.length === 0) {
        return `<div class="row" data-start="${node.start}" data-end="${node.end}">${name}${button}${text}</div>`;
    }

    let body = "";
    for (let one = 0; one < children.length; one++) body += cst_html(state, children[one], under(at, String(one)), opened);
    return details_html("cst", at, opened, name + button + text, body);
}

/** A node of an ast, under the name the prop which holds it gives it. */
function node_html(state: State, node: Node, name: string, at: string, opened: Opened): string {
    let body = "";
    for (const [key, value] of Object.entries(node.props ?? {})) body += value_html(state, value, key, under(at, key), opened);
    body += errors_html(node.errors ?? []);

    const row = name + reveal_html(node.start, node.end) + excerpt_html(state, node.start, node.end);
    if (body === "") return `<div class="row" data-start="${node.start}" data-end="${node.end}">${row}</div>`;
    return details_html("ast", at, opened, row, body);
}

/** A prop of a node: the node it holds, the text of it, or the value of it. */
function value_html(state: State, value: Value, key: string, at: string, opened: Opened): string {
    // a list holds the nodes a rule read: each of them is a row of its own, named by the
    // place it holds in the list
    if (Array.isArray(value)) {
        let out = "";
        for (let one = 0; one < value.length; one++) {
            const held = value[one];
            const place = under(at, String(one));
            if (is_node(held)) out += node_html(state, held, list_name_html(held.kind, one), place, opened);
            else out += value_html(state, held, key, place, opened);
        }
        return out;
    }

    if (value === null) return "";
    if (typeof value !== "object") {
        return `<div class="row"><span class="prop">${escape(key)}</span>: <span class="type">${escape(String(value))}</span></div>`;
    }
    if (is_node(value)) {
        return node_html(state, value, `<span class="prop">${escape(key)}</span>: <span class="type">${escape(value.kind)}</span>`, at, opened);
    }
    if (is_data(value)) {
        const type = value.kind === "ref" ? "Ref" : "Text";
        const name = `<span class="prop">${escape(key)}</span>: <span class="data">${type}</span>`;
        return `<div class="row" data-start="${value.start}" data-end="${value.end}">${name}${reveal_html(value.start, value.end)}`
            + `${excerpt_html(state, value.start, value.end)}</div>`;
    }

    let out = "";
    for (const [one, held] of Object.entries(value)) out += value_html(state, held as Value, key + "." + one, under(at, one), opened);
    return out;
}

/** The name of a node, which the rule of the ast it is says. */
function name_html(name: string): string {
    return `<span class="kind">${escape(name)}</span>`;
}

/** The name of a node which a list holds, and the place it holds in the list. */
function list_name_html(name: string, at: number): string {
    return name_html(name) + `<span class="index">.${at}</span>`;
}

/** The button of a row, which focuses the editor on the range of the row. */
function reveal_html(start: number, end: number): string {
    return `<button data-start="${start}" data-end="${end}" title="Reveal in the editor">`
        + `<svg width="10" height="10" viewBox="0 0 10 10" aria-hidden="true">`
        + `<circle cx="5" cy="5" r="3.5" fill="none" stroke="currentColor"></circle>`
        + `<circle cx="5" cy="5" r="1.2" fill="currentColor"></circle></svg></button>`;
}

/** What a language could not read of a document, or why it read nothing of it. */
function errors_html(errors: ParseError[]): string {
    let out = "";
    for (const error of errors) out += `<p class="error">${escape(error.code)}: ${escape(error.message)}</p>`;
    return out;
}

/**
 * The tabs of the inspector, which say which tree of a document it shows: the notation of it,
 * which is what its syntax read, or the nodes of it, which is what its semantics read.
 */
function tabs_html(cst: boolean, ast: boolean, shown: Tab): string {
    const tab = (name: Tab, label: string, title: string, holds: boolean) => {
        const selected = name === shown ? " selected" : "";
        const disabled = holds ? "" : " disabled";
        return `<button class="tab${selected}" data-tab="${name}" title="${escape(title)}"${disabled}>${escape(label)}</button>`;
    };

    return `<div id="tabs">`
        + tab("cst", "CST", "The tree the syntax of the language read of the document", cst)
        + tab("ast", "AST", "The tree the semantics of the language read of the document", ast)
        + `</div>`;
}

/** What the inspector draws with: the tabs of a document, and the filter of a tree. */
const TAB_STYLE = `#tabs { display: flex; gap: 2px; margin-bottom: 8px;
        border-bottom: 1px solid var(--vscode-panelTitle-border, transparent); }
#tabs button.tab { padding: 4px 10px; margin: 0; border: none; border-bottom: 2px solid transparent;
        background: none; cursor: pointer; font: inherit; opacity: 0.6;
        color: var(--vscode-panelTitle-inactiveForeground, inherit); }
#tabs button.tab.selected { opacity: 1; border-bottom-color: var(--vscode-panelTitle-activeBorder, currentColor);
        color: var(--vscode-panelTitle-activeForeground, inherit); }
#tabs button.tab:disabled { opacity: 0.3; cursor: default; }`;

/** The inspector of the tree of a document, kept beside the editor. */
export class Inspector extends Panel {
    static current: Inspector | null = null;

    private source: TreeSource;
    private tab: Tab = "ast";
    private readonly opened = new Opened();

    private constructor(panel: vscode.WebviewPanel, source: TreeSource, document: vscode.TextDocument) {
        super(panel);
        this.source = source;
        this.document = document;

        this.render();
        panel.onDidDispose(() => {
            Inspector.current = null;
        });
    }

    /** Opens the inspector on a document, or moves the one which is open to it. */
    static show(source: TreeSource, document: vscode.TextDocument): Inspector {
        if (Inspector.current !== null) {
            Inspector.current.update(document, source);
            Inspector.current.panel.reveal(undefined, true);
            return Inspector.current;
        }

        const panel = vscode.window.createWebviewPanel(
            "langmaker.inspect",
            "Inspect " + path.basename(document.fileName),
            { viewColumn: vscode.ViewColumn.Beside, preserveFocus: true },
            { enableScripts: true, retainContextWhenHidden: true }
        );

        Inspector.current = new Inspector(panel, source, document);
        return Inspector.current;
    }

    /** The document the inspector is on. */
    document_of(): vscode.TextDocument {
        return this.document as vscode.TextDocument;
    }

    /** Says the tree of a document again, as the source of it reads it: a document of a
        language of the workspace is read by the language which the live server compiled. */
    update(document: vscode.TextDocument, source?: TreeSource): void {
        if (source !== undefined) this.source = source;

        // a tree of another document begins as a tree begins, and a tree of the same document
        // which is written again holds the rows which were left open
        if (this.document === null || document.uri.toString() !== this.document.uri.toString()) this.opened.clear();

        this.document = document;
        this.panel.title = "Inspect " + path.basename(document.fileName);
        this.render();
    }

    /** The tab a document is shown in: the one which was picked, when it holds a tree of it. */
    private shown(): Tab {
        if (this.holds(this.tab)) return this.tab;
        return this.holds("ast") ? "ast" : "cst";
    }

    /** Whether a tab holds a tree of the document the inspector is on. */
    private holds(tab: Tab): boolean {
        return tab === "ast" ? this.source.ast : this.source.cst;
    }

    /** What a tab of the inspector or a row of a tree said, which the editor told the panel. */
    protected on_message(message: any): void {
        if (message !== null && typeof message === "object") {
            // a tab shows the other tree of the document, which is read as it was read before
            if (message.command === "tab" && (message.tab === "cst" || message.tab === "ast")) {
                this.tab = message.tab;
                this.render();
                return;
            }

            // a row was opened or closed, which the tree of the document holds as it is
            if (message.command === "toggle" && typeof message.path === "string") {
                this.opened.set(this.shown(), message.path, message.open === true);
                return;
            }
        }

        super.on_message(message);
    }

    protected html(): Html {
        const document = this.document;
        if (document === null) {
            return { body: `<p class="empty">No document is shown: open one of a language of the extension.</p>`, style: TAB_STYLE };
        }

        const tab = this.shown();
        const state = this.source.state_of(document);
        const tree = tree_html(state, tab === "cst" ? this.source.cst_of(document) : null, tab, this.opened);

        return {
            body: tabs_html(this.holds("cst"), this.holds("ast"), tab)
                + `\n<input id="filter" type="text" placeholder="Filter by rule or prop">\n<div id="tree">${tree}</div>`,
            style: TAB_STYLE
        };
    }
}
)TS";

}
