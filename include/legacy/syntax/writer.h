#pragma once

#include "errors.h"

#include "syntax/parser.h"

namespace syntax {

    namespace writer {

        struct res_t {
            typedef err::Code Code;
            const Code code;
            const err::Code syntax_error_code = err::Code::OK;
            
            const syntax::Schema* schema = nullptr;
            const std::string header = {};
            const std::string cpp = {};
            const diag::Errors errors = {};
        };
    
        struct Config {
            const enum OnError {
                FAIL = 0x00,
                STOP,
                CONTINUE
            } on_error = OnError::CONTINUE;
            const std::string header_path;
        };
    
    }

    writer::res_t write_parser(std::string langname, std::string def, const writer::Config& config = {});

}