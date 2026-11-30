#pragma once

#include <cstdint>
#include <string>
#include <vector>

/*
    Errors reported while parsing a notation (EBNF, GSF, LSS).
*/

namespace diag {

    constexpr uint32_t NO_POSITION = 0xFFFFFFFF;

    struct Error {
        enum Kind {
            CST = 0x00,
            AST
        } kind;
        uint32_t pos = NO_POSITION;
        std::string message;

        const char* kind_str() const {
            switch (this->kind) {
                case Kind::CST: return "CST";
                case Kind::AST: return "AST";
            }
            return "";
        }
    };

    typedef std::vector<Error> Errors;

    struct Location {
        const uint32_t line;
        const uint32_t column;
    };

    inline Location locate(const std::string& input, const uint32_t pos) {
        uint32_t line = 1;
        uint32_t column = 1;
        for (uint32_t i = 0; i < pos && i < input.size(); i++) {
            if (input[i] == '\n') {
                line++;
                column = 1;
            }
            else {
                column++;
            }
        }
        return { .line = line, .column = column };
    }

    inline const std::string line_text(const std::string& input, const uint32_t line) {
        uint32_t current = 1;
        size_t start = 0;
        for (size_t i = 0; i < input.size(); i++) {
            if (input[i] != '\n') continue;
            if (current == line) return input.substr(start, i - start);
            current++;
            start = i + 1;
        }
        return current == line ? input.substr(start) : "";
    }

}
