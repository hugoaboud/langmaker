#pragma once

#include "cli/command.h"

namespace langmaker::cli {

    /** `langmaker header <peg> [gsf] [-o <path>] [-e]`: the parser of a language, written
        out as one header, which its tables and the core it reads are held in. */
    int run_header(const Args& args);

    /** What the cli says of the command. */
    inline const Command header_command = {
        "header",
        "langmaker header <lang.peg> [lang.gsf] [-o <path>] [-e]",
        "Write the parser of a language out of its peg, and out of its gsf.\n"
        "        A language with no gsf is written as the parser of its syntax only.\n"
        "        -o, --output <path>   where it is written, beside the peg by default\n"
        "        -e, --embed           write the core the header reads inside of it",
        1,
        run_header
    };
}
