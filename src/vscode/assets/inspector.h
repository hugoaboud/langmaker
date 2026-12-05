#pragma once

/*
    The inspector of the trees of a document

    The panel shows the cst a document was read as, and the ast the semantics of the language
    built out of it: the kind of each node, the text of it, the props it holds, and the errors
    it has. A node is revealed in the editor when its row is picked, so what the tree says of
    a document can be read beside the document itself.
*/

namespace langmaker::vscode::assets {

    inline const char* const INSPECTOR_TS = R"TS(import * as path from "path";
import * as vscode from "vscode";

import { Language, State, Value, is_data, is_node } from "./language";

/** The panel which shows the trees of one document, kept beside the editor. */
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

    /** Says the trees of the document the inspector is on again. */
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
        const ast = this.ast_html(state);
        const cst = this.cst_html(state);

        return `<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<style>
    body { font-family: var(--vscode-font-family); font-size: var(--vscode-font-size); color: var(--vscode-foreground); padding: 0 12px; }
    h2 { font-size: 1em; margin: 16px 0 6px; text-transform: uppercase; letter-spacing: 0.05em; opacity: 0.7; }
    input { width: 100%; box-sizing: border-box; padding: 4px 6px; margin-bottom: 8px;
            color: var(--vscode-input-foreground); background: var(--vscode-input-background);
            border: 1px solid var(--vscode-input-border, transparent); }
    details { margin-left: 12px; }
    summary { cursor: pointer; white-space: nowrap; }
    .kind { color: var(--vscode-symbolIcon-classForeground); }
    .prop { color: var(--vscode-symbolIcon-propertyForeground); }
    .span { opacity: 0.5; }
    .text { color: var(--vscode-symbolIcon-stringForeground); }
    .error { color: var(--vscode-errorForeground); }
    .empty { opacity: 0.5; font-style: italic; }
</style>
</head>
<body>
<input id="filter" type="text" placeholder="Filter by kind, prop or text">
<h2>The ast</h2>
<div id="ast">${ast}</div>
<h2>The cst</h2>
<div id="cst">${cst}</div>
<script>
    const vscode = acquireVsCodeApi();
    const filter = document.getElementById("filter");
    filter.addEventListener("input", () => {
        const needle = filter.value.toLowerCase();
        for (const node of document.querySelectorAll("details, li")) {
            const text = node.textContent.toLowerCase();
            node.style.display = needle === "" || text.includes(needle) ? "" : "none";
        }
    });
    for (const row of document.querySelectorAll("summary[data-start]")) {
        row.addEventListener("click", (event) => {
            if (event.target !== row) return;
            vscode.postMessage({ command: "reveal", start: +row.dataset.start, end: +row.dataset.end });
        });
    }
</script>
</body>
</html>`;
    }

    /** The ast of the document, a node below the prop which holds it. */
    private ast_html(state: State): string {
        if (state.root === null) return `<p class="empty">This language holds no ast: it has no gsf.</p>`;

        let out = "";
        for (const error of state.errors) out += `<p class="error">${this.escape(error.code)}: ${this.escape(error.message)}</p>`;
        return out + this.node_html(state.root, "");
    }

    /** The cst of the document, which is the tree of the notation it was read with. */
    private cst_html(state: State): string {
        if (state.cst === null) return `<p class="empty">The cst of the document is not held.</p>`;
        return this.cst_node_html(state.cst, "");
    }

    private node_html(node: any, prop: string): string {
        const head = prop === ""
            ? `<span class="kind">${this.escape(node.kind)}</span>`
            : `<span class="prop">${this.escape(prop)}</span>: <span class="kind">${this.escape(node.kind)}</span>`;

        let body = "";
        for (const [key, value] of Object.entries(node.props ?? {})) body += this.value_html(value as Value, key);
        for (const error of node.errors ?? []) body += `<p class="error">${this.escape(error.code)}: ${this.escape(error.message)}</p>`;

        return `<details><summary data-start="${node.start}" data-end="${node.end}">${head}
            <span class="span">[${node.start}:${node.end}]</span>
            <span class="text">${this.escape(this.sample(node.text))}</span></summary>${body}</details>`;
    }

    private value_html(value: Value, key: string): string {
        if (Array.isArray(value)) {
            let out = "";
            for (const one of value) out += this.value_html(one, key);
            return out;
        }
        if (value === null) return "";
        if (typeof value !== "object") return `<div class="prop">${this.escape(key)}: <span class="text">${this.escape(String(value))}</span></div>`;
        if (is_node(value)) return this.node_html(value, key);
        if (is_data(value)) {
            return `<div class="prop">${this.escape(key)}: <span class="text">${this.escape(this.sample(value.text))}</span>
                <span class="span">[${value.start}:${value.end}]</span></div>`;
        }

        let out = "";
        for (const [one, held] of Object.entries(value)) out += this.value_html(held as Value, key + "." + one);
        return out;
    }

    private cst_node_html(node: any, depth: string): string {
        const kind = node.rule === undefined ? node.kind : node.kind + "(" + node.rule + ")";

        let body = "";
        for (const child of node.children ?? []) body += this.cst_node_html(child, depth + " ");

        const head = `<span class="kind">${this.escape(kind)}</span>
            <span class="span">[${node.start}:${node.end}]</span>`;

        if (node.children === undefined) return `<div>${head}</div>`;
        return `<details><summary data-start="${node.start}" data-end="${node.end}">${head}</summary>${body}</details>`;
    }

    /** The text of a node, cut to one line, so a row of the tree stays a row. */
    private sample(text: string | undefined): string {
        if (text === undefined) return "";
        const one = text.replace(/\s+/g, " ").trim();
        return one.length > 60 ? one.substring(0, 57) + "..." : one;
    }

    private escape(text: string | undefined): string {
        return (text ?? "").replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
    }
}
)TS";

}
