#pragma once

/*
    The hover of a token

    A token of a language is a node of the ast of a document, and the hover of one says what the
    node is called, what rule of the ast it is of, and what it holds: the props of the node are
    said one level deep, which is the tree of the token as far as a hover reads it. A token which
    is a reference says what it names, and whether the ast names it at all.
*/

namespace langmaker::vscode::assets {

    /** `src/hover.ts`: what a token of a language says of the node of the ast it is of. */
    inline const char* const HOVER_TS = R"TS(import * as vscode from "vscode";

import { TreeSource } from "./inspector";
import { Node, Ref, State, Value, is_data, is_node } from "./language";

/**
 * The hover of a token of a language: the node of the ast it is of, and the tree of that node.
 *
 * A token is the innermost node of the tree which holds it, and the hover of one says what the
 * node is called and what rule of the ast it is of, and what that node holds: the props of it
 * are said one level deep, which is the tree of the token as far as a hover reads it.
 *
 * A token which is a reference says what it names, and whether a node of the ast is named that:
 * a name which is written and never declared is a reference the semantics of a language cannot
 * read, which the checks of the ast say of it as well.
 */

/** A reference of the tree, and the node whose prop holds it. */
interface Found {
    value: Ref;
    node: Node;
}

/** The name a node is known by: the prop a rule of the ast names it with, or its own text. */
function name_of(state: State, node: Node): string {
    for (const key of ["name", "key", "id"]) {
        const value = state.prop(node, key);
        if (value !== null && is_data(value) && value.text.trim() !== "") return value.text.trim();
    }
    return node.text.trim();
}

/** The innermost node of a tree which holds a position of the document. */
function node_at(state: State, at: number): Node | null {
    let found: Node | null = null;

    for (const node of state.nodes) {
        if (node.start > at || at > node.end) continue;
        // a node of no text holds no position of the document, and none is innermost
        if (node.end <= node.start) continue;
        if (found === null || node.end - node.start < found.end - found.start) found = node;
    }

    return found;
}

/** The reference a position of the document is on, when it is on one. */
function reference_at(state: State, at: number): Found | null {
    for (const node of state.nodes) {
        for (const value of Object.values(node.props ?? {})) {
            const found = reference_of(value, at);
            if (found !== null) return { value: found, node };
        }
    }
    return null;
}

/** The reference a value of a prop holds, however deep it is held, and when it holds one. */
function reference_of(value: Value, at: number): Ref | null {
    if (Array.isArray(value)) {
        for (const one of value) {
            const found = reference_of(one, at);
            if (found !== null) return found;
        }
        return null;
    }
    if (value === null || typeof value !== "object") return null;
    if (is_data(value)) return value.kind === "ref" && value.start <= at && at <= value.end ? value : null;
    if (is_node(value)) return null;

    for (const one of Object.values(value)) {
        const found = reference_of(one as Value, at);
        if (found !== null) return found;
    }
    return null;
}

/**
 * Whether a reference names a node of the tree: a node of the rule it names which holds the
 * text of it in the prop of its path, or, when the path names no prop, in a prop a node is
 * named by. It is what the checks of the ast of a language read of a document.
 */
function resolved_of(state: State, reference: Ref): boolean {
    const path = reference.target ?? "";
    const dot = path.indexOf(".");
    const kind = dot < 0 ? path : path.substring(0, dot);
    const key = dot < 0 ? "" : path.substring(dot + 1);
    const text = reference.text.trim();
    if (kind === "" || text === "") return false;

    for (const node of state.nodes) {
        if (node.kind !== kind) continue;

        if (key !== "") {
            const value = state.prop(node, key);
            if (value !== null && is_data(value) && value.text.trim() === text) return true;
            continue;
        }

        for (const name of ["name", "key", "id"]) {
            const value = state.prop(node, name);
            if (value !== null && is_data(value) && value.text.trim() === text) return true;
        }
        if (node.text.trim() === text) return true;
    }

    return false;
}

/** A text of a tree, as a hover says it: no longer than a hover reads, and no markdown. */
function said(text: string): string {
    const held = text.replace(/\s+/g, " ").replace(/`/g, "'").trim();
    return held.length > 60 ? held.substring(0, 57) + "…" : held;
}

/** The value of a prop, as a hover says it one level deep. */
function value_of(state: State, key: string, value: Value): string {
    const name = "`" + key + "`: ";

    if (Array.isArray(value)) {
        const held = value.map((one) => value_of(state, key, one).substring(name.length));
        return name + "[" + held.join(", ") + "]";
    }

    if (value === null) return name + "null";
    if (typeof value !== "object") return name + "`" + said(String(value)) + "`";

    if (is_node(value)) return name + "`" + value.kind + "` `" + said(value.text) + "`";
    if (is_data(value)) return name + "`" + said(value.text) + "`";

    return name + "`" + said(JSON.stringify(value)) + "`";
}

/** The tree of a node of the ast, as a hover reads it: the node, and the props it holds. */
function tree_of(state: State, node: Node): string {
    const name = said(name_of(state, node));
    let out = "**" + name + "** `" + node.kind + "`";

    const props = Object.entries(node.props ?? {});
    if (props.length === 0) return out;

    for (const [key, value] of props) out += "\n\n- " + value_of(state, key, value);
    return out;
}

/** What a reference says of itself: what it names, and whether that is named in the ast. */
function reference_of_hover(state: State, reference: Ref): string {
    // a reference of a tree says the path of the rule it names, which a module of a language
    // which was built before says not at all: what it names is not said of it then
    const target = reference.target ?? "";
    if (target === "") return "`reference`";

    const kind = target.indexOf(".") < 0 ? target : target.substring(0, target.indexOf("."));
    const state_of = resolved_of(state, reference) ? "resolved" : "**unresolved**";
    return "`reference` → `" + kind + "` · " + state_of;
}

/** The hover of the tokens of a language: the node of the ast a token is of, and its tree. */
export class Hover implements vscode.HoverProvider {
    private readonly source: TreeSource;

    constructor(source: TreeSource) {
        this.source = source;
    }

    provideHover(document: vscode.TextDocument, position: vscode.Position): vscode.Hover | null {
        const state = this.source.state_of(document);
        const at = state.offsets.byteOf(position);

        // a reference says what it names, and the token of it is the innermost node it is in
        const found = reference_at(state, at);
        const node = found === null ? node_at(state, at) : found.node;
        if (node === null) return null;

        const body = new vscode.MarkdownString();
        if (found !== null) body.appendMarkdown(reference_of_hover(state, found.value) + "\n\n");
        body.appendMarkdown(tree_of(state, node));

        return new vscode.Hover(body, state.range(node.start, node.end));
    }
}
)TS";

}
