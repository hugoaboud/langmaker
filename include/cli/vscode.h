#pragma once

#include "cli/command.h"

namespace langmaker::cli {

    /** `langmaker vscode <path/.langmaker>`: a VS Code extension for the languages a manifest
        lists, written beside the peg of each of them. */
    int run_vscode(const Args& args);

    /** What the cli says of the command. */
    inline const Command vscode_command = {
        "vscode",
        "langmaker vscode <path/.langmaker> [-o <path>] [--live] [-i <folder>...]",
        "Write a VS Code extension for the languages of a manifest.\n"
        "        The extension reads each language with the parser langmaker compiles of it,\n"
        "        as a wasm module, and styles it with its `.lss` sheet: it holds the grammar\n"
        "        of the notation, the semantic tokens of the style, the errors of a document,\n"
        "        and an inspector of its trees. Its output channel says what it loaded and\n"
        "        what it could not read.\n"
        "        -o, --output <path>   where the extension is written, in the folder of the\n"
        "                             language it is written for by default\n"
        "        -l, --live            include the live language server, which reads a language\n"
        "                             of the workspace as it is written; off by default, since\n"
        "                             it is a tool for writing the language, not for using it\n"
        "        -i, --impl <folder>...  write the custom features of the folders into the\n"
        "                             extension: each holds an `index.ts`, whose `boot` is\n"
        "                             called when the extension activates, which registers\n"
        "                             what the feature offers of a document",
        1,
        run_vscode
    };
}
