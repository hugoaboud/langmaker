#pragma once

/*
    The webviews of the extension

    Every command which shows a tree of a document shows it in a webview of the same shape: a
    filter of it, a row for each node, and the button of a row which focuses the editor on the
    range of it. What a webview is made of is here, so a command writes what it shows and not
    how it is shown.
*/

namespace langmaker::vscode::assets {

    /** `src/webview.ts`: the html of a webview, what it says, and what it is made of. */
    inline const char* const WEBVIEW_TS = R"TS(import * as vscode from "vscode";

import { Offsets } from "./offsets";

/**
 * The webviews of the extension: what a panel is made of, and what it says to the editor.
 *
 * A panel shows a tree of a document, and a row of a tree is focused in the editor when the
 * button of it is picked. The shell of a panel, the shapes and the colors of a tree, and the
 * script which reads a row are the same for every panel of the extension: a command writes
 * what a panel shows, which is the body of it.
 */

/** What a panel says of a row of a tree: where the row is in the document. */
export interface Reveal {
    command: "reveal";
    start: number;
    end: number;
}

/** The parts of the html of a panel. */
export interface Html {
    /** What the panel shows: the body of the page. */
    body: string;
    /** What the panel draws with, after what every panel draws with. */
    style?: string;
    /** What the panel does with what it shows, after what every panel does. */
    script?: string;
}

/** What every panel draws with: the shapes of a tree, and the colors of the editor. */
export const STYLE = `body { font-family: var(--vscode-font-family); font-size: var(--vscode-font-size); color: var(--vscode-foreground); padding: 0 12px; }
input, select { box-sizing: border-box; padding: 4px 6px; margin-bottom: 8px;
        color: var(--vscode-input-foreground); background: var(--vscode-input-background);
        border: 1px solid var(--vscode-input-border, transparent); }
input { width: 100%; }
details { margin-left: 12px; }
summary { cursor: pointer; white-space: nowrap; }
div.row { margin-left: 12px; }
.kind { color: var(--vscode-symbolIcon-classForeground); }
.prop { color: var(--vscode-symbolIcon-propertyForeground); }
.type { color: var(--vscode-symbolIcon-classForeground); opacity: 0.7; }
.data, .index { color: var(--vscode-charts-purple, #b180d7); }
.text { font-style: italic; color: var(--vscode-descriptionForeground); opacity: 0.85; margin-left: 6px; }
.error { color: var(--vscode-errorForeground); }
.pass { color: var(--vscode-testing-iconPassed, #3fb950); }
.fail { color: var(--vscode-testing-iconFailed, #f85149); }
.empty { opacity: 0.5; font-style: italic; }
button { padding: 0; margin-left: 4px; border: none; background: none; cursor: pointer;
         color: var(--vscode-icon-foreground); opacity: 0.5; vertical-align: middle; }
button:hover { opacity: 1; }`;

/** What every panel does: the filter of a tree, and the button which reveals a row. */
export const SCRIPT = `const vscode = acquireVsCodeApi();
const reveal = (element) => vscode.postMessage({ command: "reveal", start: +element.dataset.start, end: +element.dataset.end });

const filter = document.getElementById("filter");
if (filter !== null) {
    filter.addEventListener("input", () => {
        const needle = filter.value.toLowerCase();
        for (const row of document.querySelectorAll("details, div.row")) {
            const text = row.textContent.toLowerCase();
            row.style.display = needle === "" || text.includes(needle) ? "" : "none";
        }
    });
}

for (const button of document.querySelectorAll("button[data-start]")) {
    button.addEventListener("click", (event) => {
        // the button reveals the row it sits on, and does not fold the tree it sits in
        event.preventDefault();
        event.stopPropagation();
        reveal(button);
    });
}

// a panel is written whole again when the document is written, so what a reader did to a row
// of a tree, or to a tab of it, is what the panel is told of
for (const row of document.querySelectorAll("details[data-path]")) {
    row.addEventListener("toggle", () => vscode.postMessage({ command: "toggle", path: row.dataset.path, open: row.open }));
}
for (const tab of document.querySelectorAll("button[data-tab]")) {
    tab.addEventListener("click", () => vscode.postMessage({ command: "tab", tab: tab.dataset.tab }));
}
for (const row of document.querySelectorAll("div.row[data-start]")) {
    row.addEventListener("click", () => reveal(row));
}`;

/** The html of a panel, of what it shows and what it says of itself. */
export function page_of(html: Html): string {
    const style = html.style === undefined ? "" : "\n" + html.style;
    const script = html.script === undefined ? "" : "\n" + html.script;

    return `<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<style>
${STYLE}${style}
</style>
</head>
<body>
${html.body}
<script>
${SCRIPT}${script}
</script>
</body>
</html>`;
}

/** A text, as an html writes it. */
export function escape(text: string | number | undefined): string {
    return String(text ?? "").replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
}

/** The range of a document a span of a language is: the parser counts bytes, the editor units. */
export function range_of(document: vscode.TextDocument, start: number, end: number): vscode.Range {
    const offsets = new Offsets(document.getText());
    const from = offsets.position(Math.max(0, Math.min(start, offsets.bytes)));
    const to = offsets.position(Math.max(0, Math.min(end, offsets.bytes)));
    return new vscode.Range(from, to);
}

/** How long the content a row revealed is lit in the editor, in milliseconds. */
const LIT = 1500;

/** What a row lights the content of, which is made once for every row of every panel. */
let lit: vscode.TextEditorDecorationType | null = null;
/** The light of the row revealed last, which the light of the row revealed next puts out. */
let lit_timer: ReturnType<typeof setTimeout> | null = null;

/** The decoration of the content of a row, which a background color lights for a moment. */
function lit_type(): vscode.TextEditorDecorationType {
    if (lit === null) {
        lit = vscode.window.createTextEditorDecorationType({
            backgroundColor: new vscode.ThemeColor("editor.findMatchHighlightBackground"),
            borderRadius: "2px"
        });
    }
    return lit;
}

/**
 * Focuses the editor on a range of a document, as a row of a panel asked for it: the cursor
 * moves to where the row begins, and the content of it is lit for a moment.
 */
export function reveal(document: vscode.TextDocument | null, message: Reveal): void {
    const editor = vscode.window.activeTextEditor;
    if (document === null || editor === undefined || editor.document !== document) return;

    const range = range_of(document, message.start, message.end);
    editor.revealRange(range, vscode.TextEditorRevealType.InCenterIfOutsideViewport);
    editor.selection = new vscode.Selection(range.start, range.start);

    // the content of the row is lit where it is written, and the light goes out on its own
    const type = lit_type();
    editor.setDecorations(type, [range]);
    if (lit_timer !== null) clearTimeout(lit_timer);
    lit_timer = setTimeout(() => {
        lit_timer = null;
        for (const one of vscode.window.visibleTextEditors) one.setDecorations(type, []);
    }, LIT);
}

/** A panel of the extension: a webview which shows a tree of a document. */
export abstract class Panel {
    protected readonly panel: vscode.WebviewPanel;
    /** The document the panel is on, which a row of it is revealed in. */
    protected document: vscode.TextDocument | null = null;

    protected constructor(panel: vscode.WebviewPanel) {
        this.panel = panel;
        this.panel.webview.onDidReceiveMessage((message) => this.on_message(message));
    }

    /** What the panel shows, and what it says of itself. */
    protected abstract html(): Html;

    /** Says the panel again: a webview is a page, and a page is written whole. */
    protected render(): void {
        this.panel.webview.html = page_of(this.html());
    }

    /** The document the panel is on, which is the one its tree is of. */
    document_of(): vscode.TextDocument | null {
        return this.document;
    }

    /** What the panel said, which a command reads for what it is. */
    protected on_message(message: any): void {
        if (message === null || typeof message !== "object") return;
        if (message.command === "reveal") reveal(this.document, message as Reveal);
    }

    dispose(): void {
        this.panel.dispose();
    }
}
)TS";

}
