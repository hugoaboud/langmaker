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
                UNSUPPORTED_SYNTAX_TERM
            } code;
            const std::string grammar;
            const std::string json;
            const std::string theme;
            const diag::Errors errors;
        };

    }

    struct ColorRule {
        const std::string selector;
        const std::string value;
    };

    /** Colors of the types and modifiers, as semantic token selectors. */
    const std::vector<ColorRule> semantic_colors(const Schema& style);

    /** Style files of a language with a syntax, patterns are derived from it. */
    writer::res_t write_style(const std::string& langname, const Schema& style, const syntax::Schema& syntax);

    /**
        Style files of a language without a syntax, for editors that only offer
        styling: every type that declares a `match` parameter, a regular
        expression, becomes a pattern of the generated TextMate grammar.
    */
    writer::res_t write_regex_style(const std::string& langname, const Schema& style);

}
