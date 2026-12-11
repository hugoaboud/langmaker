#pragma once

#include <sstream>
#include <string>
#include <vector>

#include "errors.h"

#include "core/semantics/bundler.h"
#include "core/syntax/bundler.h"


#ifndef BOOT_MODE
    /** The headers a generated parser is written against, as one text: what a language
        header embeds in place of `#include "langmaker.h"`. */
    extern const char* const LANGMAKER_HEADER;

    /** The same headers, as the asset a parser written at run time is bundled from. */
    extern const char* const LANGMAKER_ASSET;
#endif


/*
    Bundler

    Writes the parsers of a language as one header: the syntax of it, and the semantics of
    it when it has one. The includes of what is write are moved to the top, once each, so
    a generated parser depends on `langmaker.h` and on the standard library, nothing else.
*/

namespace langmaker::bundler {

    namespace {

        /** Whether a line includes a header, and the header it includes, and whether it is
            written between the brackets of the standard library. */
        bool included(const std::string& line, std::string& name, bool& angular) {
            const size_t at = line.find("#include");
            if (at == std::string::npos) return false;

            const size_t from = line.find_first_of("<\"", at);
            const size_t to = line.find_first_of(">\"", from + 1);
            if (from == std::string::npos || to == std::string::npos) return false;

            name = line.substr(from + 1, to - from - 1);
            angular = line[from] == '<';
            return true;
        }

        /** A header a bundled parser reads: the name of it, and whether it is one of the
            standard library. */
        struct Include {
            std::string name = {};
            bool angular = false;
        };

        /**
            The parsers of a language as one header: the includes of them at the top, once
            each, `langmaker.h` first, and what they say below.
        */
        std::string merge(const std::vector<std::string>& bodies) {
            std::vector<Include> includes = { { .name = "langmaker.h" } };
            std::vector<std::string> lines = {};

            for (const auto& body : bodies) {
                std::istringstream stream(body);
                std::string line = {};
                while (std::getline(stream, line)) {
                    std::string name = {};
                    bool angular = false;
                    if (included(line, name, angular)) {
                        bool held = false;
                        for (const auto& one : includes) held = held || one.name == name;
                        if (!held) includes.push_back({ .name = name, .angular = angular });
                        continue;
                    }
                    lines.push_back(line);
                }
            }

            std::ostringstream out;

            // a header of a language is read once, however many headers read it: the core it
            // includes is read by every one of them
            out << "#pragma once\n";

            // the headers of the standard library first, then the one a parser needs
            for (const auto& include : includes) {
                if (include.name == "langmaker.h") continue;
                if (!include.angular) continue;
                out << "#include <" << include.name << ">\n";
            }
            out << "\n#include \"langmaker.h\"\n";
            for (const auto& include : includes) {
                if (include.name == "langmaker.h") continue;
                if (include.angular) continue;
                out << "#include \"" << include.name << "\"\n";
            }
            out << '\n';

            for (const auto& line : lines) out << line << '\n';
            return out.str();
        }
    }

    struct res_t {
        const bool ok;
        const std::string parser = "";
        const std::vector<err::Bundle::Error> errors;
    };

    namespace {

        /** The header of a language, as the code of it, read the way the caller asks. */
        const res_t write(const std::string& name, const std::vector<std::string>& bodies, bool embed_langmaker = false) {
            const std::string body = merge(bodies);

#ifndef BOOT_MODE
            // a language header reads the core it was written against, unless it holds it
            if (embed_langmaker) {
                const std::string include = "#include \"langmaker.h\"\n";
                const size_t at = body.find(include);
                if (at == std::string::npos) return { .ok = true, .parser = body, .errors = {} };

                std::string held = body;
                held.replace(at, include.size(), std::string(LANGMAKER_HEADER) + '\n');
                return { .ok = true, .parser = held, .errors = {} };
            }
#endif
            return { .ok = true, .parser = body, .errors = {} };
        }
    }

    /** One header of a language, whose syntax is all it has. */
    inline const res_t bundle(const std::string& name, const syntax::Grammar& syntax, bool embed_langmaker = false) {
        const auto syntax_parser = syntax::write_syntax_parser(name, syntax);
        if (!syntax_parser.ok) return {
            .ok = false,
            .errors = syntax_parser.errors
        };

        const res_t parser = write(name, { syntax_parser.parser }, embed_langmaker);
        return parser;
    }

    /** One header of a language: the parser of its syntax, and the ast of its semantics. */
    inline const res_t bundle(const std::string& name, const syntax::Grammar& syntax, const semantics::Grammar& grammar, bool embed_langmaker = false) {
        const auto syntax_parser = syntax::write_syntax_parser(name, syntax);
        if (!syntax_parser.ok) return {
            .ok = false,
            .errors = syntax_parser.errors
        };
        
        const auto semantics_parser = semantics::write_semantics_parser(name.c_str(), grammar);
        if (!semantics_parser.ok) return {
            .ok = false,
            .errors = semantics_parser.errors
        };

        const res_t parser = write(name, { syntax_parser.parser, semantics_parser.parser }, embed_langmaker);
        return parser;
    }
}