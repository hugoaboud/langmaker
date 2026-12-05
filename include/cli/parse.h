#pragma once

#include "cli/command.h"

namespace langmaker::cli {

    /** `langmaker parse <peg> [gsf] [--json] <input>`: a text, read with the tables of a
        language, said as the ast of it, or as the cst of it when it holds no gsf. */
    int run_parse(const Args& args);

    /** What the cli says of the command. */
    inline const Command parse_command = {
        "parse",
        "langmaker parse <lang.peg> [lang.gsf] [--json] <input>",
        "Read a text with the tables the peg of a language is compiled into.\n"
        "        The ast of the text is said as a string, or as json when it is asked, and\n"
        "        the cst of it is said when the language holds no gsf. A text which is not\n"
        "        one of the language answers with -1.\n"
        "        --json   say the tree as json",
        2,
        run_parse
    };
}
