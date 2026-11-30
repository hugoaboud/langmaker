#pragma once

#include "syntax/parser.h"
#include "semantics/parser.h"

namespace semantics {

    namespace writer {

        struct res_t {
            const enum Code {
                OK = 0x00,
                SEMANTICS_ERROR,
                NO_GRAMMAR_RULE
            } code;
            const uint8_t semantics_error_code;
            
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

}