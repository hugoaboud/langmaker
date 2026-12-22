/**
 * A custom go-to-definition engine for the Zoo language, written outside of the extension it
 * is included in:
 *
 *     langmaker vscode <project>/.langmaker -o vscode -i examples/impl/go-to-definition
 *
 * The folder is copied into `src/impl/go-to-definition` of the extension, and the `boot` of
 * this file is called when the extension activates: what it registers is a provider of the
 * editor, which the extension disposes when it restarts.
 *
 * The semantics of the Zoo grammar says what an animal is, and no prop of it is a reference:
 * nothing of the language says where the type of an animal is declared. The engine here says
 * it of the tree of a document: the type of an animal names the first animal of the document
 * which is of that type.
 */

import * as vscode from "vscode";

import { Boot } from "../../boot";
import { Node, State, is_data } from "../../language";

/** The type an animal is of, as the language of the document read it. */
function type_of(state: State, animal: Node): string {
    const value = state.prop(animal, "type");
    return value !== null && is_data(value) ? value.text.trim() : "";
}

/** The animal a type is declared by, which is the first one of the document which is of it: an
    animal which is the declaration of its own type names no other one. */
function declaration_of(state: State, type: string, at: Node): Node | null {
    for (const animal of state.nodes_of("Animal")) {
        if (type_of(state, animal) !== type) continue;
        return animal === at ? null : animal;
    }
    return null;
}

export function boot(api: Boot): void {
    for (const language of api.languages) {
        // a language of a syntax alone holds no ast to walk: the engine reads the tree of a
        // document, which the semantics of a language is what says
        if (!language.ast) continue;

        api.register(vscode.languages.registerDefinitionProvider([{ language: language.id }], {
            provideDefinition: (document, position) => {
                const state = api.state_of(document);
                if (state === null) return null;

                // the animal the text under the cursor is written in, which its type is read of
                const at = state.offsets.byteOf(position);
                const animal = state.nodes_of("Animal").find((one) => one.start <= at && at <= one.end);
                if (animal === undefined) return null;

                const type = type_of(state, animal);
                if (type === "") return null;

                const declaration = declaration_of(state, type, animal);
                if (declaration === null) return null;

                api.log("go-to-definition: " + type + " is declared at " + declaration.start);
                return new vscode.Location(document.uri, state.range(declaration.start, declaration.end));
            }
        }));
    }

    api.log("go-to-definition: booted for " + api.languages.length + " language(s)");
}
