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

/** What says the tree of a document: a language of the extension, or the live parser of one. */
export interface TreeSource {
    /** The name of the language a document of it is read by. */
    readonly display: string;
    /** Whether the tree of a document is its ast, and not the cst of the notation of it. */
    readonly ast: boolean;
    /** The tree of a document, as the source reads it. */
    state_of(document: vscode.TextDocument): State;
}

/** The tree of a document: the ast of it, or the cst of a language which holds no semantics. */
export function tree_html(state: State, ast: boolean): string {
    // what a document means is the ast the semantics of the language read of it, and a
    // language which holds none is read as the notation of it alone
    if (!ast) {
        if (state.cst === null) return errors_html(state.errors) + `<p class="empty">The document is not read as a cst.</p>`;
        return cst_html(state.cst);
    }
    if (state.root === null) return errors_html(state.errors) + `<p class="empty">The document is not read as an ast.</p>`;
    return errors_html(state.errors) + node_html(state.root, name_html(state.root.kind));
}

/** A node of a cst: the rule it is, or the kind of it when a rule does not name it. */
function cst_html(node: CstNode): string {
    const name = name_html(node.rule !== undefined && node.rule !== "" ? node.rule : node.kind);
    const button = reveal_html(node.start, node.end);

    if (node.children === undefined || node.children.length === 0) {
        return `<div class="row" data-start="${node.start}" data-end="${node.end}">${name}${button}</div>`;
    }

    let body = "";
    for (const child of node.children) body += cst_html(child);
    return `<details><summary>${name}${button}</summary>${body}</details>`;
}

/** A node of an ast, under the name the prop which holds it gives it. */
function node_html(node: Node, name: string): string {
    let body = "";
    for (const [key, value] of Object.entries(node.props ?? {})) body += value_html(value, key);
    body += errors_html(node.errors ?? []);

    const row = name + reveal_html(node.start, node.end);
    if (body === "") return `<div class="row" data-start="${node.start}" data-end="${node.end}">${row}</div>`;
    return `<details><summary>${row}</summary>${body}</details>`;
}

/** A prop of a node: the node it holds, the text of it, or the value of it. */
function value_html(value: Value, key: string): string {
    // a list holds the nodes a rule read: each of them is a row of its own, named by the
    // place it holds in the list
    if (Array.isArray(value)) {
        let out = "";
        for (let at = 0; at < value.length; at++) {
            const one = value[at];
            if (is_node(one)) out += node_html(one, list_name_html(one.kind, at));
            else out += value_html(one, key);
        }
        return out;
    }

    if (value === null) return "";
    if (typeof value !== "object") {
        return `<div class="row"><span class="prop">${escape(key)}</span>: <span class="type">${escape(String(value))}</span></div>`;
    }
    if (is_node(value)) {
        return node_html(value, `<span class="prop">${escape(key)}</span>: <span class="type">${escape(value.kind)}</span>`);
    }
    if (is_data(value)) {
        const type = value.kind === "ref" ? "Ref" : "Text";
        const name = `<span class="prop">${escape(key)}</span>: <span class="data">${type}</span>`;
        return `<div class="row" data-start="${value.start}" data-end="${value.end}">${name}${reveal_html(value.start, value.end)}</div>`;
    }

    let out = "";
    for (const [one, held] of Object.entries(value)) out += value_html(held as Value, key + "." + one);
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

/** The inspector of the tree of a document, kept beside the editor. */
export class Inspector extends Panel {
    static current: Inspector | null = null;

    private readonly source: TreeSource;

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
            Inspector.current.update(document);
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

    /** Says the tree of the document the inspector is on again. */
    update(document: vscode.TextDocument): void {
        this.document = document;
        this.panel.title = "Inspect " + path.basename(document.fileName);
        this.render();
    }

    protected html(): Html {
        const document = this.document;
        const tree = document === null
            ? `<p class="empty">No document is shown: open one of a language of the extension.</p>`
            : tree_html(this.source.state_of(document), this.source.ast);

        return {
            body: `<input id="filter" type="text" placeholder="Filter by rule or prop">\n<div id="tree">${tree}</div>`
        };
    }
}
)TS";

}
