#pragma once

#include <string>
#include <vector>
#include "errors.h"

namespace bundle {

    /** The headers a generated parser is written against, as one text: langmaker.h. */
    extern const char* const LANGMAKER_HEADER;

    struct Parser {
        const std::string header;
        const std::string body;
    };

    struct res_t {
        const bool ok;
        const Parser* parser = nullptr;
        const std::vector<err::Bundle::Error> errors;
    };

    const res_t write_syntax_parser(std::string name, std::string peg);
}