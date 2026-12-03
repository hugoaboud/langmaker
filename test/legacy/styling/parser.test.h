#pragma once
#include <string>
#include "../lib/test.h"
#include "styling/nodes.h"
#include "styling/parser.h"
#include "semantics/parser.h"
#include "syntax/parser.h"

/*
    Fixtures
*/

static const std::string LSS_SYNTAX =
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

static const std::string LSS_GSF =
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

static const std::string LSS_STYLE =
    "// style fixture\n"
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
    "  flag: keyword\n"
    "  number: number\n"
    "  \"w[a-z]+\": keyword [deprecated]\n"
    "}\n"
    "semantics {\n"
    "  Entry: number\n"
    "  Flag: [deprecated]\n"
    "}\n";

static const CSTNode* find_cst(const CSTNode& node, const std::string& rule) {
    if (node.rule == rule) return &node;
    for (const auto& it : node.children) {
        const CSTNode* res = find_cst(it, rule);
        if (res != nullptr) return res;
    }
    return nullptr;
}

static bool lss_contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

qb_suite(test_lss_parser, "lss > parser", {

    qb_describe("Fixtures", {

        qb_test("EBNF", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            qb_assert(syntax.code == err::Code::OK)
            delete syntax.schema;
        })

        qb_test("GSF", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            qb_assert(syntax.code == err::Code::OK)
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            qb_assert(semantics.code == err::Code::OK)
            delete semantics.schema;
            delete syntax.schema;
        })
    })

    qb_describe("Parse", {

        qb_test("type declaration", {
            auto root = lss::parse("#keyword {\n  color: #c678dd\n}\n");
            qb_assert(root.errors.size() == 0)
        })

        qb_test("modifier declaration", {
            auto root = lss::parse("@deprecated {\n  color: #e06c75\n}\n");
            qb_assert(root.errors.size() == 0)
        })

        qb_test("regex declaration", {
            auto root = lss::parse("regex {\n  \"[a-z]+\": keyword\n}\n");
            qb_assert(root.errors.size() == 0)
        })

        qb_test("syntax is not a declaration any more", {
            auto root = lss::parse("syntax {\n  flag: keyword\n}\n");
            qb_assert(root.has_errors())
        })

        qb_test("semantics declaration", {
            auto root = lss::parse("semantics {\n  Flag: [deprecated]\n}\n");
            qb_assert(root.errors.size() == 0)
        })

        qb_test("empty lines and comments", {
            auto root = lss::parse("// a comment\n\n#keyword {\n  color: #c678dd\n}\n\n");
            qb_assert(root.errors.size() == 0)
        })

        // errors stay on the node that failed, they are not copied to parents
        // end of input matches the null every rule ends its line with
        qb_test("no trailing newline", {
            auto res = lss::build("#keyword {\n  color: #c678dd\n}");
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.schema->types.size() == 1)
            delete res.schema;
        })

        // the error says what the block was still waiting for, once
        qb_test("missing closing brace, must fail", {
            auto root = lss::parse("#keyword {\n  color: #c678dd\n");
            qb_assert(root.has_errors())
            std::vector<CSTError> errors;
            root.collect_errors(errors);
            qb_assert(errors.size() == 1)
            qb_assert(errors[0].ref != nullptr && std::string(errors[0].ref) == "'}'")
        })

        qb_test("parameter without value, must fail", {
            auto root = lss::parse("#keyword {\n  color:\n}\n");
            qb_assert(root.has_errors())
            std::vector<CSTError> errors;
            root.collect_errors(errors);
            qb_assert(errors.size() == 1)
        })
    })

    qb_describe("AST", {

        qb_test("parent selection", {
            auto cst = lss::parse("#alpha {\n  color: #fff\n}\n");
            cst_set_parents(cst);

            const CSTNode* param = find_cst(cst, "param");
            qb_assert(param != nullptr)
            if (param == nullptr) return;

            const CSTNode* parent = smt::select(*param, { smt::Term{ "^", 0 } });
            qb_assert(parent != nullptr)
            qb_assert(parent->rule == "type_decl")
            qb_assert(smt::select(*param, { smt::Term{ "^", 0 }, smt::Term{ nullptr, 1 } })->text("#alpha {\n  color: #fff\n}\n") == "alpha")
        })
    })

    qb_describe("Build", {

        qb_test("types, modifiers and assignments", {
            auto res = lss::build(LSS_STYLE);
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.schema->types.size() == 2)
            qb_assert(res.schema->modifiers.size() == 1)
            qb_assert(res.schema->assignments.size() == 5)
            delete res.schema;
        })

        qb_test("type params", {
            auto res = lss::build(LSS_STYLE);
            const auto type = res.schema->find_type("keyword");
            qb_assert(type != nullptr)
            qb_assert(type->params.size() == 1)
            qb_assert(type->name == "keyword")
            qb_assert(type->params.front().key == "color")
            qb_assert(type->params.front().value == "#c678dd")
            delete res.schema;
        })

        qb_test("modifier params", {
            auto res = lss::build(LSS_STYLE);
            const auto modifier = res.schema->find_modifier("deprecated");
            qb_assert(modifier != nullptr)
            qb_assert(modifier->params.size() == 2)
            qb_assert(lss::find_param(modifier->params, "strikethrough")->value == "true")
            delete res.schema;
        })

        qb_test("regex assignment", {
            auto res = lss::build(LSS_STYLE);
            qb_assert(res.schema->assignments[1].scope == lss::Assignment::Scope::REGEX)
            qb_assert(res.schema->assignments[1].name() == "number")
            qb_assert(res.schema->assignments[1].type == "number")
            qb_assert(res.schema->assignments[1].modifiers.size() == 0)
            delete res.schema;
        })

        qb_test("regex assignment with modifier", {
            auto res = lss::build(LSS_STYLE);
            qb_assert(res.schema->assignments[2].scope == lss::Assignment::Scope::REGEX)
            qb_assert(res.schema->assignments[2].name() == "w[a-z]+")
            qb_assert(res.schema->assignments[2].quoted)
            qb_assert(res.schema->assignments[2].type == "keyword")
            qb_assert(res.schema->assignments[2].modifiers.size() == 1)
            qb_assert(res.schema->assignments[2].modifiers.front() == "deprecated")
            delete res.schema;
        })

        qb_test("semantics assignment without type", {
            auto res = lss::build(LSS_STYLE);
            qb_assert(res.schema->assignments[4].scope == lss::Assignment::Scope::SEMANTICS)
            qb_assert(res.schema->assignments[4].name() == "Flag")
            qb_assert(res.schema->assignments[4].type == "")
            qb_assert(res.schema->assignments[4].modifiers.front() == "deprecated")
            delete res.schema;
        })

        qb_test("to_str", {
            auto res = lss::build(LSS_STYLE);
            const auto str = res.schema->to_str();
            qb_assert(lss_contains(str, "#keyword color: #c678dd"))
            qb_assert(lss_contains(str, "@deprecated color: #e06c75 strikethrough: true"))
            qb_assert(lss_contains(str, "regex w[a-z]+: keyword [deprecated]"))
            qb_assert(lss_contains(str, "semantics Flag:  [deprecated]"))
            delete res.schema;
        })

        qb_test("selector paths", {
            auto res = lss::build("#property {\n  color: #8599c2\n}\n#keyword {\n  color: #c678dd\n}\nsemantics {\n  Declaration.name: keyword\n  Entry: property\n}\n");
            qb_assert(res.code == err::Code::OK)
            const auto& assignment = res.schema->assignments[0];
            qb_assert(assignment.scope == lss::Assignment::Scope::SEMANTICS)
            qb_assert(assignment.path.size() == 2)
            qb_assert(assignment.path[0] == "Declaration")
            qb_assert(assignment.path[1] == "name")
            qb_assert(assignment.name() == "Declaration.name")
            qb_assert(assignment.type == "keyword")
            qb_assert(res.schema->assignments[1].path.size() == 1)
            delete res.schema;
        })

        qb_test("regex assignments", {
            auto res = lss::build("#number {\n  color: #4296b5\n}\nregex {\n  \"[0-9]+\": number\n  number: number\n}\n");
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.schema->assignments.size() == 2)

            const auto& pattern = res.schema->assignments[0];
            qb_assert(pattern.scope == lss::Assignment::Scope::REGEX)
            qb_assert(pattern.quoted)
            qb_assert(pattern.path.size() == 1)
            qb_assert(pattern.name() == "[0-9]+")

            // a syntax node is a key too, its regex comes from the EBNF
            const auto& term = res.schema->assignments[1];
            qb_assert(term.scope == lss::Assignment::Scope::REGEX)
            qb_assert(!term.quoted)
            qb_assert(term.name() == "number")
            delete res.schema;
        })

        qb_test("a dotted pattern stays a single key", {
            auto res = lss::build("#number {\n  color: #4296b5\n}\nregex {\n  \"[0-9]+\\.[0-9]+\": number\n}\n");
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.schema->assignments[0].path.size() == 1)
            delete res.schema;
        })

        qb_test("a selector needs a term between its dots", {
            auto res = lss::build("semantics {\n  Assign..key: keyword\n}\n");
            qb_assert(res.code == err::Code::LSS_SYNTAX_ERROR)
            qb_assert(res.schema == nullptr)
        })

        qb_test("missing type, must fail", {
            auto res = lss::build("regex {\n  \"[a-z]+\": missing\n}\n");
            qb_assert(res.code == err::Code::LSS_MISSING_TYPE)
            qb_assert(res.schema == nullptr)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::AST)
            qb_assert(res.errors[0].message() == "Missing LSS type '#missing' referenced by 'regex [a-z]+: missing'")
        })

        qb_test("missing modifier, must fail", {
            auto res = lss::build("#keyword {\n  color: #c678dd\n}\nsemantics {\n  Flag: keyword [missing]\n}\n");
            qb_assert(res.code == err::Code::LSS_MISSING_MODIFIER)
            qb_assert(res.schema == nullptr)
        })

        qb_test("duplicate type, must fail", {
            auto res = lss::build("#keyword {\n  color: #c678dd\n}\n#keyword {\n  color: #d19a66\n}\n");
            qb_assert(res.code == err::Code::LSS_DUPLICATE_TERM)
        })

        qb_test("duplicate modifier, must fail", {
            auto res = lss::build("@deprecated {\n  color: #c678dd\n}\n@deprecated {\n  color: #d19a66\n}\n");
            qb_assert(res.code == err::Code::LSS_DUPLICATE_TERM)
        })

        qb_test("duplicate assignment, must fail", {
            auto res = lss::build(
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  Flag: keyword\n}\n"
                "semantics {\n  Flag: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_DUPLICATE_ASSIGNMENT)
        })

        qb_test("empty assignment, must fail", {
            auto res = lss::build("semantics {\n  Flag:\n}\n");
            qb_assert(res.code == err::Code::LSS_EMPTY_ASSIGNMENT)
        })

        qb_test("syntax error, must fail", {
            const std::string def = "#keyword {\n  color: #c678dd\n";
            auto res = lss::build(def);
            qb_assert(res.code == err::Code::LSS_SYNTAX_ERROR)
            qb_assert(res.schema == nullptr)
            qb_assert(res.errors.size() > 0)
            qb_assert(res.errors.front().kind == diag::Error::Kind::CST)

            // a parser that continues reads to the end: it reports what the block
            // was still waiting for, where it was waiting for it
            const auto& last = res.errors.back();
            qb_assert(last.message() == "'}' is required")
            qb_assert(diag::locate(def, last.pos).line == 3)
        })
    })

    qb_describe("Check", {

        qb_test("terms exist", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema, LSS_STYLE);
            qb_assert(res.code == err::Code::OK)
            delete res.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("missing syntax term, must fail", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "regex {\n  missing: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_MISSING_SYNTAX_TERM)
            qb_assert(res.schema == nullptr)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].message() == "Missing syntax term 'missing' referenced by 'regex missing: keyword'")
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a prop the gsf does not declare, must fail", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  Entry.missing: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_UNKNOWN_SEMANTICS_PROP)
            qb_assert(res.errors[0].message() == "Prop 'missing' of 'Entry' is not declared in the GSF")
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("an ast selector styles a prop", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  Entry.key: keyword\n  Choice: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.schema->assignments.size() == 2)
            delete res.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a selector cannot walk past a text prop", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  Entry.key.deeper: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_UNKNOWN_SEMANTICS_PROP)
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a regex pattern is not a term to look up", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "regex {\n  \"[0-9]+\": keyword\n}\n"
            );
            qb_assert(res.code == err::Code::OK)
            delete res.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a regex key that is not quoted must name a term", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "regex {\n  missing: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_MISSING_SYNTAX_TERM)
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("missing semantics term, must fail", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  Missing: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_MISSING_SEMANTICS_TERM)
            qb_assert(res.schema == nullptr)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].message() == "Missing semantics term 'Missing' referenced by 'semantics Missing: keyword'")
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("root rule and ruleset are valid semantics terms", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  Config: keyword\n  Choice: keyword\n  Flag: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::OK)
            delete res.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a selector of a single term styles the node itself", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  Flag: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.schema->assignments.size() == 1)
            qb_assert(res.schema->assignments[0].path.size() == 1)
            qb_assert(res.schema->assignments[0].path[0] == "Flag")
            qb_assert(!res.schema->assignments[0].reference)
            delete res.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a selector can name the references that resolve to a rule", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  ref<Flag>: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.schema->assignments[0].reference)
            qb_assert(res.schema->assignments[0].path.size() == 1)
            qb_assert(res.schema->assignments[0].path[0] == "Flag")
            qb_assert(res.schema->assignments[0].name() == "ref<Flag>")
            delete res.schema;
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a reference selector names a rule of the gsf", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "semantics {\n  ref<Missing>: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_MISSING_SEMANTICS_TERM)
            qb_assert(res.errors[0].message() == "Missing semantics term 'Missing' referenced by 'semantics ref<Missing>: keyword'")
            delete semantics.schema;
            delete syntax.schema;
        })

        qb_test("a reference selector has no meaning on a regex", {
            auto syntax = syntax::parse(LSS_SYNTAX);
            auto semantics = semantics::build(*syntax.schema, LSS_GSF);
            auto res = lss::build(*syntax.schema, *semantics.schema,
                "#keyword {\n  color: #c678dd\n}\n"
                "regex {\n  ref<Flag>: keyword\n}\n"
            );
            qb_assert(res.code == err::Code::LSS_REF_IN_REGEX)
            qb_assert(res.errors[0].message() == "A 'ref' selector styles references, not text: 'ref<Flag>'")
            delete res.schema;
            delete semantics.schema;
            delete syntax.schema;
        })
    })
})
