#pragma once

/*
    The text of a document, as the extension reads it

    The tree a parser says of a document is made of byte offsets, and the positions of an
    editor are UTF-16 code units: a character outside the basic plane is four bytes of text
    and two units of an editor, so the two are mapped once for each version of a document.
*/

namespace langmaker::vscode::assets {

    inline const char* const OFFSETS_TS = R"TS(import * as vscode from "vscode";

/**
 * The offsets of a document: the byte the parser counts, and the position the editor does.
 *
 * The text of a document is read once, so that a byte is a line and a column in one step.
 */
export class Offsets {
    /** How many bytes the text is. */
    readonly bytes: number = 0;
    /** How many code units the text is. */
    readonly chars: number = 0;

    /** The byte a line starts at. */
    private readonly byteLines: number[] = [0];
    /** The code unit a line starts at. */
    private readonly charLines: number[] = [0];
    /** The characters outside the basic plane: the byte, the bytes they add, the unit. */
    private readonly extra: number[][] = [];

    constructor(text: string) {
        this.chars = text.length;

        let bytes = 0;
        for (let at = 0; at < text.length; at++) {
            const code = text.codePointAt(at) ?? 0;
            const size = code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
            // an editor counts a character outside the basic plane as the two units it is
            // written as, and every other one as a single unit
            const units = code < 0x10000 ? 1 : 2;
            if (size > units) this.extra.push([bytes, size - units, at]);

            bytes += size;
            // a line ends at a line feed, or at a carriage return which no line feed follows:
            // `\r\n` is one end, and `\r` alone is another
            if (code === 0x0a || (code === 0x0d && text.charCodeAt(at + 1) !== 0x0a)) {
                this.byteLines.push(bytes);
                this.charLines.push(at + 1);
            }
            if (code > 0xffff) at++;
        }
        this.bytes = bytes;
    }

    /** The code unit a byte is at. */
    toChar(byte: number): number {
        let extra = 0;
        for (const it of this.extra) {
            if (it[0] >= byte) break;
            extra += it[1];
        }
        return byte - extra;
    }

    /** The byte a code unit is at. */
    toByte(at: number): number {
        let extra = 0;
        for (const it of this.extra) {
            if (it[2] >= at) break;
            extra += it[1];
        }
        return at + extra;
    }

    /** The line a byte is on, counted from zero. */
    line(byte: number): number {
        let low = 0;
        let high = this.byteLines.length - 1;
        while (low < high) {
            const mid = Math.ceil((low + high) / 2);
            if (this.byteLines[mid] <= byte) low = mid;
            else high = mid - 1;
        }
        return low;
    }

    /** The column a byte is at, in code units of the line it is on. */
    column(byte: number): number {
        const line = this.line(byte);
        return this.toChar(byte) - this.toChar(this.byteLines[line]);
    }

    /** The byte the line of a byte ends at, before the end of it. */
    lineEnd(byte: number): number {
        const line = this.line(byte);
        if (line + 1 >= this.byteLines.length) return this.bytes;
        return Math.max(this.byteLines[line], this.byteLines[line + 1] - 1);
    }

    /** The position of an editor a byte is at. */
    position(byte: number): vscode.Position {
        return new vscode.Position(this.line(byte), this.column(byte));
    }

    /** The range of an editor a span of bytes is. */
    range(start: number, end: number): vscode.Range {
        return new vscode.Range(this.position(start), this.position(end));
    }

    /** The code unit a position of an editor is at. */
    charOf(position: vscode.Position): number {
        const line = Math.min(position.line, this.charLines.length - 1);
        return Math.min(this.charLines[line] + position.character, this.chars);
    }

    /** The byte a position of an editor is at. */
    byteOf(position: vscode.Position): number {
        return this.toByte(this.charOf(position));
    }
}

/** The text of a span, without the whitespace it begins or ends on. */
export function trimmed(text: string, offsets: Offsets, start: number, end: number): { start: number; end: number } {
    let from = offsets.toChar(Math.max(0, Math.min(start, offsets.bytes)));
    let to = offsets.toChar(Math.max(0, Math.min(end, offsets.bytes)));

    while (from < to && is_space(text.charCodeAt(from))) from++;
    while (to > from && is_space(text.charCodeAt(to - 1))) to--;

    return { start: offsets.toByte(from), end: offsets.toByte(to) };
}

/** Whether a character of a text is space, which no span of a tree begins or ends on. */
export function is_space(code: number): boolean {
    return code === 0x20 || code === 0x09 || code === 0x0a || code === 0x0d;
}
)TS";

}
