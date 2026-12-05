#pragma once

#include "cli/command.h"

namespace langmaker::cli {

    /** The text of a module: the parser of a language, and what a host calls of it. */
    std::string module_of(const std::string& name, const std::string& parser, const std::string& root, const bool ast, const bool embed);

    /** The typings of what a module says of a document: the tree, and how to call it. */
    std::string typings_of(const std::string& name, const semantics::Grammar& grammar, const std::string& root, const bool ast);

    /** `langmaker wasm <peg> [gsf] [-o <path>] [-e]`: the parser of a language, written out
        as the source of a wasm module, and as the typings of the ast it says. */
    int run_wasm(const Args& args);

    /** What the cli says of the command. */
    inline const Command wasm_command = {
        "wasm",
        "langmaker wasm <lang.peg> [lang.gsf] [-o <path>] [-e]",
        "Write the parser of a language as the module a wasm host reads.\n"
        "        `<lang>.wasm.cpp` holds the module, which says the ast of a text as json,\n"
        "        and `<lang>.ts` holds the typings of that ast, a type to each rule of it.\n"
        "        -o, --output <path>   where they are written, beside the peg by default\n"
        "        -e, --embed           write the core the module reads inside of it",
        1,
        run_wasm
    };
}
