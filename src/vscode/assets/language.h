#pragma once

/*
    The languages of the extension

    A language is a wasm module and the style sheet of it: the module reads a document and
    says the tree of it, and the style sheet says what the types of the editor the nodes of
    that tree are. What a language says of a document is kept, so a hover, a definition and
    a token of a document are read of one parse of it.
*/

namespace langmaker::vscode::assets {

    inline const char* const LANGUAGE_TS = R"TS(import * as fs from "fs";
import * as path from "path";
import * as vscode from "vscode";

import { LanguageConfig } from "./config";
import { Offsets, trimmed } from "./offsets";

/** An error of a document: what it is, and where it is, when the parser knows. */
export interface ParseError {
    code: string;
    message: string;
    start?: number;
    end?: number;
}

/** A value of a prop: what it is, where it was read, and the text of it. */
export interface Text {
    kind: "text";
    start: number;
    end: number;
    text: string;
}

/** A reference: the name of a node of the ast, the text of it, and what it names. */
export interface Ref {
    kind: "ref";
    start: number;
    end: number;
    text: string;
    /** The path of the rule it names, which is the rule of the node, and the prop of it the
        name is read of: `Type` or `Type.prop`. */
    target?: string;
}

/** A node of an ast, as the module says it. */
export interface Node {
    kind: string;
    start: number;
    end: number;
    text: string;
    errors?: ParseError[];
    props?: { [key: string]: Value };
}

/** A node of a cst, for a language which holds no ast. */
export interface CstNode {
    kind: string;
    rule?: string;
    term?: number;
    start: number;
    end: number;
    children?: CstNode[];
}

export type Value = Node | Value[] | { [key: string]: Value } | Text | Ref | string | number | boolean | null;

/** What a module says of a document. */
interface Answer {
    ok: boolean;
    ast?: Node;
    cst?: CstNode;
    errors?: ParseError[];
}

/** The rows a document is drawn with, and the version of the document they are the rows of. */
interface Rows {
    version: number;
    rows: number[][];
}

/** The spans of the tree of a document, and the version of the document they were read of. */
interface Spans {
    version: number;
    spans: number[][];
}

/** A type of the editor, as the style sheet of a language declares it. */
export interface StyleType {
    name: string;
    color?: string | null;
    italic?: boolean | null;
    bold?: boolean | null;
    underline?: boolean | null;
}

/** What a token of a document is drawn with, when a style sheet declares it. */
export interface TokenStyle {
    color: string | null;
    italic: boolean | null;
    bold: boolean | null;
    underline: boolean | null;
}

/** An assignment of the style sheet: what a node, a prop or a regex is styled as. */
export interface Assignment {
    selector: string;
    type: string;
    modifiers: string[];
}

/** The style sheet of a language, as the cli wrote it. */
export interface Style {
    types: StyleType[];
    modifiers: StyleType[];
    semantics: Assignment[];
    regex: Assignment[];
}

/** Whether a value of a prop is a text or a reference, and not a node. */
export function is_data(value: Value): value is Text | Ref {
    if (value === null || typeof value !== "object" || Array.isArray(value)) return false;
    const kind = (value as Text).kind;
    return (kind === "text" || kind === "ref") && (value as Node).props === undefined;
}

/** Whether a value of a prop is a node of the ast. */
export function is_node(value: Value): value is Node {
    return value !== null && typeof value === "object" && !Array.isArray(value) && (value as Node).props !== undefined;
}

/**
 * What a language said of a document: the tree of it, the errors of that tree, and the
 * nodes of it in the order they were read, which the providers of the language walk.
 */
export class State {
    readonly version: number;
    readonly text: string;
    readonly offsets: Offsets;
    readonly root: Node | null;
    readonly cst: CstNode | null;
    readonly nodes: Node[] = [];
    readonly errors: ParseError[] = [];
    /** The nodes of the tree by the kind they are of, which a style sheet names, read once. */
    private readonly kinds = new Map<string, Node[]>();

    constructor(version: number, text: string, answer: Answer) {
        this.version = version;
        this.text = text;
        this.offsets = new Offsets(text);
        this.root = answer.ast ?? null;
        this.cst = answer.cst ?? null;
        this.errors = answer.errors ?? [];

        if (this.root !== null) this.collect(this.root, this.nodes);
    }

    /** The nodes of one kind, which is what a rule of a sheet names: a sheet is drawn by the
        kinds it names, and not by every node of a document. */
    nodes_of(kind: string): Node[] {
        const held = this.kinds.get(kind);
        if (held !== undefined) return held;

        const out: Node[] = [];
        for (const node of this.nodes) {
            if (node.kind === kind) out.push(node);
        }

        this.kinds.set(kind, out);
        return out;
    }

    /** The nodes of a tree, a node before the nodes it holds. */
    private collect(node: Node, out: Node[]): void {
        out.push(node);
        for (const error of node.errors ?? []) this.errors.push(error);
        for (const value of Object.values(node.props ?? {})) this.values_of(value, out);
    }

    /** The nodes a value of a prop holds, however deep it is held. */
    private values_of(value: Value, out: Node[]): void {
        if (Array.isArray(value)) {
            for (const one of value) this.values_of(one, out);
            return;
        }
        if (is_node(value)) {
            this.collect(value, out);
            return;
        }
        if (value !== null && typeof value === "object") {
            for (const one of Object.values(value)) this.values_of(one as Value, out);
        }
    }

    /** The range of an editor a span of bytes is. */
    range(start: number, end: number): vscode.Range {
        return this.offsets.range(start, end);
    }

    /** The prop of a node a selector names, as `Kind.prop` writes it. */
    prop(node: Node, key: string): Value | null {
        const props = node.props;
        if (props === undefined) return null;
        const value = props[key];
        return value === undefined ? null : value;
    }
}

/** What a tree could not read of a document, as the editor marks it. */
export function diagnostics_of(state: State, display: string): vscode.Diagnostic[] {
    const out: vscode.Diagnostic[] = [];

    for (const error of state.errors) {
        // an error which knows where it is is marked there, and one which does not is marked
        // at the start of the document
        const start = Math.min(error.start ?? 0, state.offsets.bytes);
        const end = Math.min(error.end ?? start, state.offsets.bytes);
        const span = trimmed(state.text, state.offsets, start, end);
        // an error which is on the spaces between the texts of a document is marked where
        // they start, since a mark after them says the text after it is what is not read
        const from = span.end > span.start ? span.start : start;
        const range = state.range(from, Math.max(span.end, from));

        const one = new vscode.Diagnostic(range, error.message, vscode.DiagnosticSeverity.Error);
        one.code = error.code;
        one.source = display;
        out.push(one);
    }

    return out;
}

/** The references a value of a prop holds. */
function refs_of(value: Value, out: (ref: Ref) => void): void {
    if (Array.isArray(value)) {
        for (const one of value) refs_of(one, out);
        return;
    }
    if (is_data(value)) {
        if (value.kind === "ref") out(value);
        return;
    }
    if (value !== null && typeof value === "object") {
        for (const one of Object.values(value)) refs_of(one as Value, out);
    }
}

/** The name a node is known by, which is the prop a rule of the ast names it with, or the text
    of the node, which a rule which holds a single name reads whole. */
function name_of(state: State, node: Node): string {
    for (const key of ["name", "key", "id"]) {
        const value = state.prop(node, key);
        if (value !== null && is_data(value)) return value.text;
    }
    return node.text.trim();
}

/** The reference a byte of a document is of, or nothing when the text there is no reference. */
function reference_at(state: State, at: number): Ref | null {
    let found: Ref | null = null;

    for (const node of state.nodes) {
        for (const value of Object.values(node.props ?? {})) {
            refs_of(value, (one) => {
                if (found === null && one.start <= at && at <= one.end) found = one;
            });
        }
    }

    return found;
}

/**
 * The span of the declaration a reference names, which is the node of the type the reference was
 * read with, and the prop of it its name is read of: which is what the gsf of a language says a
 * reference is, and not what a style sheet says of it, so a document is read by a language which
 * styles nothing. Of the declarations of a name, the one nearest before the reference is the one
 * it names, and one which no reference follows is the first of them.
 */
function definition_of(state: State, at: number): number[] | null {
    const reference = reference_at(state, at);
    if (reference === null) return null;

    const target = reference.target ?? "";
    if (target === "" || reference.text === "") return null;

    const dot = target.indexOf(".");
    const kind = dot < 0 ? target : target.substring(0, dot);
    const key = dot < 0 ? null : target.substring(dot + 1);

    let held: number[] | null = null;
    for (const node of state.nodes) {
        if (node.kind !== kind) continue;

        // the name of a node is the prop the target says it is read of, or the name it is known by
        const value = key === null ? null : state.prop(node, key);
        const named = value !== null && is_data(value) ? value.text : key === null ? name_of(state, node) : "";
        if (named !== reference.text) continue;

        const span = value !== null && is_data(value) ? [value.start, value.end] : [node.start, node.end];
        if (held === null || node.start <= at) held = span;
    }

    return held;
}

/** Where in a document the declaration is written which the text under a position names, or
    nothing when the text there names none, which is where a reference goes to. */
export function definition_in(document: vscode.TextDocument, state: State, position: vscode.Position): vscode.Location | null {
    const span = definition_of(state, state.offsets.byteOf(position));
    if (span === null) return null;

    return new vscode.Location(document.uri, state.range(span[0], span[1]));
}

/** The spans a value of a prop holds, as the text of the document reads them. */
function leaves_of(value: Value, out: (start: number, end: number) => void): void {
    if (Array.isArray(value)) {
        for (const one of value) leaves_of(one, out);
        return;
    }
    if (value === null) return;
    if (typeof value === "object") {
        if (is_data(value) || is_node(value)) {
            out(value.start, value.end);
            return;
        }
        for (const one of Object.values(value)) leaves_of(one as Value, out);
    }
}

/**
 * The spans a style sheet assigns a type to, as a tree of a document is read by it: the nodes
 * it names, the props of them, and the references which name a node of a type. A span is the
 * byte it starts at, the byte it ends at, the type it is drawn as, and the modifiers of it,
 * which are the bits of the legend of the language.
 */
export function tokens_of(state: State, style: Style, types: string[], modifiers: string[]): number[][] {
    const spans: number[][] = [];

    const push = (start: number, end: number, type: string, mods: string[]) => {
        const at = types.indexOf(type);
        if (at < 0 || end <= start) return;

        let bits = 0;
        for (const modifier of mods) {
            const bit = modifiers.indexOf(modifier);
            if (bit >= 0) bits |= 1 << bit;
        }

        const span = trimmed(state.text, state.offsets, start, end);
        if (span.end <= span.start) return;
        spans.push([span.start, span.end, at, bits]);
    };

    for (const assignment of style.semantics) {
        const selector = assignment.selector;

        // `ref<Type>` styles the references which name a node of that type
        const reference = /^ref\s*<\s*([^>]+)\s*>$/.exec(selector);
        if (reference !== null) {
            for (const node of state.nodes) {
                for (const value of Object.values(node.props ?? {})) {
                    refs_of(value, (one) => push(one.start, one.end, assignment.type, assignment.modifiers));
                }
            }
            continue;
        }

        // `Type.prop` styles a prop of a node, and `Type` the node itself
        const dot = selector.indexOf(".");
        const kind = dot < 0 ? selector : selector.substring(0, dot);
        const key = dot < 0 ? null : selector.substring(dot + 1);

        for (const node of state.nodes_of(kind)) {
            if (key === null) {
                push(node.start, node.end, assignment.type, assignment.modifiers);
                continue;
            }
            const value = state.prop(node, key);
            if (value === null) continue;
            leaves_of(value, (start, end) => push(start, end, assignment.type, assignment.modifiers));
        }
    }

    return spans;
}

/**
 * The tokens of a document, as the editor reads them: the line a token is on, the column of it,
 * the length of it, the type it is drawn as, and the modifiers of it, which are the bits of the
 * legend of the language.
 *
 * An editor reads a token of one line, and reads no token which another one covers: the span of
 * a node holds the spans of the nodes it holds, so the ones which are read are the spans of what
 * a node holds, which say more of a text than the node says, and the span of the node itself is
 * read of what of it they leave. The span of a node which holds spans is thus read line by line,
 * as the spans of the lines it is of.
 *
 * A byte is read by one token, which is what a byte read once says: the spans are read from the
 * last of them to the first, and a span is read of the bytes of it which no span holds, so the
 * spans of a document are read in one walk of the bytes of it for each span which holds them.
 */
export function tokens_in_lines(spans: number[][], offsets: Offsets, text: string): number[][] {
    // the span of a node comes before the spans of the nodes it holds, and a span of a text
    // comes before a span of a text it holds, so a span comes after the ones it covers
    const ordered = spans.slice().sort((one, other) => one[0] - other[0] || other[1] - one[1]);

    // what each byte of the document is read by, which is a token of one span, and the pieces
    // of the spans which are read, in the order they are read
    const taken = new Uint8Array(offsets.bytes + 1);
    const pieces: number[][] = [];

    for (let at = ordered.length - 1; at >= 0; at--) {
        const span = ordered[at];
        const end = Math.min(span[1], offsets.bytes);

        let from = Math.max(0, span[0]);
        while (from < end) {
            if (taken[from] !== 0) {
                from++;
                continue;
            }

            let to = from;
            while (to < end && taken[to] === 0) to++;
            pieces.push([from, to, span[2], span[3]]);
            for (let mark = from; mark < to; mark++) taken[mark] = 1;
            from = to;
        }
    }

    // a span of more than one line is read as the spans of the lines it is of, as a token is a
    // span of one line
    const out: number[][] = [];
    for (const piece of pieces) {
        let from = piece[0];
        while (from < piece[1]) {
            const end = Math.min(piece[1], Math.max(from, offsets.lineEnd(from)));
            const span = trimmed(text, offsets, from, end);

            const length = offsets.toChar(span.end) - offsets.toChar(span.start);
            if (length > 0) out.push([offsets.line(span.start), offsets.column(span.start), length, piece[2], piece[3]]);

            from = end >= piece[1] ? piece[1] : end + 1;
        }
    }

    out.sort((one, other) => one[0] - other[0] || one[1] - other[1]);
    return out;
}

/** What a token of a document is drawn with: the color of the type of it, and the ones the
    modifiers of it declare, which are the ones of the token when both declare them. */
export function token_style_of(style: Style, type: string, modifiers: string[]): TokenStyle {
    const held: TokenStyle = { color: null, italic: null, bold: null, underline: null };

    const declare = (one: StyleType | undefined): void => {
        if (one === undefined) return;
        if (one.color != null) held.color = one.color;
        if (one.italic != null) held.italic = one.italic;
        if (one.bold != null) held.bold = one.bold;
        if (one.underline != null) held.underline = one.underline;
    };

    declare(style.types.find((one) => one.name === type));
    for (const name of modifiers) declare(style.modifiers.find((one) => one.name === name));

    return held;
}

/** The place a span of a text takes among the ones which are drawn already, or -1 when one of
    them is drawn on it. The spans are kept in the order they start at, and none of them overlaps
    another, so the first one which ends after a span starts is the only one it could overlap. */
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

/** The spans of a text which a pattern matches, up to the ones which are drawn already. */
function matches_of(text: string, pattern: string, taken: number[][]): number[][] {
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
        // a pattern which matches no text matches it everywhere, and reading it again reads the
        // text after it
        if (found[0].length === 0) {
            regex.lastIndex++;
            continue;
        }

        let start = found.index;
        let end = start + found[0].length;

        // the spaces around a match are no part of it, as no node of a tree begins or ends on one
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

/** The spans of a text which the patterns of a style sheet match, as the spans of the tree of a
    document are: a pattern which the sheet declares before another draws the text it matches, so
    that a text of a sheet is drawn once. */
export function pattern_spans(style: Style, text: string, types: string[], modifiers: string[]): number[][] {
    const taken: number[][] = [];
    const spans: number[][] = [];

    for (const assignment of style.regex) {
        const at = types.indexOf(assignment.type);
        if (at < 0) continue;

        let bits = 0;
        for (const modifier of assignment.modifiers) {
            const bit = modifiers.indexOf(modifier);
            if (bit >= 0) bits |= 1 << bit;
        }

        for (const [start, end] of matches_of(text, assignment.selector, taken)) spans.push([start, end, at, bits]);
    }

    return spans;
}

/** The tokens of a document, as the editor reads them: relative, line by line. */
export function encode_spans(spans: number[][], offsets: Offsets, text: string): Uint32Array {
    return encode_rows(tokens_in_lines(spans, offsets, text));
}

/** The tokens of a document which is laid out line by line, as the editor reads them: relative
    to the token before them, and to the line they are on. */
export function encode_rows(tokens: number[][]): Uint32Array {
    const out: number[] = [];
    let line = 0;
    let column = 0;

    // a token is read as the span between the one before it and it, and a line of the document
    // which holds no token is a line which the token after it is told from
    for (const token of tokens) {
        out.push(token[0] - line, token[0] === line ? token[1] - column : token[1], token[2], token[3], token[4]);
        line = token[0];
        column = token[1];
    }

    return new Uint32Array(out);
}

/** A language of the extension: the module which reads it, and the style of what it reads. */
export class Language {
    readonly config: LanguageConfig;
    readonly style: Style;

    private module: any = null;
    private loading: Promise<void> | null = null;
    /** What the language said of each document, and the rows of it, by the uri of it: a
        document is read once for each version of it, and what one document says is never what
        another one says, since two documents of a language hold two versions of their own. */
    private readonly states = new Map<string, State>();
    private readonly spans_held = new Map<string, Spans>();
    private readonly rows_held = new Map<string, Rows>();

    constructor(config: LanguageConfig, style: Style) {
        this.config = config;
        this.style = style;
    }

    get id(): string {
        return this.config.id;
    }

    get display(): string {
        return this.config.display;
    }

    /** Whether the language holds a parser, or is styled by the text of it alone. */
    get parsed(): boolean {
        return this.config.wasm !== undefined;
    }

    /** Whether a document of it is read as its notation, which is a language of a syntax. */
    get cst(): boolean {
        return this.parsed;
    }

    /** Whether the tree of a document of it is its ast, and not the cst of its notation. */
    get ast(): boolean {
        return this.config.ast;
    }

    /** Loads the module of the language, once. */
    load(folder: string): Promise<void> {
        // a language of a grammar alone holds no parser to load
        if (this.config.wasm === undefined) return Promise.resolve();
        if (this.module !== null) return Promise.resolve();
        if (this.loading !== null) return this.loading;

        this.loading = (async () => {
            // a module is a commonjs one, as the extension is, so it is read as a file of the
            // extension: an import of a path would be resolved against the sources instead
            const held = require(path.join(folder, this.config.wasm as string));
            const factory = typeof held === "function" ? held : held.default;
            this.module = await factory();
        })();

        return this.loading;
    }

    /** What the language said of a document, reading it when it changed. A document is read
        once for each version of it, since what a version says of a document is what every
        provider of it is told. */
    state_of(document: vscode.TextDocument): State {
        const key = document.uri.toString();
        const held = this.states.get(key);
        if (held !== undefined && held.version === document.version) return held;

        const state = this.parse(document.version, document.getText());
        this.states.set(key, state);
        // the spans and the rows of a document are the ones of a version of it, and not of another
        this.spans_held.delete(key);
        this.rows_held.delete(key);
        return state;
    }

    /** What a version of a document is drawn as: a document of a language is drawn from what
        the language says of it, which is what the version of the document says. */
    signature(document: vscode.TextDocument): string {
        return document.version.toString();
    }

    /** Forgets a document, which is one the language does not read anymore. */
    forget(document: vscode.TextDocument): void {
        const key = document.uri.toString();
        this.states.delete(key);
        this.spans_held.delete(key);
        this.rows_held.delete(key);
    }

    /** The tree a text is read as, as the module of the language reads it. */
    parse(version: number, text: string): State {
        if (this.module === null) return new State(version, text, { ok: false, errors: [] });

        const answer = this.read(text);
        this.module._langmaker_free();

        return new State(version, text, answer as Answer);
    }

    /** The cst of a document: the notation of it, which the ast of it was read out of. */
    cst_of(document: vscode.TextDocument): CstNode | null {
        if (this.module === null) return null;

        // a language of no semantics says the cst of a document as what it says of it
        const state = this.state_of(document);
        if (state.cst !== null) return state.cst;

        // a module which was built before the notation of a document was said as well holds no
        // tree of it: the inspector says no cst of the document rather than fail on it
        if (typeof this.module._langmaker_cst !== "function") return null;

        // the notation of a document and what it means are the two trees of one reading, so the
        // document is read again to say the tree the ast of it was read out of
        this.read(document.getText());
        const answer = JSON.parse(this.module.UTF8ToString(this.module._langmaker_cst()));
        this.module._langmaker_free();

        return answer.ok === true ? (answer.cst ?? null) : null;
    }

    /** What the module of the language says of a text, which holds both trees of it. */
    private read(text: string): any {
        // a host writes the text of a document into the memory of the module, and reads the
        // answer of it: the tree of the document, or what the parser made of it
        const size = this.module.lengthBytesUTF8(text) + 1;
        const pointer = this.module._langmaker_alloc(size);
        this.module.stringToUTF8(text, pointer, size);

        return JSON.parse(this.module.UTF8ToString(this.module._langmaker_parse()));
    }

    /** What the language could not read of a document, as the editor marks it. */
    diagnostics(document: vscode.TextDocument): vscode.Diagnostic[] {
        if (this.module === null) return [];
        return diagnostics_of(this.state_of(document), this.display);
    }

    /** The types of the tokens of the language, as its style sheet names them. */
    get types(): string[] {
        return this.style.types.map((one) => one.name);
    }

    /** The modifiers of the tokens of the language, as its style sheet names them. */
    get modifiers(): string[] {
        return this.style.modifiers.map((one) => one.name);
    }

    /** The types of the tokens of the language, as an editor names them: a token of a language is
        a name of that language, so no two languages name a token alike. */
    get token_types(): string[] {
        return this.types.map((one) => this.id + "." + one);
    }

    /** The modifiers of the tokens of the language, as an editor names them. */
    get token_modifiers(): string[] {
        return this.modifiers.map((one) => this.id + "." + one);
    }

    /** The rows the extension draws a document with: the tokens of the tree of it, and the text
        of it which the patterns of its sheet match, which is no token of a tree. The rows of a
        version of a document are read once, since what is drawn again is drawn of the same
        version of it. */
    rows(document: vscode.TextDocument): number[][] {
        const key = document.uri.toString();
        const held = this.rows_held.get(key);
        if (held !== undefined && held.version === document.version) return held.rows;

        const state = this.state_of(document);
        const spans = this.spans_of(document)
            .concat(pattern_spans(this.style, state.text, this.types, this.modifiers));
        const rows = tokens_in_lines(spans, state.offsets, state.text);

        this.rows_held.set(key, { version: document.version, rows });
        return rows;
    }

    /** The tokens of a document: the nodes and references the style sheet assigns a type to. */
    tokens(document: vscode.TextDocument): vscode.SemanticTokens {
        // the tokens of a document are the spans of the tree of it, which are read once for the
        // version of the document, and the text of it a pattern of the sheet matches is drawn
        // by the extension, and is no token of a tree
        const state = this.state_of(document);
        return new vscode.SemanticTokens(encode_spans(this.spans_of(document), state.offsets, state.text), this.types.length.toString());
    }

    /** The spans of the tree of a document, which its rows and its tokens are read of: the
        nodes and the references its style sheet assigns a type to, which a version of it says. */
    private spans_of(document: vscode.TextDocument): number[][] {
        const key = document.uri.toString();
        const held = this.spans_held.get(key);
        if (held !== undefined && held.version === document.version) return held.spans;

        const state = this.state_of(document);
        const spans = tokens_of(state, this.style, this.types, this.modifiers);

        this.spans_held.set(key, { version: document.version, spans });
        return spans;
    }

    /** Where in a document the declaration is written which the text under a position names. */
    definition(document: vscode.TextDocument, position: vscode.Position): vscode.Location | null {
        return definition_in(document, this.state_of(document), position);
    }

    dispose(): void {
        this.module = null;
        this.loading = null;
        this.states.clear();
        this.spans_held.clear();
        this.rows_held.clear();
    }
}

/** A style sheet which styles nothing, which is what a language of no sheet holds. */
export const NO_STYLE: Style = { types: [], modifiers: [], semantics: [], regex: [] };

/** A style sheet, as the json of one reads it: what it does not say styles nothing. */
export function style_of(held: any): Style {
    return {
        types: held?.types ?? [],
        modifiers: held?.modifiers ?? [],
        semantics: held?.semantics ?? [],
        regex: held?.regex ?? []
    };
}

/** The style sheet of a language, as the cli wrote it, or an empty one. */
export function read_style(file: string): Style {
    try {
        return style_of(JSON.parse(fs.readFileSync(file, "utf8")));
    } catch {
        return NO_STYLE;
    }
}
)TS";

}
