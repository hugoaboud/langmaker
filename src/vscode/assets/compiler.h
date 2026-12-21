#pragma once

/*
    The compiler of a language, as the wasm module of it

    The live server of the extension reads a language as the workspace holds it: the module
    this asset is the text of compiles the syntax of a language, and the semantics of it, into
    the tables a document is read by, and keeps them until the language is written again. The
    parsers of the notations are the ones of this build of langmaker, so a language which the
    cli reads is a language the editor reads, without a module of it being built.

    What a language is styled with, and what its tests say of it, are read by the module as
    well: the style sheet of a language is read where it is written, so the editor styles the
    document of it as the sheet says now, and the lspec of it is read as one, so the tests of
    a language are run while the language is written.

    It is a file of the extension which is not a source of it: the `vscode` command writes it
    beside the parsers of the notations, and the project which builds the modules of the
    languages builds it as one more of them.
*/

namespace langmaker::vscode::assets {

    /** `wasm/live/compiler.wasm.cpp`: the runtime compiler, and what a host calls of it. */
    inline const char* const COMPILER_WASM_CPP = R"CPP(// langmaker live: the compiler of a language, as the wasm module of it, written by langmaker:
// do not edit.
//
// A host writes the syntax of a language into the memory of the module with `langmaker_syntax`,
// the semantics of it with `langmaker_semantics`, and compiles them with `langmaker_compile`:
// what is compiled is the parser a document of the language is read by, and it is kept until
// the language is compiled again, so a language which was written again is a language read
// again. `langmaker_alloc` writes the text of a document, `langmaker_parse` reads it with the
// language which was compiled last, and `langmaker_cst` says the cst which the ast of it was read
// out of. `langmaker_free` gives the memory of a reading back. A text written with its
// terminator reads as the text before it.
//
// What a language is styled with, and what its tests say of it, are read by the module as well:
// `langmaker_lss` writes the style sheet of a language, which `langmaker_style` says as the
// extension styles the nodes of a document with it, and `langmaker_spec` reads the text of a
// document as an lspec, which is the sections of a language and the tests of them.

#define RUNTIME_MODE

#include "langmaker.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

// the notations a language is styled and tested with: the parser of the lspec of a language,
// and the one of the style sheet of it, which are written beside this module
#include "lspec.h"
#include "lss.h"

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
    std::string style_input = {};
    std::string document_input = {};
    std::string answer = {};
    std::string tree = {};

    /** The cst of the document which was read last, which the ast of it was read out of. */
    const langmaker::CST::Node* cst = nullptr;

    /** The language which was compiled last: the tables a document is read by. */
    std::unique_ptr<syntax::Compiled> syntax_tables = nullptr;
    std::unique_ptr<semantics::Compiled> semantics_tables = nullptr;

    /** The names of the rules of the language, which a node of a tree says it is of. */
    std::vector<const char*> rule_names = {};

    /** The text of a memory a host wrote, which holds the terminator of a C string. */
    std::string text_of(const std::string& held) {
        return (!held.empty() && held.back() == '\0') ? held.substr(0, held.size() - 1) : held;
    }

    /** The cst a host read is a tree of one document, which is held until another is read. */
    void clear_cst() {
        if (cst != nullptr) {
            delete cst;
            cst = nullptr;
        }
    }

    /** Says what went wrong, as a host reads it: the step of a reading which stopped says which
        notation of a language it was written in, so a host marks the file which holds it. */
    std::string error_of(const char* code, const std::string& message, const char* stage = nullptr) {
        std::string out = "{\"ok\":false";
        if (stage != nullptr) out += std::string(",\"stage\":\"") + stage + "\"";
        out += ",\"errors\":[{\"code\":\"" + std::string(code) + "\",\"message\":\""
            + json_escape(message) + "\"}]}";
        return out;
    }

    /** Says the errors of a notation, as a host reads them: the step of a reading which stopped
        is said by the reading of a document, since a test of an lspec says what the error of
        its code must be. */
    template <typename Errors>
    std::string errors_of(const Errors& errors, const char* stage = nullptr) {
        std::string out = "{\"ok\":false";
        if (stage != nullptr) out += std::string(",\"stage\":\"") + stage + "\"";
        out += ",\"errors\":[";

        size_t at = 0;
        for (const auto& one : errors) out += (at++ == 0 ? "" : ",") + one.to_json();
        return out + "]}";
    }

    /** Keeps the errors of a step of a reading, as a host reads them: the errors of the tree
        of a document and the ones of what could not be read of it are said together, since
        what a reader marks is one list of places. */
    template <typename Errors>
    void append_errors(const Errors& errors, std::string& said, size_t& count) {
        for (const auto& one : errors) said += (count++ == 0 ? "" : ",") + one.to_json();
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
            std::string out = errors_of(read.errors, "syntax");
            delete read.cst;
            return out;
        }

        const peg::Grammar* grammar = peg::build(*read.cst, syntax_text);
        delete read.cst;

        syntax_tables.reset(new syntax::Compiled(syntax::compile(*grammar, syntax_text)));
        // a node of an ast owns the nodes it holds, so a tree is deleted at its root
        delete grammar;

        // a syntax of no rule reads no document, and a host is told so before one is written
        if (!syntax_tables->ok) {
            const std::string out = error_of("SYNTAX_ERROR", "the syntax of the language names no rule a document is read by", "syntax");
            syntax_tables.reset();
            return out;
        }

        if (semantics_text.empty()) return "{\"ok\":true,\"ast\":false}";

        // the semantics of it, as the parser of GSF reads it, and the tables of it
        const syntax::res_t read_gsf = gsf::parse(semantics_text);
        if (!read_gsf.ok || read_gsf.cst == nullptr) {
            std::string out = errors_of(read_gsf.errors, "semantics");
            delete read_gsf.cst;
            syntax_tables.reset();
            return out;
        }

        const gsf::Grammar* semantics = gsf::build(*read_gsf.cst, semantics_text);
        delete read_gsf.cst;

        semantics_tables.reset(new semantics::Compiled(*semantics, semantics_text));
        delete semantics;

        // a node of a tree is named by the rule it is of, and the rules of the language are
        // the kinds of the nodes the semantics of it builds
        rule_names.clear();
        for (uint32_t at = 0; at < semantics_tables->grammar.rule_count; at++) {
            rule_names.push_back(semantics_tables->grammar.rules[at].name);
        }

        return "{\"ok\":true,\"ast\":true}";
    }

    /** The answer to the text of a document: the tree of it, and what could not be read of it.

        A document which is being written is not one of the language yet, so what the parser
        could read of it is said as the tree of it: a host draws the parts of the tree it is
        given, and marks the errors where they are. The step a reading stopped at is said when
        it stopped, since a test of an lspec says what the error of its code must be. */
    std::string answer_of(const std::string& text) {
        if (syntax_tables == nullptr) {
            return error_of("NO_LANGUAGE", "no language is compiled to read the document with");
        }

        const syntax::res_t read = syntax::parse(*syntax_tables, text);

        // the cst of the document which was read before is not a tree of this one
        clear_cst();
        // what a document was read as is held, whether the whole of it was read or a part
        cst = read.cst;

        // a text which is read nowhere at all holds no tree to say
        if (read.cst == nullptr) return errors_of(read.errors, "syntax");

        // a language which holds no semantics is read as the notation of it alone, and the
        // cst of a document is what it says of it
        if (semantics_tables == nullptr) {
            std::string said = {};
            size_t count = 0;
            append_errors(read.errors, said, count);

            std::string out = std::string("{\"ok\":") + (read.ok ? "true" : "false");
            if (!read.ok) out += ",\"stage\":\"syntax\"";
            out += ",\"cst\":" + read.cst->to_json(text);
            if (count > 0) out += ",\"errors\":[" + said + "]";
            return out + "}";
        }

        const semantics::res_t built = semantics::parse(*semantics_tables, *read.cst, text);
        if (built.ast == nullptr) return error_of("AST_ERROR", "the ast of the document was not built");

        // what the checks of the ast say of it, which is what the semantics of the language
        // cannot read of a document: a reference to a node no rule of the ast built
        const semantics::Checked checked = semantics::check(*built.ast, *semantics_tables, text);

        // the parts of a document which are not read are said with the tree of it, and what
        // the ast of them could not read is said beside them
        std::string said = {};
        size_t count = 0;
        append_errors(read.errors, said, count);
        append_errors(built.errors, said, count);
        append_errors(checked.errors, said, count);

        const bool ok = read.ok && built.ok;
        std::string out = std::string("{\"ok\":") + (ok ? "true" : "false");
        if (!read.ok) out += ",\"stage\":\"syntax\"";
        else if (!built.ok) out += ",\"stage\":\"semantics\"";
        out += ",\"ast\":" + built.ast->to_json(text, rule_names.data(), rule_names.size());
        if (count > 0) out += ",\"errors\":[" + said + "]";
        out += "}";

        // a tree of nodes is owned by its root, which frees the nodes below it
        delete built.ast;
        return out;
    }

    /** A list of the values of a style sheet, as the json a host reads it by. */
    std::string list_json(const std::string& held) {
        return held.empty() ? "[]" : "[\n        " + held + "\n    ]";
    }

    /** The settings of a type of a style sheet, as the extension draws a token with them. */
    std::string type_json(const std::string& name, const std::string& color, const std::optional<bool>& italic, const std::optional<bool>& bold, const std::optional<bool>& underline) {
        auto font = [](const std::optional<bool>& held) {
            if (!held.has_value()) return std::string("null");
            return std::string(*held ? "true" : "false");
        };

        return "{\"name\": \"" + json_escape(name) + "\", "
            + "\"color\": " + (color.empty() ? "null" : "\"" + json_escape(color) + "\"") + ", "
            + "\"italic\": " + font(italic) + ", "
            + "\"bold\": " + font(bold) + ", "
            + "\"underline\": " + font(underline) + "}";
    }

    /** An assignment of a style sheet, as the extension styles a node or a pattern with it. */
    std::string assignment_json(const std::string& selector, const std::string& type, const std::vector<std::string>& modifiers) {
        std::string held = "{\"selector\": \"" + json_escape(selector) + "\", \"type\": \"" + json_escape(type) + "\", \"modifiers\": [";
        for (size_t at = 0; at < modifiers.size(); at++) {
            held += (at > 0 ? ", " : "") + std::string("\"") + json_escape(modifiers[at]) + "\"";
        }
        return held + "]}";
    }

    /** Says the patterns of a style sheet which are no regex, as a host reads them. */
    std::string problems_json(const std::vector<std::string>& problems) {
        std::string out = ",\"errors\":[";

        for (size_t at = 0; at < problems.size(); at++) {
            out += (at > 0 ? "," : "") + std::string("{\"code\":\"PATTERN\",\"message\":\"")
                + json_escape(problems[at]) + "\"}";
        }
        return out + "]";
    }

    /** The style sheet of a language, as the extension reads it: the types of the tokens of it,
        and what the parser and the text of a document are styled as. A pattern of the text of a
        language is a regex between quotes, or the name of a rule of the language, which is the
        regex the terms of that rule expand into. */
    std::string style_of(const std::string& text, const syntax::Grammar* syntax) {
        const syntax::res_t read = lss::parse(text);
        if (!read.ok || read.cst == nullptr) {
            std::string out = errors_of(read.errors);
            delete read.cst;
            return out;
        }

        const lss::Grammar* grammar = lss::build(*read.cst, text);
        delete read.cst;

        if (grammar == nullptr) return error_of("STYLE_ERROR", "the ast of the style sheet was not built");

        std::string types = {};
        std::string modifiers = {};
        std::string semantics = {};
        std::string regex = {};

        /** The patterns of the sheet which are no regex, which the extension marks in the sheet. */
        std::vector<std::string> problems = {};

        auto push = [](std::string& held, const std::string& one) {
            held += (held.empty() ? "" : ",\n        ") + one;
        };

        // a type is a name, and the color and the style the editor draws it with, which a
        // modifier of a node adds to the type it is of
        auto type_of = [&text](const auto& declaration) {
            std::string color = {};
            std::optional<bool> italic = {};
            std::optional<bool> bold = {};
            std::optional<bool> underline = {};

            for (const auto* param : declaration.params) {
                if (param == nullptr) continue;
                const std::string key = param->key.text(text);
                const std::string value = param->value.text(text);

                if (key == "color") color = value;
                else if (key == "italic") italic = value == "true";
                else if (key == "bold") bold = value == "true";
                else if (key == "underline") underline = value == "true";
            }

            return type_json(declaration.name.text(text), color, italic, bold, underline);
        };

        // a declaration is a type, a modifier of a type, or an assignment, which the
        // variant of the ruleset of it says at run time
        for (const auto& one : grammar->declarations) {
            if (const auto* held = std::get_if<lss::TypeDecl*>(&one)) {
                if (*held != nullptr) push(types, type_of(**held));
                continue;
            }
            if (const auto* held = std::get_if<lss::ModifierDecl*>(&one)) {
                if (*held != nullptr) push(modifiers, type_of(**held));
                continue;
            }
            const auto* assign = std::get_if<lss::AssignDecl*>(&one);
            if (assign == nullptr || *assign == nullptr) continue;

            const lss::AssignDecl* declaration = *assign;
            const std::string scope = declaration->scope.text(text);

            for (const auto* param : declaration->params) {
                if (param == nullptr) continue;
                std::string selector = param->key.text(text);
                const std::string type = param->type.text(text);

                // the key of a pattern is quoted, and the pattern of it is what it quotes
                if (selector.size() >= 2 && selector.front() == '"' && selector.back() == '"') {
                    selector = selector.substr(1, selector.size() - 2);
                }
                // a pattern which is not quoted names a rule of the language, which is the regex
                // the terms of the rule are: a language which is not compiled holds none of them
                else if (scope == "regex") {
                    if (syntax == nullptr) continue;

                    const syntax::Regex held = syntax::regex_of(*syntax, selector);
                    if (!held.ok) {
                        problems.push_back("the pattern `" + selector + "` is no regex: " + held.error);
                        continue;
                    }
                    selector = held.pattern;
                }

                std::vector<std::string> held = {};
                for (const auto& modifier : param->modifiers) held.push_back(modifier.text(text));

                // a pattern of the text names the type its matches are styled as, and a
                // selector names the nodes of the parser styled that way
                push(scope == "regex" ? regex : semantics, assignment_json(selector, type, held));
            }
        }

        // a node of an ast owns the nodes it holds, so a tree is deleted at its root
        delete grammar;

        return "{\"ok\":true,\"style\":{"
            "\"types\":" + list_json(types) + ","
            "\"modifiers\":" + list_json(modifiers) + ","
            "\"semantics\":" + list_json(semantics) + ","
            "\"regex\":" + list_json(regex) + "}"
            + problems_json(problems) + "}";
    }

    /** The text of a document, as an lspec: the sections of the tests of a language, and the
        tests of them. */
    std::string spec_of(const std::string& text) {
        const syntax::res_t read = lspec::parse(text);
        if (!read.ok || read.cst == nullptr) {
            std::string out = errors_of(read.errors);
            delete read.cst;
            return out;
        }

        const lspec::Spec* spec = lspec::build(*read.cst, text);
        delete read.cst;

        if (spec == nullptr) return error_of("SPEC_ERROR", "the ast of the spec was not built");

        std::vector<err::AST::Error> errors = {};
        spec->collect_errors(errors);
        if (!errors.empty()) {
            const std::string out = errors_of(errors);
            delete spec;
            return out;
        }

        const std::string out = "{\"ok\":true,\"spec\":" + spec->to_json(text) + "}";

        // a node of an ast owns the nodes it holds, so a tree is deleted at its root
        delete spec;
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

LANGMAKER_EXPORT char* langmaker_lss(const int size) {
    style_input.assign((size_t) size, '\0');
    return style_input.data();
}

LANGMAKER_EXPORT char* langmaker_alloc(const int size) {
    // a document which is written is not the one which was read before it
    clear_cst();

    document_input.assign((size_t) size, '\0');
    return document_input.data();
}

LANGMAKER_EXPORT const char* langmaker_compile() {
    answer = compile_of();
    return answer.c_str();
}

LANGMAKER_EXPORT const char* langmaker_style() {
    // the pattern of a rule of a language is read out of the tables the language was compiled
    // into, which a host holds until it compiles the language again
    answer = style_of(text_of(style_input), syntax_tables == nullptr ? nullptr : &syntax_tables->grammar);
    return answer.c_str();
}

LANGMAKER_EXPORT const char* langmaker_parse() {
    answer = answer_of(text_of(document_input));
    return answer.c_str();
}

LANGMAKER_EXPORT const char* langmaker_spec() {
    answer = spec_of(text_of(document_input));
    return answer.c_str();
}

LANGMAKER_EXPORT const char* langmaker_cst() {
    // the notation of a document is the tree the ast of it was read out of, so a reader of the
    // tree of a document reads it as well as what the document means
    if (cst == nullptr) {
        tree = "{\"ok\":false,\"errors\":[{\"code\":\"NO_CST\",\"message\":\"no document is read to say the cst of\"}]}";
        return tree.c_str();
    }

    tree = "{\"ok\":true,\"cst\":" + cst->to_json(text_of(document_input)) + "}";
    return tree.c_str();
}

LANGMAKER_EXPORT void langmaker_free() {
    std::string empty = {};
    syntax_input.swap(empty);
    semantics_input.swap(empty);
    style_input.swap(empty);
    document_input.swap(empty);
    answer.swap(empty);
    tree.swap(empty);

    clear_cst();
}
)CPP";

}
