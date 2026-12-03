#ifndef LANGMAKER_DIAG_H
#define LANGMAKER_DIAG_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "errors.h"

/*
    Errors reported while parsing a notation (EBNF, GSF, LSS, manifest).

    An error is a code and the refs its message interpolates: the message itself
    is written from the template declared in `errors.h` when it is reported, so
    no parser builds error text of its own.
*/

namespace diag {

    constexpr uint32_t NO_POSITION = 0xFFFFFFFF;

    struct Error {
        enum Kind {
            CST = 0x00,
            AST
        } kind = Kind::AST;
        err::Code code = err::Code::OK;
        /** Where the error is in the text, when it was found while parsing it. */
        uint32_t pos = NO_POSITION;
        /** Where the error is, when it was found in a tree: the text is not kept. */
        uint32_t line = 0;
        uint32_t column = 0;
        std::vector<std::string> refs = {};

        const char* kind_str() const {
            switch (this->kind) {
                case Kind::CST: return "CST";
                case Kind::AST: return "AST";
            }
            return "";
        }

        const char* code_str() const {
            return err::name(this->code);
        }

        const std::string message() const {
            return err::format(this->code, this->refs);
        }

        bool located() const {
            return this->pos != NO_POSITION || this->line > 0;
        }
    };

    typedef std::vector<Error> Errors;

    /** An error found in the text of a notation. */
    inline Error cst_error(const err::Code code, const uint32_t pos, std::vector<std::string> refs = {}) {
        return {
            .kind = Error::Kind::CST,
            .code = code,
            .pos = pos,
            .refs = std::move(refs)
        };
    }

    /** An error found in the tree a notation became. */
    inline Error ast_error(const err::Code code, std::vector<std::string> refs = {}) {
        return {
            .kind = Error::Kind::AST,
            .code = code,
            .pos = NO_POSITION,
            .refs = std::move(refs)
        };
    }

    /**
        Every error the text of a notation holds, and the position the parser
        stopped at: an incomplete notation is reported once, at its end.
    */
    template <typename Cst>
    inline void collect_cst_errors(const Cst& node, Errors& errors) {
        for (const auto& it : node.errors) {
            errors.push_back(cst_error(it.code, it.pos, { it.ref == nullptr ? "" : it.ref }));
        }
        for (const auto& it : node.children) collect_cst_errors(it, errors);
    }

    template <typename Cst>
    inline Errors from_cst(const Cst& cst, const uint32_t size, const char* notation) {
        Errors errors;
        collect_cst_errors(cst, errors);
        // a parser that continues reaches the end whatever it finds; one that
        // stops says where it gave up
        if (cst.failed) {
            errors.push_back(cst_error(err::Code::CST_PARSING_STOPPED, cst.end > 0 ? cst.end : size, { notation }));
        }
        return errors;
    }

    struct Location {
        const uint32_t line;
        const uint32_t column;
    };

    /**
        The line and the column of a byte, both counted from 1. A column counts the
        code units an editor counts: a character outside the basic plane is written
        as a surrogate pair there, so it is two of them, and the position an editor
        is handed is the one it shows.
    */
    inline Location locate(const std::string& input, const uint32_t pos) {
        uint32_t line = 1;
        uint32_t column = 1;
        for (uint32_t i = 0; i < pos && i < input.size(); i++) {
            const uint8_t byte = (uint8_t) input[i];
            if (byte == '\n') {
                line++;
                column = 1;
                continue;
            }
            // a continuation byte is part of the character its lead byte counted
            if ((byte & 0xc0) == 0x80) continue;
            column += byte >= 0xf0 ? 2 : 1;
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

#endif
