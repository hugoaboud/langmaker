#pragma once

#include <string>
#include <vector>
#include "syntax/parser.h"
#include "lss/parser.h"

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

    writer::res_t write_style(const std::string& langname, const Schema& style, const syntax::Schema& syntax);

}
