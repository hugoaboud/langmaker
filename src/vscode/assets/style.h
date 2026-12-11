#pragma once

/*
    The style of a language

    A document is drawn in the colors of the style sheet of its language, and not in the colors of
    the theme: the extension reads a document as the language of it reads it, and draws the tokens
    of it as the sheet says they are drawn. What is drawn of a document is told of the sheet as
    the sheet says now, and is drawn again whenever the document, or the sheet of it, is written.
*/

namespace langmaker::vscode::assets {

    /** `src/style.ts`: the colors of a style sheet, drawn on the documents of a language. */
    inline const char* const STYLE_TS = R"TS(import * as vscode from "vscode";

import { Style, TokenStyle, token_style_of } from "./language";

/**
 * The colors of a style sheet, drawn on the documents of a language.
 *
 * A token of a document is drawn with the color and the font its type declares, and the ones its
 * modifiers declare over them: what is drawn is a decoration of the editor, which is drawn over
 * the colors of the theme and of the grammar of the language, so a document of a language is
 * written in the colors of the sheet of it whatever the theme is, and nothing is left to a rule
 * of the colors of the editor, which says one set of colors for every language.
 *
 * What is drawn is kept by the document it is drawn on, so a document is drawn again when the
 * sheet of it says something else, and the editors which show it are set to what was drawn.
 */

/** The key of what a token is drawn with: the tokens which are drawn alike are drawn once. */
function key_of(style: TokenStyle): string {
    return [style.color ?? "", style.italic, style.bold, style.underline].join("|");
}

/** What a document is drawn with: the settings of a token, and the ranges drawn with them. */
interface Drawn {
    key: string;
    style: TokenStyle;
    ranges: vscode.Range[];
}

/** What is drawn on a document: what it was drawn of, and the tokens it is drawn with. */
interface DrawnDocument {
    signature: string;
    tokens: Drawn[];
}

/** Draws the colors of the style sheets of the languages of the extension on their documents. */
export class Styler implements vscode.Disposable {
    /** What is drawn on a document, by the uri of it. */
    private readonly drawn = new Map<string, DrawnDocument>();
    /** The decoration types of what is drawn, by the settings of it. */
    private readonly types = new Map<string, vscode.TextEditorDecorationType>();

    /** Draws the rows of a document with what the sheet of its language says of them, as what
        the signature of it says it is: a version of a document read by a language. */
    draw(document: vscode.TextDocument, signature: string, style: Style, rows: number[][], types: string[], modifiers: string[]): void {
        const drawn: Drawn[] = [];

        for (const [line, column, length, type, bits] of rows) {
            const held = token_style_of(style, types[type], modifiers.filter((_, at) => (bits & (1 << at)) !== 0));
            const key = key_of(held);

            let one = drawn.find((it) => it.key === key);
            if (one === undefined) {
                one = { key: key, style: held, ranges: [] };
                drawn.push(one);
            }

            one.ranges.push(new vscode.Range(line, column, line, column + length));
        }

        this.drawn.set(document.uri.toString(), { signature, tokens: drawn });

        // what a document is drawn with is what the sheet of it says now, so a drawing no document
        // holds anymore is drawn no more
        const keys = new Set<string>();
        for (const held of this.drawn.values()) for (const one of held.tokens) keys.add(one.key);
        for (const [key, type] of [...this.types]) {
            if (keys.has(key)) continue;
            type.dispose();
            this.types.delete(key);
        }
        for (const one of drawn) this.type_of(one);
    }

    /** Whether what is drawn on a document is what the signature of it says, which is what a
        document is drawn again for: an editor which shows a document drawn of what it said
        before it was written shows what it said before it was written. */
    stale(document: vscode.TextDocument, signature: string): boolean {
        const held = this.drawn.get(document.uri.toString());
        return held === undefined || held.signature !== signature;
    }

    /** Sets what is drawn on an editor, which is a document the extension draws. */
    apply(editor: vscode.TextEditor): void {
        const held = this.drawn.get(editor.document.uri.toString());
        const drawn = held === undefined ? [] : held.tokens;

        // every color of a sheet is set, so that an editor which shows a document the sheet does
        // not draw anymore holds nothing of it
        for (const [key, type] of this.types) {
            const one = drawn.find((it) => it.key === key);
            editor.setDecorations(type, one === undefined ? [] : one.ranges);
        }
    }

    /** Forgets a document, which is one the extension does not draw anymore. */
    forget(document: vscode.TextDocument): void {
        this.drawn.delete(document.uri.toString());
    }

    /** Empties the editors which show a document which is not drawn anymore. */
    clear(): void {
        this.drawn.clear();
        for (const editor of vscode.window.visibleTextEditors) {
            for (const type of this.types.values()) editor.setDecorations(type, []);
        }
    }

    /** The decoration type of what a token is drawn with, which is made once. */
    private type_of(one: Drawn): vscode.TextEditorDecorationType {
        const held = this.types.get(one.key);
        if (held !== undefined) return held;

        const font: string[] = [];
        if (one.style.italic === true) font.push("italic");
        if (one.style.bold === true) font.push("bold");
        if (one.style.underline === true) font.push("underline");

        const type = vscode.window.createTextEditorDecorationType({
            color: one.style.color === null ? undefined : one.style.color,
            fontStyle: font.length === 0 ? undefined : font.join(" ")
        });

        this.types.set(one.key, type);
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
