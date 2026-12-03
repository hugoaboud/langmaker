#include "lang/peg.h"

namespace PEG {

    namespace parser {

        enum State {
            VOID = 0x00,
            COMMENT,
            RULE_NAME,
            RULE,
            LITERAL,
            CHARMAP,
            IDENTIFIER,
            MACRO_NAME,
        };

    }

    const res_t parse(std::string def) {
        auto grammar = new PEG::Grammar();

        return {
            .ok = true,
            .grammar = grammar,
            .errors = {}
        };
    }

}