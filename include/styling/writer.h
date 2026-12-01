#pragma once

#include <string>
#include <vector>
#include "syntax/parser.h"
#include "styling/parser.h"

namespace lss {

    namespace writer {

        struct res_t {
            const enum Code {
                OK = 0x00,
                UNSUPPORTED_SYNTAX_TERM,
                NO_REGEX_PATTERN
            } code;
            const std::string grammar;
            const std::string json;
            const diag::Errors errors;
            /** Patterns that were skipped: the style is still written without them. */
            const diag::Errors warnings;
        };

    }

    struct ColorRule {
        const std::string selector;
        const std::string value;
    };

    /** Colors of the types and modifiers, as semantic token selectors. */
    const std::vector<ColorRule> semantic_colors(const Schema& style);

    /**
        Style files of a language with a syntax: a `regex` assignment holding a
        syntax node becomes a pattern, derived from the EBNF the way the styles of
        a language without a parser used to be.
    */
    writer::res_t write_style(const std::string& langname, const Schema& style, const syntax::Schema& syntax);

    /**
        Style files of a language without a syntax, for editors that only offer
        styling: only the quoted patterns of the `regex` assignments become
        patterns of the generated TextMate grammar.
    */
    writer::res_t write_regex_style(const std::string& langname, const Schema& style);

}
