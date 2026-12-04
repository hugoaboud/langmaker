#pragma once

#include <sstream>
#include <string>
#include <vector>

#include "errors.h"

/*
    Bundle

    Writes the parsers of a language as one header: the syntax of it, and the semantics of
    it when it has one. The includes of what is written are moved to the top, once each, so
    a generated parser depends on `langmaker.h` and on the standard library, nothing else.
*/

namespace bundler {

    /** The headers a generated parser is written against, as one text: langmaker.h. */
    extern const char* const LANGMAKER_HEADER;

    /** The parsers of a language, as the text of a header: what it is written against, and it. */
    struct Parser {
        const std::string header;
        const std::string body;
    };

    struct res_t {
        const bool ok;
        const Parser* parser = nullptr;
        const std::vector<err::Bundle::Error> errors;
    };

    /** Whether a header includes the core it reads, or holds the text of it. */
    enum class Core : uint8_t {
        INCLUDE = 0x00,
        EMBED
    };
}

// A parser is written of a schema, which is what a program in runtime mode compiles: the
// text of a bundle is what a parser is written against, and is held without a mode.

#ifdef RUNTIME_MODE

#include "core/semantics/schema.h"
#include "core/syntax/schema.h"

namespace syntax {
    inline const bundler::res_t write_syntax_parser(std::string name, const syntax::Grammar& grammar);
}

namespace semantics {
    inline const bundler::res_t write_semantics_parser(const char* name, const semantics::Grammar& grammar);
}

#include "core/semantics/bundler.h"
#include "core/syntax/bundler.h"

namespace bundler {

    namespace {

        /** Whether a line includes a header, and the header it includes. */
        bool included(const std::string& line, std::string& name) {
            const size_t at = line.find("#include");
            if (at == std::string::npos) return false;

            const size_t from = line.find_first_of("<\"", at);
            const size_t to = line.find_first_of(">\"", from + 1);
            if (from == std::string::npos || to == std::string::npos) return false;

            name = line.substr(from + 1, to - from - 1);
            return true;
        }

        /**
            The parsers of a language as one header: the includes of them at the top, once
            each, `langmaker.h` first, and what they say below.
        */
        std::string merge(const std::vector<std::string>& bodies, const bool langmaker) {
            std::vector<std::string> includes = { "langmaker.h" };
            std::vector<std::string> lines = {};
            bool using_langmaker = false;

            for (const auto& body : bodies) {
                std::istringstream stream(body);
                std::string line = {};
                while (std::getline(stream, line)) {
                    std::string name = {};
                    if (included(line, name)) {
                        bool held = false;
                        for (const auto& one : includes) held = held || one == name;
                        if (!held) includes.push_back(name);
                        continue;
                    }
                    // the text of the core is read as a namespace when it is embedded, and
                    // as the headers of the project when it is included
                    if (line == "using namespace langmaker;") {
                        if (!langmaker || using_langmaker) continue;
                        using_langmaker = true;
                    }
                    lines.push_back(line);
                }
            }

            std::ostringstream out;

            // the headers of the standard library first, then the one a parser needs
            for (const auto& include : includes) {
                if (include == "langmaker.h") continue;
                if (include.find_first_of("</") == std::string::npos) continue;
                out << "#include <" << include << ">\n";
            }
            out << "\n#include \"langmaker.h\"\n";
            for (const auto& include : includes) {
                if (include == "langmaker.h") continue;
                if (include.find_first_of("</") != std::string::npos) continue;
                out << "#include \"" << include << "\"\n";
            }
            out << '\n';

            for (const auto& line : lines) out << line << '\n';
            return out.str();
        }
    }

    namespace {

        /** The header of a language, as the code of it, read the way the caller asks. */
        const res_t written(const std::string& name, const std::vector<std::string>& bodies, const Core core) {
            const std::string body = merge(bodies, core == Core::EMBED);

            // a parser which lives beside the core includes it, and one which is shipped
            // alone holds the text of it instead
            if (core == Core::EMBED) {
                Parser* parser = new Parser({ "", LANGMAKER_HEADER + body });
                return { .ok = true, .parser = parser, .errors = {} };
            }

            Parser* parser = new Parser({ LANGMAKER_HEADER, body });
            return { .ok = true, .parser = parser, .errors = {} };
        }
    }

    /** One header of a language, whose syntax is all it has. */
    inline const res_t bundle(const std::string& name, const syntax::Grammar& syntax, const Core core = Core::INCLUDE) {
        const res_t syntax_parser = syntax::write_syntax_parser(name, syntax);
        if (!syntax_parser.ok || syntax_parser.parser == nullptr) return syntax_parser;

        const res_t parser = written(name, { syntax_parser.parser->body }, core);
        delete syntax_parser.parser;
        return parser;
    }

    /** One header of a language: the parser of its syntax, and the ast of its semantics. */
    inline const res_t bundle(const std::string& name, const syntax::Grammar& syntax, const semantics::Grammar& grammar, const Core core = Core::INCLUDE) {
        const res_t syntax_parser = syntax::write_syntax_parser(name, syntax);
        if (!syntax_parser.ok || syntax_parser.parser == nullptr) return syntax_parser;

        const res_t ast = semantics::write_semantics_parser(name.c_str(), grammar);
        if (!ast.ok || ast.parser == nullptr) {
            delete syntax_parser.parser;
            return ast;
        }

        const res_t parser = written(name, { syntax_parser.parser->body, ast.parser->body }, core);
        delete syntax_parser.parser;
        delete ast.parser;
        return parser;
    }
}

#endif

