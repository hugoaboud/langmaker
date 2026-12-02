#pragma once

#include "errors.h"

#include "syntax/parser.h"
#include "semantics/parser.h"

namespace semantics {

    namespace writer {

        struct res_t {
            typedef err::Code Code;
            const Code code;
            const err::Code semantics_error_code = err::Code::OK;
            
            const semantics::Schema* schema;
            const std::string header;
            const std::string cpp;
            const diag::Errors errors;
        };
    
        struct Config {
            const enum OnError {
                FAIL = 0x00,
                STOP,
                CONTINUE
            } on_error = OnError::STOP;
            const std::string header_path = "";
            // Generated languages get a `build(std::string)` entry point; the
            // LSS AST is built from a CST node owned by its caller instead.
            const bool build_function = true;
        };
    
    }

    writer::res_t write_parser(const std::string& langname, const syntax::Schema& syntax, std::string def, const writer::Config& config = {});

    /**
        The widest cst selector a language writes: how many terms a generated path
        holds. Nothing is allocated for a deeper selector than the language has.
    */
    const uint16_t max_selector_terms(const Schema& schema);

    /**
        The longest ast selector a language writes: how many names a reference node
        holds, since a reference keeps the path it names in the tree itself.
    */
    const uint16_t max_ast_path_terms(const Schema& schema);

    /**
        The rules a ruleset builds. A case that names another ruleset stands for the
        rules of that one, so a ruleset is a union of rules and no union of unions:
        a rule that more than one case reaches is listed once, where it is first met.
    */
    const std::vector<std::string> ruleset_rules(const Schema& schema, const Ruleset& ruleset);

}