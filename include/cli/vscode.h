#pragma once

#include "cli/command.h"

namespace langmaker::cli {

    /** `langmaker vscode <path/.langmaker>`: a VS Code extension for the languages a manifest
        lists, written beside the peg of each of them. */
    int run_vscode(const Args& args);

    /** What the cli says of the command. */
    inline const Command vscode_command = {
        "vscode",
        "langmaker vscode <path/.langmaker> [-o <path>]",
        "Write a VS Code extension for the languages of a manifest.\n"
        "        The extension reads each language with the parser langmaker compiles of it,\n"
        "        as a wasm module, and styles it with its `.lss` sheet: it holds the grammar\n"
        "        of the notation, the semantic tokens of the style, the errors of a document,\n"
        "        and an inspector of its trees.\n"
        "        -o, --output <path>   where the extension is written, in the folder of the\n"
        "                             language it is written for by default",
        1,
        run_vscode
    };
}
