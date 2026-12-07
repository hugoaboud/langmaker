#pragma once

/*
    The style of a language

    The colors of a document are the ones of the style sheet of its language, which are drawn on
    the text of it and are not left to the colors of the theme: the tree of a document is drawn
    as the meanings of the sheet draw it, which are the spans of the tokens of it, and the text of
    a document of the live language is drawn as the patterns of the sheet draw it, since a
    language which is being written holds no grammar. What is drawn is read again whenever the
    document or the sheet is written.
*/

namespace langmaker::vscode::assets {

    /** `src/style.ts`: the patterns of a style sheet, drawn on the text of a document. */
    inline const char* const STYLE_TS = R"TS(import * as vscode from "vscode";

import { Assignment, Painted, Style } from "./language";

/**
 * The patterns of a style sheet, drawn on the text of a document.
 *
 * A style sheet styles the nodes of a document, which the parser of a language reads and the
 * editor draws as semantic tokens, and the text of a document by the patterns its `regex` block
 * declares. The patterns of a language of the extension are the TextMate grammar of it, which
 * the editor reads once, when the extension is loaded: a language which is being written is
 * styled by them as the sheet says now, and not as it said when the extension was built.
 *
 * A pattern matches the text of a document in the order the sheet declares it, so a text which
 * a pattern before it matched is drawn by that one.
 */

/** What a type of a style sheet draws: the settings of a token, and the ranges of a text. */
interface Drawn {
    /** The key of a pattern, which is the type and the modifiers it is drawn with. */
    key: string;
    color: string | null;
    italic: boolean;
    bold: boolean;
    underline: boolean;
    ranges: vscode.Range[];
}

/** The key of a pattern of a style sheet: the type it draws, and the modifiers of it. */
function key_of(assignment: Assignment): string {
    return [assignment.type, ...assignment.modifiers].join(".");
}

/** What a key of a token names: the type it is drawn as, and the modifiers of it. */
function assignment_of(key: string): Assignment {
    const [type, ...modifiers] = key.split(".");
    return { selector: key, type: type, modifiers: modifiers };
}

/** The settings a type draws its tokens with, and what a modifier of it adds to them. */
function settings_of(style: Style, assignment: Assignment): { color: string | null; italic: boolean; bold: boolean; underline: boolean } {
    let color: string | null = null;
    let italic = false;
    let bold = false;
    let underline = false;

    for (const one of style.types) {
        if (one.name !== assignment.type) continue;
        color = one.color ?? null;
        italic = one.italic === true;
        bold = one.bold === true;
        underline = one.underline === true;
    }

    // a modifier draws what it adds to the type it is of, and its color when the type holds
    // none of its own, as a token of the editor is drawn by the legend of the language
    for (const name of assignment.modifiers) {
        for (const one of style.modifiers) {
            if (one.name !== name) continue;
            if (color === null && one.color != null) color = one.color;
            italic = italic || one.italic === true;
            bold = bold || one.bold === true;
            underline = underline || one.underline === true;
        }
    }

    return { color, italic, bold, underline };
}

/**
 * The place a span of a text takes among the ones which are drawn already, or -1 when one of
 * them is drawn on it. The spans are kept in the order they start at, and none of them overlaps
 * another, so the first one which ends after a span starts is the only one it could overlap.
 */
function place_of(taken: number[][], start: number, end: number): number {
    let low = 0;
    let high = taken.length;
    while (low < high) {
        const mid = (low + high) >> 1;
        if (taken[mid][1] <= start) low = mid + 1;
        else high = mid;
    }

    if (low < taken.length && taken[low][0] < end) return -1;
    return low;
}

/** The spans of a text a pattern matches, up to the ones which are drawn already. */
function spans_of(text: string, pattern: string, taken: number[][]): number[][] {
    let regex: RegExp;
    // a pattern which is not one matches nothing, and a text is not a language for it
    try {
        regex = new RegExp(pattern, "gm");
    } catch {
        return [];
    }

    const out: number[][] = [];
    let found: RegExpExecArray | null = null;
    while ((found = regex.exec(text)) !== null) {
        // a pattern which matches no text matches it everywhere, and reading it again reads
        // the text after it
        if (found[0].length === 0) {
            regex.lastIndex++;
            continue;
        }

        let start = found.index;
        let end = start + found[0].length;

        // the spaces around a match are no part of it, as no node of a tree begins or ends on
        // one, and a pattern of spaces alone draws nothing
        while (start < end && /\s/.test(text[start])) start++;
        while (end > start && /\s/.test(text[end - 1])) end--;
        if (end <= start) continue;

        const at = place_of(taken, start, end);
        if (at < 0) continue;
        taken.splice(at, 0, [start, end]);

        out.push([start, end]);
    }

    return out;
}

/** The styler of the live language: the patterns of its sheet, drawn as the sheet is written. */
export class Styler implements vscode.Disposable {
    /** What is drawn on a document, by the uri of it. */
    private readonly drawn = new Map<string, Drawn[]>();
    /** The decoration types of what is drawn, by the key of a pattern. */
    private readonly types = new Map<string, vscode.TextEditorDecorationType>();

    /**
     * Draws what the style sheet of a language says of a document, as the document is now: the
     * spans of the tree of it which the sheet gives a type to, and, of a document of the live
     * language, the text of it which a pattern of the sheet matches, since it holds no grammar.
     */
    draw(document: vscode.TextDocument, style: Style, painted: Painted[] = [], patterns = true): void {
        const text = document.getText();
        const taken: number[][] = [];
        const drawn: Drawn[] = [];

        // the tree of a document is drawn as the meanings of its sheet draw it, and a span a
        // node is drawn with is no span of a pattern of the text
        for (const one of painted) {
            const range = new vscode.Range(one.line, one.column, one.line, one.column + one.length);
            const at = place_of(taken, document.offsetAt(range.start), document.offsetAt(range.end));
            if (at < 0) continue;
            taken.splice(at, 0, [document.offsetAt(range.start), document.offsetAt(range.end)]);

            const key = one.key;
            let held = drawn.find((it) => it.key === key);
            if (held === undefined) {
                held = { key: key, ...settings_of(style, assignment_of(key)), ranges: [] };
                drawn.push(held);
            }
            held.ranges.push(range);
        }

        for (const assignment of patterns ? style.regex : []) {
            const key = key_of(assignment);
            const spans = spans_of(text, assignment.selector, taken);
            if (spans.length === 0) continue;

            // a sheet which draws a type more than once draws it once, with every span of it
            let one = drawn.find((it) => it.key === key);
            if (one === undefined) {
                one = { key, ...settings_of(style, assignment), ranges: [] };
                drawn.push(one);
            }

            for (const [start, end] of spans) {
                one.ranges.push(new vscode.Range(document.positionAt(start), document.positionAt(end)));
            }
        }

        this.drawn.set(document.uri.toString(), drawn);

        // the types a sheet draws with are the ones of the sheet as it is now, so the ones
        // which are gone are disposed of
        const keys = new Set(drawn.map((one) => one.key));
        for (const [key, type] of [...this.types]) {
            if (keys.has(key)) continue;
            type.dispose();
            this.types.delete(key);
        }
        for (const one of drawn) this.type_of(one);
    }

    /** Draws what is read on an editor, which is a document of the live language when it is. */
    apply(editor: vscode.TextEditor): void {
        const drawn = this.drawn.get(editor.document.uri.toString()) ?? [];

        // every type of the sheet is set, so that a document which the sheet does not draw
        // anymore holds nothing of it
        for (const [key, type] of this.types) {
            const one = drawn.find((it) => it.key === key);
            editor.setDecorations(type, one === undefined ? [] : one.ranges);
        }
    }

    /** Forgets a document, which is one the live language does not read anymore. */
    forget(document: vscode.TextDocument): void {
        this.drawn.delete(document.uri.toString());
    }

    /** Forgets every document, and empties the editors which show one. */
    clear(): void {
        this.drawn.clear();
        for (const editor of vscode.window.visibleTextEditors) {
            for (const type of this.types.values()) editor.setDecorations(type, []);
        }
    }

    /** The decoration type of what a pattern draws, which is made once. */
    private type_of(drawn: Drawn): vscode.TextEditorDecorationType {
        const held = this.types.get(drawn.key);
        if (held !== undefined) return held;

        const fontStyle: string[] = [];
        if (drawn.italic) fontStyle.push("italic");
        if (drawn.bold) fontStyle.push("bold");
        if (drawn.underline) fontStyle.push("underline");

        const type = vscode.window.createTextEditorDecorationType({
            color: drawn.color === null ? undefined : drawn.color,
            fontStyle: fontStyle.length === 0 ? undefined : fontStyle.join(" "),
            rangeBehavior: vscode.DecorationRangeBehavior.ClosedClosed
        });

        this.types.set(drawn.key, type);
        return type;
    }

    dispose(): void {
        for (const type of this.types.values()) type.dispose();
        this.types.clear();
        this.drawn.clear();
    }
}
)TS";

}
