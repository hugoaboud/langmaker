#pragma once

#include <string>
#include "semantics/parser.h"

namespace wasm {

    struct res_t {
        const enum Code {
            OK = 0x00,
            NO_ROOT_RULE
        } code;

        const std::string cpp;
        const std::string ts;
    };

    const res_t write_module(const std::string& langname, const semantics::Schema& schema);

}
