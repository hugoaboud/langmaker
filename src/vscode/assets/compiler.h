#pragma once

/*
    The compiler of a language, as the wasm module of it

    The live server of the extension reads a language as the workspace holds it: the module
    this asset is the text of compiles the syntax of a language, and the semantics of it, into
    the tables a document is read by, and keeps them until the language is written again. The
    parsers of the notations are the ones of this build of langmaker, so a language which the
    cli reads is a language the editor reads, without a module of it being built.

    It is a file of the extension which is not a source of it: the `vscode` command writes it
    beside the parsers of the notations, and the project which builds the modules of the
    languages builds it as one more of them.
*/

namespace langmaker::vscode::assets {

    /** `wasm/compiler.wasm.cpp`: the runtime compiler, and what a host calls of it. */
    inline const char* const COMPILER_WASM_CPP = R"CPP(// langmaker live: the compiler of a language, as the wasm module of it, written by langmaker:
// do not edit.
//
// A host writes the syntax of a language into the memory of the module with `langmaker_syntax`,
// the semantics of it with `langmaker_semantics`, and compiles them with `langmaker_compile`:
// what is compiled is the parser a document of the language is read by, and it is kept until
// the language is compiled again, so a language which was written again is a language read
// again. `langmaker_alloc` writes the text of a document, `langmaker_parse` reads it with the
// language which was compiled last, and `langmaker_free` gives the memory of an answer back. A
// text written with its terminator reads as the text before it.

#define RUNTIME_MODE

#include "langmaker.h"

#include <memory>
#include <string>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define LANGMAKER_EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define LANGMAKER_EXPORT extern "C"
#endif

namespace {

    /** The memory a host wrote a language and a document into, and the answer it reads back. */
    std::string syntax_input = {};
    std::string semantics_input = {};
    std::string document_input = {};
    std::string answer = {};

    /** The language which was compiled last: the tables a document is read by. */
    std::unique_ptr<syntax::Compiled> syntax_tables = nullptr;
    std::unique_ptr<semantics::Compiled> semantics_tables = nullptr;

    /** The names of the rules of the language, which a node of a tree says it is of. */
    std::vector<const char*> rule_names = {};

    /** The text of a memory a host wrote, which holds the terminator of a C string. */
    std::string text_of(const std::string& held) {
        return (!held.empty() && held.back() == '\0') ? held.substr(0, held.size() - 1) : held;
    }

    /** Says what went wrong, as a host reads it. */
    std::string error_of(const char* code, const std::string& message) {
        return "{\"ok\":false,\"errors\":[{\"code\":\"" + std::string(code) + "\",\"message\":\""
            + json_escape(message) + "\"}]}";
    }

    /** Says the errors of a notation, as a host reads them. */
    template <typename Errors>
    std::string errors_of(const Errors& errors) {
        std::string out = "{\"ok\":false,\"errors\":[";
        size_t at = 0;
        for (const auto& one : errors) out += (at++ == 0 ? "" : ",") + one.to_json();
        return out + "]}";
    }

    /** The tables of a language, as the notations of it say them. */
    std::string compile_of() {
        // what was compiled before is the language as it was written before, and a host
        // which compiles a language is a host which says the language changed
        syntax_tables.reset();
        semantics_tables.reset();

        const std::string syntax_text = text_of(syntax_input);
        const std::string semantics_text = text_of(semantics_input);

        // the syntax of the language, as the parser of PEG reads it, and the tables of it
        const syntax::res_t read = peg::parse(syntax_text);
        if (!read.ok || read.cst == nullptr) {
            std::string out = errors_of(read.errors);
            delete read.cst;
            return out;
        }

        const peg::Grammar* grammar = peg::build(*read.cst, syntax_text);
        delete read.cst;

        syntax_tables.reset(new syntax::Compiled(syntax::compile(*grammar, syntax_text)));
        // the tree of a grammar is destroyed at its root, which owns the nodes below it
        grammar->destroy();

        // a syntax of no rule reads no document, and a host is told so before one is written
        if (!syntax_tables->ok) {
            const std::string out = error_of("SYNTAX_ERROR", "the syntax of the language names no rule a document is read by");
            syntax_tables.reset();
            return out;
        }

        if (semantics_text.empty()) return "{\"ok\":true,\"ast\":false}";

        // the semantics of it, as the parser of GSF reads it, and the tables of it
        const syntax::res_t read_gsf = gsf::parse(semantics_text);
        if (!read_gsf.ok || read_gsf.cst == nullptr) {
            std::string out = errors_of(read_gsf.errors);
            delete read_gsf.cst;
            syntax_tables.reset();
            return out;
        }

        const gsf::Grammar* semantics = gsf::build(*read_gsf.cst, semantics_text);
        delete read_gsf.cst;

        semantics_tables.reset(new semantics::Compiled(*semantics, semantics_text));
        semantics->destroy();

        // a node of a tree is named by the rule it is of, and the rules of the language are
        // the kinds of the nodes the semantics of it builds
        rule_names.clear();
        for (uint32_t at = 0; at < semantics_tables->grammar.rule_count; at++) {
            rule_names.push_back(semantics_tables->grammar.rules[at].name);
        }

        return "{\"ok\":true,\"ast\":true}";
    }

    /** The answer to the text of a document: the tree of it, or what it could not read. */
    std::string answer_of(const std::string& text) {
        if (syntax_tables == nullptr) {
            return error_of("NO_LANGUAGE", "no language is compiled to read the document with");
        }

        const syntax::res_t read = syntax::parse(*syntax_tables, text);

        // a text which is not one of the language is said as far as it was read
        if (!read.ok || read.cst == nullptr) {
            std::string out = errors_of(read.errors);
            delete read.cst;
            return out;
        }

        // a language which holds no semantics is read as the notation of it alone, and the
        // cst of a document is what it says of it
        if (semantics_tables == nullptr) {
            const std::string out = "{\"ok\":true,\"cst\":" + read.cst->to_json(text) + "}";
            delete read.cst;
            return out;
        }

        const semantics::res_t built = semantics::parse(*semantics_tables, *read.cst, text);
        delete read.cst;

        if (built.ast == nullptr) return error_of("AST_ERROR", "the ast of the document was not built");

        const std::string out = built.ok
            ? "{\"ok\":true,\"ast\":" + built.ast->to_json(text, rule_names.data(), rule_names.size()) + "}"
            : errors_of(built.errors);

        // a tree of nodes is owned by its root, which frees the nodes below it
        delete built.ast;
        return out;
    }
}

// What a host calls of the module: the memory of a language, and the language compiled of it

LANGMAKER_EXPORT char* langmaker_syntax(const int size) {
    syntax_input.assign((size_t) size, '\0');
    return syntax_input.data();
}

LANGMAKER_EXPORT char* langmaker_semantics(const int size) {
    semantics_input.assign((size_t) size, '\0');
    return semantics_input.data();
}

LANGMAKER_EXPORT char* langmaker_alloc(const int size) {
    document_input.assign((size_t) size, '\0');
    return document_input.data();
}

LANGMAKER_EXPORT const char* langmaker_compile() {
    answer = compile_of();
    return answer.c_str();
}

LANGMAKER_EXPORT const char* langmaker_parse() {
    answer = answer_of(text_of(document_input));
    return answer.c_str();
}

LANGMAKER_EXPORT void langmaker_free() {
    std::string empty = {};
    syntax_input.swap(empty);
    semantics_input.swap(empty);
    document_input.swap(empty);
    answer.swap(empty);
}
)CPP";

}
