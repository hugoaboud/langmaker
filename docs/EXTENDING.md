# Custom Features of an Extension

`langmaker vscode` writes an extension which reads each language of a manifest with the wasm
module of it, styles it with its `.lss` sheet, marks what a parser could not read, and goes to
the declarations the semantics of the language resolved.

What the language itself does not say — a check of its own, a definition of a text its
semantics does not resolve, a completion of it — is written in TypeScript, in a folder beside
the project, and the extension boots it:

```sh
langmaker vscode mylang/.langmaker -o mylang/vscode \
    -i ../features/go-to-definition ../features/checker
```

Each folder is copied into `src/impl/<folder name>` of the extension, and the `boot` of the
`index.ts` of each is called when the extension activates, and again when it restarts.

```
features/
    go-to-definition/
        index.ts        imports the extension, exports `boot`
        resolve.ts      the rest of the feature, which `index.ts` imports
```

## Boot

A feature is a folder which holds an `index.ts` which exports a `boot`: it is given what the
extension knows of a document, and it registers what it offers of the editor, which is what the
`vscode` API does.

```ts
import * as vscode from "vscode";

import { Boot } from "../../boot";

export function boot(api: Boot): void {
    for (const language of api.languages) {
        api.register(vscode.languages.registerDefinitionProvider([{ language: language.id }], {
            provideDefinition: (document, position) => { /* ... */ }
        }));
    }
}
```

What `boot` is given is the `Boot` of `src/boot.ts` of the generated extension:

| Member | What it is |
| --- | --- |
| `context` | The `vscode.ExtensionContext` of the extension. |
| `languages` | The `Language` of each language of the extension, which reads a document as the language of it says. |
| `language_of(document)` | The `Language` of a document, or `null` when no language of the extension reads it. |
| `state_of(document)` | What the language of a document said of it: its tree, read once for each version of it, and what it could not read. |
| `register(...disposables)` | Registers what the feature offers: it is disposed when the languages are loaded again. |
| `log(message)` | Says what the feature did, in the output channel of the extension. |
| `warn(message)` | Says what the feature could not do, which the editor shows as a warning. |

A feature is edited in the folder the command line named, and the extension is written again
with `langmaker vscode`: what the editor reads is the copy langmaker wrote into `src/impl`.
A folder no command line names anymore is dropped when the extension is written again.

> What a feature registers is disposed when the extension restarts, and `boot` is called
> again by the restarted one: a feature holds nothing across a restart, and it registers what
> it offers every time it boots.

## Reading a document

A feature reads the tree of a document, which is what the language of it said of it. A tree is
read once for each version of the document, so a checker, a definition and a completion of one
document walk one tree of it.

```ts
provideDefinition: (document, position) => {
    const state = api.state_of(document);
    if (state === null) return null;                                // no language reads it

    const at = state.offsets.byteOf(position);                      // the byte under the cursor
    const animal = state.nodes_of("Animal")                         // the nodes of a rule
        .find((one) => one.start <= at && at <= one.end);
    if (animal === undefined) return null;

    const type = state.prop(animal, "type");                        // the prop of a node
    if (type === null || type.kind !== "text") return null;

    // what the feature makes of the type of an animal, which is the declaration of it
    const declaration = declaration_of(state, type.text, animal);
    if (declaration === null) return null;

    return new vscode.Location(document.uri, state.range(declaration.start, declaration.end));
}
```

What a tree is made of, as `State` in `src/language.ts` says it:

| Member | What it is |
| --- | --- |
| `nodes` | Every node of the tree, a node before the nodes it holds. |
| `nodes_of(kind)` | The nodes of one rule of the language, which is the kind of a node. |
| `prop(node, key)` | The value of a prop of a node, or `null` when it holds none. |
| `range(start, end)` | The range of the editor a span of bytes is. |
| `offsets.byteOf(position)` | The byte a position of the editor is at. |
| `text`, `root`, `errors` | The text of the document, the root of the tree, and what it could not read. |

A node is `{ kind, start, end, text, props }`: a span of bytes in the text of the document, and
the props the semantics of the language gave it. The typings of a language are written beside
the sources of the extension, in `src/<language>.ts`, and say what props each of its rules
holds: `import { Animal } from "./zoo"` — which a feature of `zoo` writes as
`import { Animal } from "../../zoo"`.

## An example

`examples/impl/go-to-definition/` is a go-to-definition engine for the Zoo example: the
semantics of the grammar says what an animal is, and no prop of it is a reference, so nothing
of the language says where the type of an animal is declared. The engine says it of the tree of
a document — the type of an animal names the first animal of the document which is of that type.

```ts
/** The type an animal is of, as the language of the document read it. */
function type_of(state: State, animal: Node): string {
    const value = state.prop(animal, "type");
    return value !== null && is_data(value) ? value.text.trim() : "";
}

export function boot(api: Boot): void {
    for (const language of api.languages) {
        // a language of a syntax alone holds no ast to walk
        if (!language.ast) continue;

        api.register(vscode.languages.registerDefinitionProvider([{ language: language.id }], {
            provideDefinition: (document, position) => {
                const state = api.state_of(document);
                if (state === null) return null;

                const at = state.offsets.byteOf(position);
                const animal = state.nodes_of("Animal").find((one) => one.start <= at && at <= one.end);
                if (animal === undefined) return null;

                const type = type_of(state, animal);
                if (type === "") return null;

                const declaration = state.nodes_of("Animal").find((one) => type_of(state, one) === type) ?? null;
                if (declaration === null || declaration === animal) return null;

                return new vscode.Location(document.uri, state.range(declaration.start, declaration.end));
            }
        }));
    }
}
```

## Other features

A checker of its own marks what a feature says of a document in the editor, and says what it
found in the output channel:

```ts
import * as path from "path";
import * as vscode from "vscode";

import { Boot } from "../../boot";
import { EXTENSION } from "../../config";
import { State } from "../../language";

/** What the check of the feature says of a document, node by node: `type_of` is the one of the
    example above. */
function findings_of(state: State): vscode.Diagnostic[] {
    const found: vscode.Diagnostic[] = [];

    for (const node of state.nodes_of("Animal")) {
        // a check of the feature, which marks the range of the node it says is not one
        if (type_of(state, node) === "dragon") {
            const one = new vscode.Diagnostic(state.range(node.start, node.end), "a zoo holds no dragon");
            one.source = EXTENSION.name;
            found.push(one);
        }
    }

    return found;
}

export function boot(api: Boot): void {
    const marks = vscode.languages.createDiagnosticCollection(EXTENSION.id + "-checks");
    api.register(marks, vscode.workspace.onDidChangeTextDocument((event) => {
        const state = api.state_of(event.document);
        if (state === null) return;

        const found = findings_of(state);
        api.log("checked " + path.basename(event.document.fileName) + ": " + found.length + " finding(s)");
        marks.set(event.document.uri, found);
    }));
}
```

The `EXTENSION` of the extension — its id, the name of it, and the languages it holds — is
read of `src/config.ts`, which a feature of `src/impl/<name>` imports as `../../config`.

A completion engine offers what the language of a document holds where the cursor is:

```ts
export function boot(api: Boot): void {
    for (const language of api.languages) {
        api.register(vscode.languages.registerCompletionItemProvider([{ language: language.id }], {
            provideCompletionItems: (document, position) => {
                const state = api.state_of(document);
                if (state === null) return [];

                return state.nodes_of("Animal")
                    .map((node) => new vscode.CompletionItem(type_of(state, node), vscode.CompletionItemKind.Value));
            }
        }));
    }
}
```

The providers a feature registers add to the ones the extension registers: a document of a
language of the extension is served by the semantic tokens, the definitions and the hover of
the language, and by what the features of the extension offer of it.

## Building

What a feature needs is what the extension needs:

```sh
langmaker vscode mylang/.langmaker -o mylang/vscode -i ../features/checker
cd mylang/vscode
npm i
npm run wasm        # builds the modules of the languages
npm run compile     # compiles src/, the features with it, into out/
```

The sources of a feature are compiled with the ones of the extension, and what the editor
reads is `out/`. What the extension says of what it loaded is in its output channel, which the
`Show Output` command opens, and `api.log` writes there: a feature which says what it did says
it in the same channel.
