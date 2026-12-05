#pragma once

/*
    The inspector of the trees of a document

    The panel shows the ast a document was read as, or the cst of it for a language which
    holds no semantics: the name of each node, the props it holds, and the errors it has.
    Picking the button of a row focuses the editor on the range of it, so what the tree says
    of a document can be read beside the document itself.
*/

namespace langmaker::vscode::assets {

    inline const char* const INSPECTOR_TS = R"TS(import * as path from "path";
import * as vscode from "vscode";

import { CstNode, Language, Node, ParseError, State, Value, is_data, is_node } from "./language";

/** The panel which shows the tree of one document, kept beside the editor. */
export class Inspector {
    static current: Inspector | null = null;

    private readonly panel: vscode.WebviewPanel;
    private document: vscode.TextDocument;
    private readonly language: Language;

    private constructor(panel: vscode.WebviewPanel, language: Language, document: vscode.TextDocument) {
        this.panel = panel;
        this.language = language;
        this.document = document;

        this.panel.webview.html = this.html();
        this.panel.onDidDispose(() => {
            Inspector.current = null;
        });
        this.panel.webview.onDidReceiveMessage((message) => {
            if (message.command !== "reveal") return;
            const editor = vscode.window.activeTextEditor;
            if (editor === undefined || editor.document !== this.document) return;
            editor.revealRange(this.document_range(message.start, message.end), vscode.TextEditorRevealType.InCenterIfOutsideViewport);
            editor.selection = new vscode.Selection(this.document.positionAt(message.start), this.document.positionAt(message.end));
        });
    }

    /** Opens the inspector on a document, or moves the one which is open to it. */
    static show(language: Language, document: vscode.TextDocument): Inspector {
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

        Inspector.current = new Inspector(panel, language, document);
        return Inspector.current;
    }

    /** The document the inspector is on. */
    document_of(): vscode.TextDocument {
        return this.document;
    }

    /** Says the tree of the document the inspector is on again. */
    update(document: vscode.TextDocument): void {
        this.document = document;
        this.panel.title = "Inspect " + path.basename(document.fileName);
        this.panel.webview.html = this.html();
    }

    dispose(): void {
        this.panel.dispose();
    }

    /** The range of the document a span of the language is, in the ranges of the editor. */
    private document_range(start: number, end: number): vscode.Range {
        const length = this.document.getText().length;
        const from = this.document.positionAt(Math.max(0, Math.min(start, length)));
        const to = this.document.positionAt(Math.max(0, Math.min(end, length)));
        return new vscode.Range(from, to);
    }

    private html(): string {
        const state = this.language.state_of(this.document);

        // what a document means is the ast which the semantics of the language read of it: a
        // language which holds none is read as the notation of it alone, so only it shows the
        // cst of a document
        const tree = this.language.config.ast ? this.ast_html(state) : this.cst_html(state);

        return `<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<style>
    body { font-family: var(--vscode-font-family); font-size: var(--vscode-font-size); color: var(--vscode-foreground); padding: 0 12px; }
    input { width: 100%; box-sizing: border-box; padding: 4px 6px; margin-bottom: 8px;
            color: var(--vscode-input-foreground); background: var(--vscode-input-background);
            border: 1px solid var(--vscode-input-border, transparent); }
    details { margin-left: 12px; }
    summary { cursor: pointer; white-space: nowrap; }
    div.row { margin-left: 12px; }
    .kind { color: var(--vscode-symbolIcon-classForeground); }
    .prop { color: var(--vscode-symbolIcon-propertyForeground); }
    .type { color: var(--vscode-symbolIcon-classForeground); opacity: 0.7; }
    .data, .index { color: var(--vscode-charts-purple, #b180d7); }
    .error { color: var(--vscode-errorForeground); }
    .empty { opacity: 0.5; font-style: italic; }
    button { padding: 0; margin-left: 4px; border: none; background: none; cursor: pointer;
             color: var(--vscode-icon-foreground); opacity: 0.5; vertical-align: middle; }
    button:hover { opacity: 1; }
</style>
</head>
<body>
<input id="filter" type="text" placeholder="Filter by rule or prop">
<div id="tree">${tree}</div>
<script>
    const vscode = acquireVsCodeApi();
    const reveal = (element) => vscode.postMessage({ command: "reveal", start: +element.dataset.start, end: +element.dataset.end });

    const filter = document.getElementById("filter");
    filter.addEventListener("input", () => {
        const needle = filter.value.toLowerCase();
        for (const row of document.querySelectorAll("details, div.row")) {
            const text = row.textContent.toLowerCase();
            row.style.display = needle === "" || text.includes(needle) ? "" : "none";
        }
    });

    for (const button of document.querySelectorAll("button")) {
        button.addEventListener("click", (event) => {
            // the button reveals the row it sits on, and does not fold the tree it sits in
            event.preventDefault();
            event.stopPropagation();
            reveal(button);
        });
    }
    for (const row of document.querySelectorAll("div.row[data-start]")) {
        row.addEventListener("click", () => reveal(row));
    }
</script>
</body>
</html>`;
    }

    /** The ast of the document, a node below the prop which holds it. */
    private ast_html(state: State): string {
        if (state.root === null) {
            return this.errors_html(state.errors) + `<p class="empty">The document is not read as an ast.</p>`;
        }
        return this.errors_html(state.errors) + this.node_html(state.root, this.name_of(state.root.kind));
    }

    /** The cst of the document, which is the tree of the notation it was read with. */
    private cst_html(state: State): string {
        if (state.cst === null) return `<p class="empty">The cst of the document is not held.</p>`;
        return this.cst_node_html(state.cst);
    }

    private cst_node_html(node: CstNode): string {
        const name = this.name_of(node.rule !== undefined && node.rule !== "" ? node.rule : node.kind);
        const button = this.reveal_html(node.start, node.end);

        if (node.children === undefined || node.children.length === 0) {
            return `<div class="row" data-start="${node.start}" data-end="${node.end}">${name}${button}</div>`;
        }

        let body = "";
        for (const child of node.children) body += this.cst_node_html(child);
        return `<details><summary>${name}${button}</summary>${body}</details>`;
    }

    /** A node of the ast, under the name the prop which holds it gives it. */
    private node_html(node: Node, name: string): string {
        let body = "";
        for (const [key, value] of Object.entries(node.props ?? {})) body += this.value_html(value, key);
        body += this.errors_html(node.errors ?? []);

        const row = name + this.reveal_html(node.start, node.end);
        if (body === "") return `<div class="row" data-start="${node.start}" data-end="${node.end}">${row}</div>`;
        return `<details><summary>${row}</summary>${body}</details>`;
    }

    private value_html(value: Value, key: string): string {
        // a list holds the nodes a rule read: each of them is a row of its own, named by the
        // place it holds in the list
        if (Array.isArray(value)) {
            let out = "";
            for (let at = 0; at < value.length; at++) {
                const one = value[at];
                if (is_node(one)) out += this.node_html(one, this.list_name_of(one.kind, at));
                else out += this.value_html(one, key);
            }
            return out;
        }

        if (value === null) return "";
        if (typeof value !== "object") {
            return `<div class="row"><span class="prop">${this.escape(key)}</span>: <span class="type">${this.escape(String(value))}</span></div>`;
        }
        if (is_node(value)) {
            return this.node_html(value, `<span class="prop">${this.escape(key)}</span>: <span class="type">${this.escape(value.kind)}</span>`);
        }
        if (is_data(value)) {
            // a value which says what it is: a text a rule read, or a reference to a node
            const type = value.kind === "ref" ? "Ref" : "Text";
            const name = `<span class="prop">${this.escape(key)}</span>: <span class="data">${type}</span>`;
            return `<div class="row" data-start="${value.start}" data-end="${value.end}">${name}${this.reveal_html(value.start, value.end)}</div>`;
        }

        let out = "";
        for (const [one, held] of Object.entries(value)) out += this.value_html(held as Value, key + "." + one);
        return out;
    }

    /** The name of a node, which the rule of the ast it is says. */
    private name_of(name: string): string {
        return `<span class="kind">${this.escape(name)}</span>`;
    }

    /** The name of a node which a list holds, and the place it holds in the list. */
    private list_name_of(name: string, at: number): string {
        return this.name_of(name) + `<span class="index">.${at}</span>`;
    }

    /** The button of a row, which focuses the editor on the range of the row. */
    private reveal_html(start: number, end: number): string {
        return `<button data-start="${start}" data-end="${end}" title="Reveal in the editor">`
            + `<svg width="10" height="10" viewBox="0 0 10 10" aria-hidden="true">`
            + `<circle cx="5" cy="5" r="3.5" fill="none" stroke="currentColor"></circle>`
            + `<circle cx="5" cy="5" r="1.2" fill="currentColor"></circle></svg></button>`;
    }

    private errors_html(errors: ParseError[]): string {
        let out = "";
        for (const error of errors) out += `<p class="error">${this.escape(error.code)}: ${this.escape(error.message)}</p>`;
        return out;
    }

    private escape(text: string | undefined): string {
        return (text ?? "").replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
    }
}
)TS";

}
