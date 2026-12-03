#pragma once
#include <string>
#include "../lib/test.h"
#include "styling/writer.h"
#include "styling/parser.h"
#include "semantics/parser.h"
#include "syntax/parser.h"

/*
    Fixtures
*/

static const std::string STYLE_SYNTAX =
    "grammar ::= entry+\n"
    "entry ::= key ws ':' ws value eol\n"
    "key ::= word\n"
    "value ::= number | flag | words\n"
    "number ::= [0-9]+\n"
    "flag ::= 'on' | 'off'\n"
    "words ::= word (ws? ',' ws? word)*\n"
    "word ::= letter+\n"
    "letter ::= [a-zA-Z]\n"
    "ws ::= [#x20#x09]+\n"
    "eol ::= ws? [#x0A#x0D#x00]\n";

static const std::string STYLE_GSF =
    "[Config]:\n"
    "  entries[] = #Entry(entry)\n"
    "Entry:\n"
    "  key = text_of(key)\n"
    "  value = #Choice(flag)\n"
    "Choice<\n"
    " Flag: flag\n"
    ">\n"
    "Flag:\n"
    "  raw = text_of(flag)\n";

static const std::string STYLE_LSS =
    "#keyword {\n"
    "  color: #c678dd\n"
    "}\n"
    "#number {\n"
    "  color: #d19a66\n"
    "}\n"
    "@deprecated {\n"
    "  color: #e06c75\n"
    "  strikethrough: true\n"
    "}\n"
    "regex {\n"
    "  \"::=\": keyword\n"
    "  flag: keyword\n"
    "  number: number\n"
    "  words: number\n"
    "}\n"
    "semantics {\n"
    "  Entry: number\n"
    "  Flag: [deprecated]\n"
    "}\n";

static bool style_contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

static const lss::writer::res_t write_style(const std::string& def = STYLE_LSS) {
    static syntax::res_t syntax = syntax::parse(STYLE_SYNTAX);
    static semantics::res_t semantics = semantics::build(*syntax.schema, STYLE_GSF);
    auto style = lss::build(*syntax.schema, *semantics.schema, def);
    if (style.code != err::Code::OK) {
        return { .code = err::Code::LSS_UNSUPPORTED_SYNTAX_TERM, .grammar = "", .json = "" };
    }
    auto res = lss::write_style("mylang", *style.schema, *syntax.schema);
    delete style.schema;
    return res;
}

qb_suite(test_lss_writer, "lss > writer", {

    qb_describe("Regex styles", {

        qb_test("a quoted key is a pattern", {
            auto style = lss::build("#comment {\n  color: #7f848e\n}\nregex {\n  \"/\\*.*?\\*/\": comment\n}\n");
            qb_assert(style.code == err::Code::OK)

            auto res = lss::write_regex_style("mylang", *style.schema);
            qb_assert(res.code == err::Code::OK)
            qb_assert(style_contains(res.grammar, "\"name\": \"comment\""))
            qb_assert(style_contains(res.grammar, "\"match\": \"/\\\\*.*?\\\\*/\""))
            qb_assert(res.warnings.size() == 0)

            delete style.schema;
        })

        qb_test("a syntax node becomes a pattern", {
            auto res = write_style();
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.warnings.size() == 0)
            qb_assert(style_contains(res.grammar, "\"name\": \"number\""))
            qb_assert(style_contains(res.grammar, "\"match\": \"[0-9]+\""))
            qb_assert(style_contains(res.grammar, "\"name\": \"keyword\""))
            qb_assert(style_contains(res.grammar, "\"match\": \"::=\""))
        })

        qb_test("a recursive node is skipped with a warning", {
            auto syntax = syntax::parse("grammar ::= node+\nnode ::= 'x' wrap\nwrap ::= node\n");
            auto semantics = semantics::build(*syntax.schema, "[Root]:\n  raw = text_of()\n");
            auto style = lss::build("#keyword {\n  color: #c678dd\n}\nregex {\n  node: keyword\n}\n");
            qb_assert(style.code == err::Code::OK)

            auto res = lss::write_style("mylang", *style.schema, *syntax.schema);
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.warnings.size() == 1)
            qb_assert(res.warnings[0].message() == "Cannot build a regex for syntax term 'node', it is recursive")
            qb_assert(!style_contains(res.grammar, "\"name\": \"keyword\""))

            delete style.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a syntax node without a syntax is skipped with a warning", {
            auto style = lss::build("#keyword {\n  color: #c678dd\n}\nregex {\n  number: keyword\n}\n");
            qb_assert(style.code == err::Code::OK)

            auto res = lss::write_regex_style("mylang", *style.schema);
            qb_assert(res.code == err::Code::LSS_NO_REGEX_PATTERN)
            qb_assert(res.warnings.size() == 1)
            qb_assert(res.warnings[0].message() == "Cannot derive a regex for 'number' of 'regex number: keyword', the language has no syntax")

            delete style.schema;
        })

        // a charmap that starts with `^` is a class that matches what it does not
        // list, in a pattern as it is in the parser
        qb_test("a charmap that matches what it does not list", {
            auto syntax = syntax::parse(
                "grammar ::= line+\n"
                "line ::= word eol\n"
                "word ::= [^ab]+\n"
                "eol ::= [#x0A]\n"
            );
            qb_assert(syntax.code == err::Code::OK)

            auto style = lss::build("#comment {\n  color: #7f848e\n}\nregex {\n  word: comment\n}\n");
            qb_assert(style.code == err::Code::OK)

            auto res = lss::write_style("mylang", *style.schema, *syntax.schema);
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.warnings.size() == 0)
            qb_assert(style_contains(res.grammar, "\"match\": \"[^ab]+\""))

            delete style.schema;
            delete syntax.schema;
        })

        qb_test("a regex assignment needs a type", {
            auto style = lss::build("#keyword {\n  color: #c678dd\n}\n@deprecated {\n  italic: true\n}\nregex {\n  \"[0-9]+\": [deprecated]\n}\n");
            qb_assert(style.code == err::Code::OK)

            auto res = lss::write_regex_style("mylang", *style.schema);
            qb_assert(res.code == err::Code::LSS_NO_REGEX_PATTERN)
            qb_assert(res.warnings.size() == 1)
            qb_assert(res.warnings[0].message() == "A 'regex' assignment needs a type: 'regex [0-9]+:  [deprecated]'")

            delete style.schema;
        })

        qb_test("no regex assignment, must fail", {
            auto style = lss::build("#keyword {\n  color: #c678dd\n}\n");
            qb_assert(style.code == err::Code::OK)
            auto res = lss::write_regex_style("mylang", *style.schema);
            qb_assert(res.code == err::Code::LSS_NO_REGEX_PATTERN)
            qb_assert(res.grammar == "")
            qb_assert(res.errors.size() == 1)
            delete style.schema;
        })

        qb_test("grammar scope and patterns", {
            auto res = write_style();
            qb_assert(style_contains(res.grammar, "\"name\": \"mylang\""))
            qb_assert(style_contains(res.grammar, "\"scopeName\": \"source.mylang\""))
            qb_assert(style_contains(res.grammar, "\"patterns\": [\n    {\n"))
        })

        qb_test("patterns keep the declaration order", {
            auto res = write_style();
            qb_assert(res.grammar.find("\"::=\"") < res.grammar.find("\"[0-9]+\""))
        })

        qb_test("valid json", {
            auto res = write_style();
            qb_assert(res.grammar.front() == '{')
            qb_assert(res.grammar.back() == '}')
            qb_assert(res.json.front() == '{')
            qb_assert(res.json.back() == '}')
        })
    })

    qb_describe("JSON", {

        qb_test("types", {
            auto res = write_style();
            qb_assert(style_contains(res.json, "\"types\": {"))
            qb_assert(style_contains(res.json, "\"keyword\": {\"color\": \"#c678dd\"}"))
            qb_assert(style_contains(res.json, "\"number\": {\"color\": \"#d19a66\"}"))
        })

        qb_test("modifiers", {
            auto res = write_style();
            qb_assert(style_contains(res.json, "\"modifiers\": {"))
            qb_assert(style_contains(res.json, "\"deprecated\": {\"color\": \"#e06c75\", \"strikethrough\": \"true\"}"))
        })

        qb_test("there is no syntax scope", {
            auto res = write_style();
            qb_assert(!style_contains(res.json, "\"syntax\": {"))
            qb_assert(style_contains(res.json, "\"semantics\": {"))
            qb_assert(style_contains(res.json, "\"regex\": {"))
        })

        qb_test("semantics assignments", {
            auto res = write_style();
            qb_assert(style_contains(res.json, "\"Entry\": {\"type\": \"number\", \"modifiers\": []}"))
            qb_assert(style_contains(res.json, "\"Flag\": {\"type\": \"\", \"modifiers\": [\"deprecated\"]}"))
        })

        qb_test("regex assignments", {
            auto res = write_style();
            qb_assert(style_contains(res.json, "\"::=\": {\"type\": \"keyword\", \"modifiers\": []}"))
            qb_assert(style_contains(res.json, "\"flag\": {\"type\": \"keyword\", \"modifiers\": []}"))
            qb_assert(style_contains(res.json, "\"words\": {\"type\": \"number\", \"modifiers\": []}"))
        })
    })

    qb_describe("Semantic colors", {

        qb_test("the types a semantics assignment uses become token selectors", {
            auto style = lss::build(STYLE_LSS);
            qb_assert(style.code == err::Code::OK)

            auto colors = lss::semantic_colors(*style.schema, lss::Assignment::Scope::SEMANTICS);
            qb_assert(colors.size() == 2)
            qb_assert(colors[0].selector == "number")
            qb_assert(colors[0].value == "\"#d19a66\"")
            qb_assert(colors[1].selector == "*.deprecated")
            qb_assert(colors[1].value == "{\"foreground\": \"#e06c75\", \"strikethrough\": true}")

            delete style.schema;
        })

        qb_test("the types a regex assignment uses become textmate scopes", {
            auto style = lss::build(STYLE_LSS);
            qb_assert(style.code == err::Code::OK)

            auto colors = lss::semantic_colors(*style.schema, lss::Assignment::Scope::REGEX);
            qb_assert(colors.size() == 2)
            qb_assert(colors[0].selector == "keyword")
            qb_assert(colors[0].value == "{ \"foreground\": \"#c678dd\" }")
            qb_assert(colors[1].selector == "number")
            qb_assert(colors[1].value == "{ \"foreground\": \"#d19a66\" }")

            delete style.schema;
        })

        qb_test("a type no assignment of the scope uses is not colored", {
            auto style = lss::build("#keyword {\n  color: #c678dd\n}\nregex {\n  \"::=\": keyword\n}\n");
            qb_assert(style.code == err::Code::OK)

            auto semantics = lss::semantic_colors(*style.schema, lss::Assignment::Scope::SEMANTICS);
            qb_assert(semantics.size() == 0)
            auto regex = lss::semantic_colors(*style.schema, lss::Assignment::Scope::REGEX);
            qb_assert(regex.size() == 1)
            qb_assert(regex[0].selector == "keyword")

            delete style.schema;
        })
    })
})
