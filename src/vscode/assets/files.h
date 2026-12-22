#pragma once

/*
    The files of the extension which are not its sources

    Every file the cli writes out of a template is one of these: the manifest of the extension,
    the configuration of the languages it holds, the description of it, the project which
    builds the modules, and the text of a language configuration. A template says where a
    value of the manifest goes with `{{NAME}}`, so a file is changed here and not in the cli.
*/

namespace langmaker::vscode::assets {

    /** `package.json`: what the editor reads of the extension, and what it contributes. */
    inline const char* const PACKAGE_JSON = R"JSON({
  "name": "{{ID}}",
  "icon": "./docs/logo.png",
  "displayName": "{{DISPLAY}}",
  "description": "{{DISPLAY}} language support",
  "version": "{{VERSION}}",
  "publisher": "{{PUBLISHER}}",
  "engines": {
    "vscode": "^1.75.0"
  },
  "categories": [
    "Programming Languages"
  ],
  "main": "./out/extension.js",
  "scripts": {
    "compile": "tsc -p ./",
    "watch": "tsc -watch -p ./",
    "wasm": "node ./scripts/wasm.js"
  },
  "devDependencies": {
    "@types/node": "^20.0.0",
    "@types/vscode": "^1.75.0",
    "typescript": "^5.3.0"
  },
  "activationEvents": [
{{ACTIVATION}}
  ],
  "contributes": {
    "languages": [
{{LIVE_LANGUAGE}}
{{LANGUAGES}}
    ],
    "commands": [
      {
        "command": "{{ID}}.inspect",
        "title": "Inspect Grammar",
        "category": "{{DISPLAY}}"
      },
      {
        "command": "{{ID}}.logs",
        "title": "Show Output",
        "category": "{{DISPLAY}}"
      },
{{LIVE_COMMAND}}
      {
        "command": "{{ID}}.restart",
        "title": "Restart Language Support",
        "category": "{{DISPLAY}}"
      }
    ],
    "menus": {
      "editor/context": [
        {
          "command": "{{ID}}.inspect",
          "when": "{{WHEN}}",
          "group": "navigation@9"
        }
      ],
      "commandPalette": [
        {
          "command": "{{ID}}.inspect",
          "when": "{{WHEN}}"
        },
        {
          "command": "{{ID}}.logs"
        },
{{LIVE_PALETTE}}
        {
          "command": "{{ID}}.restart"
        }
      ]
    },
    "grammars": [
{{GRAMMARS}}
    ],
    "semanticTokenTypes": [
{{TOKEN_TYPES}}
    ],
    "semanticTokenModifiers": [
{{TOKEN_MODIFIERS}}
    ],
    "configurationDefaults": {
{{DEFAULTS}}
    }
  }
}
)JSON";

    /** `src/config.ts`: the languages of the extension, as the sources of it read them. */
    inline const char* const CONFIG_TS = R"TS(/**
 * The languages of the extension, written by langmaker: do not edit.
 *
 * A language is the module which reads it, and the style sheet which says what the nodes of
 * it are in the editor. The types and the modifiers are the ones of every style sheet of the
 * extension, so that one legend of tokens is enough for all of them.
 */

export interface LanguageConfig {
    /** The id of the language, as the editor names it. */
    id: string;
    /** The name of it, as an editor shows it. */
    display: string;
    /** The names a document of it may be called by. */
    extensions: string[];
    /** The module which reads it, from the folder of the extension: none when it holds no
        parser, and is styled by the TextMate grammar of its text alone. */
    wasm?: string;
    /** The style sheet of it, as json, from the folder of the extension. */
    style: string;
    /** Whether it holds an ast, or its syntax only. */
    ast: boolean;
}

export interface ExtensionConfig {
    id: string;
    name: string;
{{LIVE_FIELD}}
    languages: LanguageConfig[];
    /** The types of the tokens of every language of the extension. */
    types: string[];
    /** The modifiers of them. */
    modifiers: string[];
}

export const EXTENSION: ExtensionConfig = {{CONFIG}};
)TS";

    /** `src/boot.ts`: what the extension boots of the folders `-i, --impl` names. The `boot` of
        each of them is called when the extension activates, and again when the languages of it
        are loaded again, which is where a custom feature of it registers what it offers of a
        document. */
    inline const char* const BOOT_TS = R"TS(/**
 * The custom features of the extension, written by langmaker: do not edit.
 *
 * A feature is a folder of TypeScript which the `vscode` command was given with `--impl`: the
 * folder is written into `src/impl/<name>` of the extension, and the `boot` of it is called
 * when the extension activates, and again when the languages of it are loaded again. What a
 * feature offers of a document is registered there: a checker of its own, a definition of a
 * text the language of it does not resolve, or a completion of it.
 *
 * A feature is edited in the folder the command line named, and written into the extension
 * again: what the editor reads is the copy which langmaker wrote into `src/impl`.
 */

import * as vscode from "vscode";

import { Language, State } from "./language";
{{IMPORTS}}
/** What a custom feature of the extension is given when it boots: the languages of the
    extension, which read a document as the language of it says, and what they say of it. */
export interface Boot {
    /** The context of the extension, which a feature holds for as long as the editor holds
        the extension. */
    context: vscode.ExtensionContext;
    /** The languages of the extension, which are read again when it restarts. */
    readonly languages: Language[];
    /** The language a document is written in, or nothing when no language of the extension
        reads it. */
    language_of(document: vscode.TextDocument): Language | null;
    /** What the language of a document said of it: the tree of it, which is read once for
        each version of the document, and what it could not read of it. */
    state_of(document: vscode.TextDocument): State | null;
    /** Registers what a feature offers of a document, which is disposed when the languages of
        the extension are read again. */
    register(...disposables: vscode.Disposable[]): void;
    /** Says what a feature did, in the output channel of the extension. */
    log(message: string): void;
    /** Says what a feature could not do, which the editor shows as well. */
    warn(message: string): void;
}

/** Boots the custom features of the extension, which register what they offer of a document. */
export function boot(api: Boot): void {
{{BOOTS}}
}
)TS";

    /** `README.md`: what the extension is, and how it is built. */
    inline const char* const README_MD = R"MD(
### Languages

| Name | ID | File Extension | Parsers |
|------|----|----------------|---------|
{{LANGUAGES}}

### VSCode Commands

| Command | What it does |
| --- | --- |
| `{{DISPLAY}}: Inspect Grammar` | Shows the AST and CST of the file open at the active editor. |
| `{{DISPLAY}}: Show Output` | Opens the output channel of the extension. |
{{LIVE_COMMANDS}}| `{{DISPLAY}}: Restart Language Support` | Restarts the Language Server (in case something breaks). |

---

Powered by [langmaker](https://github.com/hugoaboud/langmaker).
)MD";

    /** `tsconfig.json`: how the sources of the extension are compiled. */
    inline const char* const TSCONFIG_JSON = R"JSON({
  "compilerOptions": {
    "module": "commonjs",
    "target": "ES2022",
    "lib": ["ES2022"],
    "outDir": "out",
    "rootDir": "src",
    "sourceMap": true,
    "strict": true,
    "skipLibCheck": true,
    "resolveJsonModule": true,
    "moduleResolution": "node"
  },
  "include": ["src/**/*.ts"],
  "exclude": ["node_modules", "out", "dist", "wasm"]
}
)JSON";

    /** `wasm/CMakeLists.txt`: the project which builds the modules of the languages. */
    inline const char* const WASM_CMAKE = R"CMAKE(# The modules which read the languages of the extension, built by langmaker.
#
# A module is the parser of a language, written as one C++ file which holds the tables of it,
# and built with Emscripten into the module the extension loads. The extension reads
# `dist/<name>.js`, so every module is written there after it is built:
#
#     emcmake cmake -B build -DCMAKE_BUILD_TYPE=Release
#     cmake --build build
#
# `npm run wasm` does both, for every language of the manifest and, when the extension holds
# one, for the compiler of the live server.

cmake_minimum_required(VERSION 3.20)
project(langmaker_languages CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "The modules are built with Emscripten: run `emcmake cmake -B build`")
endif()

get_filename_component(EXTENSION "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

set(LANGUAGES
{{LANGUAGES}}
)

foreach(LANGUAGE ${LANGUAGES})
    add_executable(${LANGUAGE} ${LANGUAGE}.wasm.cpp)

    # the module is a library of one language: it exports what a host calls of it, and
    # nothing of what the parser of it is made of. It is a commonjs one, as the extension
    # which reads it is, so that `require` reads it as it reads any other file of its own
    target_link_options(${LANGUAGE} PRIVATE
        "-sMODULARIZE=1"
        "-sEXPORT_NAME=create_language"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sENVIRONMENT=web,node"
        "-sEXPORTED_FUNCTIONS=['_langmaker_alloc','_langmaker_parse','_langmaker_cst','_langmaker_free','_malloc','_free']"
        "-sEXPORTED_RUNTIME_METHODS=['UTF8ToString','stringToUTF8','lengthBytesUTF8']"
    )

    set_target_properties(${LANGUAGE} PROPERTIES
        OUTPUT_NAME ${LANGUAGE}
        SUFFIX ".js"
        RUNTIME_OUTPUT_DIRECTORY "${EXTENSION}/dist"
    )
endforeach()

{{COMPILER}}
)CMAKE";

    /** `.vscodeignore`: what is not bundled, which is everything the build reads. */
    inline const char* const VSCODE_IGNORE = R"IGNORE(# The sources of the extension are not bundled: what the editor reads is what they build,
# which is `out/` for the extension itself and `dist/` for the modules of its languages.
src/**
wasm/**
scripts/**
tsconfig.json
**/*.ts
**/*.map
)IGNORE";

    /** `scripts/wasm.js`: builds the modules of every language, with Emscripten and CMake. */
    inline const char* const WASM_SCRIPT_JS = R"JS(// Builds the modules which read the languages of the extension.
//
// The project is a CMake one, and it is built with Emscripten: the modules are written into
// `dist/`, where the extension reads them.

const { execSync } = require("child_process");
const path = require("path");

const wasm = path.join(__dirname, "..", "wasm");

function run(command) {
    console.log("$ " + command);
    execSync(command, { cwd: wasm, stdio: "inherit" });
}

try {
    run("emcmake cmake -B build -DCMAKE_BUILD_TYPE=Release");
    run("cmake --build build");
    console.log("The modules of the languages are in ./dist");
} catch (error) {
    console.error("The modules were not built: is Emscripten in the PATH?");
    process.exit(1);
}
)JS";

    /** `syntaxes/<lang>.language-configuration.json`: how an editor edits a document of it. */
    inline const char* const LANGUAGE_CONFIGURATION = R"JSON({
    "comments": {
        "lineComment": "//"
    },
    "brackets": [
        ["{", "}"],
        ["[", "]"],
        ["(", ")"]
    ],
    "autoClosingPairs": [
        { "open": "{", "close": "}" },
        { "open": "[", "close": "]" },
        { "open": "(", "close": ")" },
        { "open": "'", "close": "'", "notIn": ["string", "comment"] },
        { "open": "\"", "close": "\"", "notIn": ["string", "comment"] }
    ],
    "surroundingPairs": [
        ["{", "}"],
        ["[", "]"],
        ["(", ")"],
        ["'", "'"],
        ["\"", "\""]
    ],
    "wordPattern": "(-?\\d*\\.\\d\\w*)|([^\\`\\~\\!\\@\\#\\%\\^\\&\\*\\(\\)\\-\\=\\+\\[\\{\\]\\}\\\\\\|\\;\\:\\'\\\"\\,\\.\\<\\>\\/\\?\\s]+)"
}
)JSON";

    /** `syntaxes/<lang>.tmLanguage.json`: the patterns of a language, and no patterns at all. */
    inline const char* const GRAMMAR_JSON = R"JSON({
    "$schema": "https://raw.githubusercontent.com/martinring/tmlanguage/master/tmlanguage.json",
    "name": "{{DISPLAY}}",
    "scopeName": "source.{{ID}}",
    "patterns": [
{{PATTERNS}}
    ]
}
)JSON";
}
