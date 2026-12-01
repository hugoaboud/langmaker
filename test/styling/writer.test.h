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
    "Choice<Flag>\n"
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
    "syntax {\n"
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
    if (style.code != lss::res_t::Code::OK) {
        return { .code = lss::writer::res_t::Code::UNSUPPORTED_SYNTAX_TERM, .grammar = "", .json = "", .theme = "" };
    }
    auto res = lss::write_style("mylang", *style.schema, *syntax.schema);
    delete style.schema;
    return res;
}

qb_suite(test_lss_writer, "lss > writer", {

    qb_describe("Regex styles", {

        const std::string regex_style =
            "#comment {\n  color: #7f848e\n  match: \"/\\*.*?\\*/\"\n}\n"
            "#keyword {\n  color: #c678dd\n  match: \"::=|\\|\"\n}\n";

        qb_test("patterns from match parameters", {
            auto style = lss::build(regex_style);
            qb_assert(style.code == lss::res_t::Code::OK)
            qb_assert(style.schema->types.size() == 2)
            qb_assert(style.schema->types[0].params.size() == 2)
            qb_assert(style.schema->types[0].params[1].key == "match")
            qb_assert(style.schema->types[0].params[1].value == "/\\*.*?\\*/")

            auto res = lss::write_regex_style("mylang", *style.schema);
            qb_assert(res.code == lss::writer::res_t::Code::OK)
            qb_assert(style_contains(res.grammar, "\"name\": \"comment\""))
            qb_assert(style_contains(res.grammar, "\"match\": \"/\\\\*.*?\\\\*/\""))
            qb_assert(style_contains(res.grammar, "\"name\": \"keyword\""))
            qb_assert(style_contains(res.json, "\"match\": \"/\\\\*.*?\\\\*/\""))

            delete style.schema;
        })

        qb_test("quoted values keep their text", {
            auto style = lss::build("#a {\n  match: \"a b\"\n}\n");
            qb_assert(style.code == lss::res_t::Code::OK)
            qb_assert(style.schema->types[0].params[0].key == "match")
            qb_assert(style.schema->types[0].params[0].value == "a b")
            delete style.schema;
        })

        qb_test("no match parameter, must fail", {
            auto style = lss::build("#keyword {\n  color: #c678dd\n}\n");
            qb_assert(style.code == lss::res_t::Code::OK)
            auto res = lss::write_regex_style("mylang", *style.schema);
            qb_assert(res.code == lss::writer::res_t::Code::UNSUPPORTED_SYNTAX_TERM)
            qb_assert(res.grammar == "")
            qb_assert(res.errors.size() == 1)
            delete style.schema;
        })
    })

    qb_describe("Grammar", {

        qb_test("scope and patterns", {
            auto res = write_style();
            qb_assert(res.code == lss::writer::res_t::Code::OK)
            qb_assert(style_contains(res.grammar, "\"name\": \"mylang\""))
            qb_assert(style_contains(res.grammar, "\"scopeName\": \"source.mylang\""))
            qb_assert(style_contains(res.grammar, "\"patterns\": ["))
            qb_assert(style_contains(res.grammar, "\"name\": \"keyword\""))
            qb_assert(style_contains(res.grammar, "\"match\": \"on|off\""))
        })

        qb_test("charmap terms", {
            auto res = write_style();
            qb_assert(style_contains(res.grammar, "\"name\": \"number\""))
            qb_assert(style_contains(res.grammar, "\"match\": \"[0-9]+\""))
        })

        qb_test("nested rules", {
            auto res = write_style();
            qb_assert(style_contains(res.grammar, "\"name\": \"number\""))
            qb_assert(style_contains(res.grammar, "[a-zA-Z]+(?:(?:[ \\\\t]+)?,(?:[ \\\\t]+)?[a-zA-Z]+)*"))
        })

        qb_test("literal escaping", {
            auto res = write_style(
                "#keyword {\n  color: #c678dd\n}\n"
                "syntax {\n  flag: keyword\n}\n"
            );
            qb_assert(res.code == lss::writer::res_t::Code::OK)
            qb_assert(style_contains(res.grammar, "\"match\": \"on|off\""))
        })

        qb_test("missing syntax term, must fail", {
            auto res = write_style(
                "#keyword {\n  color: #c678dd\n}\n"
                "syntax {\n  missing: keyword\n}\n"
            );
            qb_assert(res.code == lss::writer::res_t::Code::UNSUPPORTED_SYNTAX_TERM)
            qb_assert(res.grammar == "")
        })

        qb_test("cyclic syntax term, must fail", {
            auto syntax = syntax::parse("grammar ::= node+\nnode ::= 'x' wrap\nwrap ::= node\n");
            auto semantics = semantics::build(*syntax.schema, "[Root]:\n  raw = text_of()\n");
            auto style = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "syntax {\n  node: keyword\n}\n"
            );
            qb_assert(style.code == lss::res_t::Code::OK)

            auto res = lss::write_style("mylang", *style.schema, *syntax.schema);
            qb_assert(res.code == lss::writer::res_t::Code::UNSUPPORTED_SYNTAX_TERM)
            qb_assert(res.grammar == "")

            delete style.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("valid json", {
            auto res = write_style();
            qb_assert(res.grammar.front() == '{')
            qb_assert(res.grammar.back() == '}')
            qb_assert(res.json.front() == '{')
            qb_assert(res.json.back() == '}')
            qb_assert(res.theme.front() == '{')
            qb_assert(res.theme.back() == '}')
            qb_assert(style_contains(res.grammar, "\"patterns\": [\n    {\n"))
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

        qb_test("syntax assignments", {
            auto res = write_style();
            qb_assert(style_contains(res.json, "\"syntax\": {"))
            qb_assert(style_contains(res.json, "\"flag\": {\"type\": \"keyword\", \"modifiers\": []}"))
            qb_assert(style_contains(res.json, "\"words\": {\"type\": \"number\", \"modifiers\": []}"))
        })

        qb_test("semantics assignments", {
            auto res = write_style();
            qb_assert(style_contains(res.json, "\"semantics\": {"))
            qb_assert(style_contains(res.json, "\"Entry\": {\"type\": \"number\", \"modifiers\": []}"))
            qb_assert(style_contains(res.json, "\"Flag\": {\"type\": \"\", \"modifiers\": [\"deprecated\"]}"))
        })
    })

    qb_describe("Theme", {

        qb_test("textmate colors", {
            auto res = write_style();
            qb_assert(style_contains(res.theme, "\"scope\": [\"keyword\"],"))
            qb_assert(style_contains(res.theme, "\"settings\": {\"foreground\": \"#c678dd\"}"))
        })

        qb_test("semantic highlighting is enabled", {
            auto res = write_style();
            qb_assert(style_contains(res.theme, "\"semanticHighlighting\": true,"))
        })

        qb_test("semantic colors", {
            auto res = write_style();
            qb_assert(style_contains(res.theme, "\"semanticTokenColors\": {"))
            qb_assert(style_contains(res.theme, "\"keyword\": \"#c678dd\""))
            qb_assert(style_contains(res.theme, "\"*.deprecated\": {\"foreground\": \"#e06c75\", \"strikethrough\": true}"))
        })
    })
})
