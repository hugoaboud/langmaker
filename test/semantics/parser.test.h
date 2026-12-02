#pragma once
#include "../lib/test.h"
#include "cst.h"
#include "semantics/parser.h"
#include "syntax/parser.h"

#define PARSER_SYNTAX "grammar ::= animal ';'\nanimal ::= 'cat' | 'dog'"

static const syntax::Schema* build_syntax(const std::string& ebnf) {
    return syntax::parse(ebnf).schema;
}

qb_suite(test_semantics_parser, "semantics > parser", {

    qb_describe("Parse", {
    
        // an error is reported once, where the rule that needed something stopped
        qb_test("Incomplete rule, must fail", {
            std::string input = "Box\n";
            auto root = semantics::parse(input);
            qb_assert(root.has_errors())
            std::vector<CSTError> errors;
            root.collect_errors(errors);
            qb_assert(errors.size() == 1)
        })

        qb_test("Rule without prop, must fail", {
            std::string input = "Box:\n";
            auto root = semantics::parse(input);
            qb_assert(root.has_errors())
            std::vector<CSTError> errors;
            root.collect_errors(errors);
            qb_assert(errors.size() == 1)
        })

        // `^` steps to the parent cst node, composed like any other term
        qb_test("Parent term", {
            std::string input = "Box:\n name = text_of(^.name)\n";
            auto root = semantics::parse(input);
            qb_assert(root.has_errors() == false)
        })

        qb_test("Rule with single prop", {
            std::string input = "Box:\n type = text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Rule with single optional prop", {
            std::string input = "Box:\n type? = text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Rule with list prop", {
            std::string input = "Box:\n types[] = text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Rule with list optional prop", {
            std::string input = "Box:\n types[]? = text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Rule with map prop", {
            std::string input = "Box:\n types{} = {0} text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Rule with optional map prop", {
            std::string input = "Box:\n types{}? = {0} text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Rule with single and list prop", {
            std::string input = "Box:\n type = text_of()\n color[] = text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Rule with two props", {
            std::string input = "Box:\n type = text_of(0)\n color = text_of(1)\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Root rule", {
            std::string input = "[World]:\n boxes[] = text_of()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("AST Node transformer, no selector", {
            std::string input = "Box:\n size = #Size()\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("AST Node transformer, with selector", {
            std::string input = "Box:\n size = #Size(dim)\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("ValueOf transformer", {
            std::string input = "Box:\n size = value_of(0)\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Exists transformer", {
            std::string input = "Box:\n size = exists(0)\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Choice transformer", {
            std::string input = "Box:\n size = choice({\n A: 0\n B: 1\n })\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Index selector", {
            std::string input = "Box:\n size = text_of(0)\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Indexed selector", {
            std::string input = "Box:\n size = text_of(dim[0])\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Deep selector", {
            std::string input = "Box:\n size = text_of(dim.x)\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Complex selector", {
            std::string input = "Box:\n size = text_of(a[0].b.1.c.d[2])\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Shaper, single param", {
            std::string input = "Box:\n size = #Size({\n x: 0\n})\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Shaper, multiple params", {
            std::string input = "Box:\n size = #Size({\n x: 0\n y: dim.2\n})\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Nested shaper", {
            std::string input = "Box:\n size = #Size({\n x: 0\n y: {\n a: 1\n b: 2\n }\n })\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Variants", {
            std::string input = "Box:\n size = value_of(0) | text_of(1)\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Ruleset", {
            std::string input = "Shape<\n Square: 1.square_decl\n Circle: 0\n Dot\n>\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Ruleset with cst selectors", {
            std::string input = "Shape<\n Square(type_decl): 1.square_decl\n Circle()\n Dot\n>\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Ruleset on one line, must fail", {
            std::string input = "Shape<Square, Circle>\n";
            auto root = semantics::parse(input);
            qb_assert(root.has_errors())
        })

        qb_test("Line comment", {
            std::string input = "// leading comment\nBox:\n // body comment\n type = text_of() // trailing comment\n// trailing line\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Comment in shaper", {
            std::string input = "Box:\n size = #Size({\n  x: 0 // unit\n })\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })

        qb_test("Blank lines", {
            std::string input = "\nBox:\n\n type = text_of()\n\nAnimal:\n type = text_of()\n\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })
    })

    qb_describe("Build", {

        qb_test("Parent term", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Zoo]:\n kind = text_of(^.animal)\n");
            qb_assert_or(res.code == err::Code::OK, { delete syntax; })
            const auto& rule = *res.schema->root;
            const auto prop = rule.props.find("kind");
            qb_assert_or(prop != rule.props.end(), { delete res.schema; delete syntax; })
            const auto& transform = std::get<semantics::TextOfTransform>(prop->second.variant.transforms.front());
            qb_assert(transform.selector.terms.size() == 2)
            qb_assert(transform.selector.terms[0].parent == true)
            qb_assert(transform.selector.terms[1].rule == "animal")
            qb_assert(transform.selector.terms[1].index == 0)
            qb_assert(transform.selector.to_str() == "^.animal[0]")
            delete res.schema;
            delete syntax;
        })

        qb_test("Invalid GSF, must fail", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "Box\n");
            qb_assert_or(res.code == err::Code::GSF_SYNTAX_ERROR, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Missing root rule", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "Animal:\n type = text_of()\n");
            qb_assert_or(res.code == err::Code::GSF_NO_ROOT_RULE, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Invalid CST rule", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Zoo]:\n size = text_of(box)\n");
            qb_assert_or(res.code == err::Code::GSF_INVALID_CST_RULE, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Invalid CST term", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Zoo]:\n size = text_of(2)\n");
            qb_assert_or(res.code == err::Code::GSF_INVALID_CST_TERM, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Missing AST rule", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Zoo]:\n animals[] = #Animal(animal)\n");
            qb_assert_or(res.code == err::Code::GSF_MISSING_RULE, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Missing ruleset rule", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Zoo]:\n animals[] = #Animal(animal)\nAnimal<\n Cat: 0\n Dog: 1\n>\n");
            qb_assert_or(res.code == err::Code::GSF_MISSING_RULE, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Sample parser", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal:\n"
                " type = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            qb_assert(res.schema->root.has_value())
            qb_assert(res.schema->root->name == "Zoo")
            qb_assert(res.schema->root->props.size() == 1)
            qb_assert(res.schema->rules.size() == 1)

            const auto& animals = res.schema->root->props.at("animals");
            qb_assert(animals.cardinality == semantics::Prop::LIST)
            qb_assert(!animals.optional)
            qb_assert(animals.variant.transforms.size() == 1)

            const auto& transform = animals.variant.transforms.front();
            qb_assert(transform.index() == 4)
            qb_assert(std::get<semantics::RuleTransform>(transform).rule == "Animal")

            const auto& animal = std::get<semantics::Rule>(res.schema->rules.front());
            qb_assert(animal.name == "Animal")
            qb_assert(std::get<semantics::TextOfTransform>(animal.props.at("type").variant.transforms.front()).selector.terms.size() == 0)

            delete res.schema;
            delete syntax;
        })

        qb_test("Cardinality and optional", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " single = text_of()\n"
                " list[] = text_of()\n"
                " opt? = text_of()\n"
                " optlist[]? = text_of()\n"
                " map{} = {0} text_of()\n"
                " optmap{}? = {0} text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const auto& props = res.schema->root->props;
            qb_assert(props.at("single").cardinality == semantics::Prop::SINGLE)
            qb_assert(!props.at("single").optional)
            qb_assert(props.at("list").cardinality == semantics::Prop::LIST)
            qb_assert(!props.at("list").optional)
            qb_assert(props.at("opt").cardinality == semantics::Prop::SINGLE)
            qb_assert(props.at("opt").optional)
            qb_assert(props.at("optlist").cardinality == semantics::Prop::LIST)
            qb_assert(props.at("optlist").optional)
            qb_assert(props.at("map").cardinality == semantics::Prop::MAP)
            qb_assert(!props.at("map").optional)
            qb_assert(props.at("map").map_selector.has_value())
            qb_assert(props.at("map").map_selector->terms.size() == 1)
            qb_assert(props.at("optmap").cardinality == semantics::Prop::MAP)
            qb_assert(props.at("optmap").optional)

            delete res.schema;
            delete syntax;
        })

        qb_test("Transformers", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " text = text_of()\n"
                " value = value_of(1)\n"
                " exists = exists(1)\n"
                " choice = choice({\n"
                "  A: 0\n"
                "  B: 1\n"
                " })\n"
                " rule = #Animal(1)\n"
                "Animal:\n"
                " type = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const auto& props = res.schema->root->props;
            qb_assert(props.at("text").variant.transforms.front().index() == 0)
            qb_assert(props.at("value").variant.transforms.front().index() == 1)
            qb_assert(props.at("exists").variant.transforms.front().index() == 2)
            qb_assert(props.at("choice").variant.transforms.front().index() == 3)
            qb_assert(props.at("rule").variant.transforms.front().index() == 4)

            const auto& choice = std::get<semantics::ChoiceTransform>(props.at("choice").variant.transforms.front());
            qb_assert(choice.shaper.props.size() == 2)
            qb_assert(choice.shaper.props.front().first == "A")

            delete res.schema;
            delete syntax;
        })

        qb_test("Reference transformer", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " first = ref<Animal.type>(1)\n"
                "Animal:\n"
                " type = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const auto& transform = res.schema->root->props.at("first").variant.transforms.front();
            qb_assert(transform.index() == 5)

            const auto& reference = std::get<semantics::RefTransform>(transform);
            qb_assert(reference.path.size() == 2)
            qb_assert(reference.path[0] == "Animal")
            qb_assert(reference.path[1] == "type")
            qb_assert(reference.selector.terms.size() == 1)
            qb_assert(reference.selector.terms[0].index == 1)
            qb_assert(reference.to_str() == "ref<Animal.type>(1)")

            delete res.schema;
            delete syntax;
        })

        qb_test("Variants", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " item = #Animal(0) | #Animal(1)\n"
                "Animal:\n"
                " type = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const auto& transforms = res.schema->root->props.at("item").variant.transforms;
            qb_assert(transforms.size() == 2)
            qb_assert(transforms.front().index() == 4)
            qb_assert(transforms.back().index() == 4)

            delete res.schema;
            delete syntax;
        })

        qb_test("Selector path", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Zoo]:\n size = text_of(animal[1].b.2.c[3])\n");
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const auto& transform = res.schema->root->props.at("size").variant.transforms.front();
            const auto& terms = std::get<semantics::TextOfTransform>(transform).selector.terms;
            qb_assert(terms.size() == 4)
            qb_assert(terms[0].rule == "animal")
            qb_assert(terms[0].index == 1)
            qb_assert(terms[1].rule == "b")
            qb_assert(terms[1].index == 0)
            qb_assert(terms[2].rule.size() == 0)
            qb_assert(terms[2].index == 2)
            qb_assert(terms[3].rule == "c")
            qb_assert(terms[3].index == 3)

            delete res.schema;
            delete syntax;
        })

        qb_test("Shaper", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " item = #Animal({\n"
                "  x: 0\n"
                "  y: {\n"
                "   a: 1\n"
                "  }\n"
                " })\n"
                "Animal:\n"
                " type = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const auto& transform = res.schema->root->props.at("item").variant.transforms.front();
            const auto& ref = std::get<semantics::RuleTransform>(transform).cst_ref;
            qb_assert(ref.index() == 1)

            const auto& shaper = *std::get<std::shared_ptr<semantics::Shaper>>(ref);
            qb_assert(shaper.props.size() == 2)
            qb_assert(shaper.props[0].first == "x")
            qb_assert(shaper.props[0].second.index() == 0)
            qb_assert(shaper.props[1].first == "y")
            qb_assert(shaper.props[1].second.index() == 1)

            const auto& nested = *std::get<std::shared_ptr<semantics::Shaper>>(shaper.props[1].second);
            qb_assert(nested.props.size() == 1)
            qb_assert(nested.props.front().first == "a")

            delete res.schema;
            delete syntax;
        })

        qb_test("Ruleset", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal<\n"
                " Cat: 0\n"
                " Dog: 1\n"
                ">\n"
                "Cat:\n"
                " name = text_of()\n"
                "Dog:\n"
                " name = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            qb_assert(res.schema->rules.size() == 3)

            const semantics::Ruleset* ruleset = nullptr;
            for (const auto& it : res.schema->rules) {
                if (it.index() == 1) ruleset = &std::get<semantics::Ruleset>(it);
            }
            qb_assert(ruleset != nullptr)
            qb_assert(ruleset->name == "Animal")
            qb_assert(ruleset->rules.size() == 2)
            qb_assert(ruleset->rules.front().name == "Cat")
            qb_assert(ruleset->rules.back().name == "Dog")
            qb_assert(ruleset->rules.front().selector.terms.size() == 1)
            qb_assert(ruleset->rules.back().selector.terms.size() == 1)

            delete res.schema;
            delete syntax;
        })

        qb_test("Ruleset with selectors", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal<\n"
                " Cat: 0.animal\n"
                " Dog: 1\n"
                " Bird\n"
                ">\n"
                "Cat:\n"
                " name = text_of()\n"
                "Dog:\n"
                " name = text_of()\n"
                "Bird:\n"
                " name = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const semantics::Ruleset* ruleset = nullptr;
            for (const auto& it : res.schema->rules) {
                if (it.index() == 1) ruleset = &std::get<semantics::Ruleset>(it);
            }
            qb_assert(ruleset != nullptr)
            qb_assert(ruleset->rules.size() == 3)

            qb_assert(ruleset->rules[0].name == "Cat")
            qb_assert(ruleset->rules[0].selector.terms.size() == 2)
            qb_assert(ruleset->rules[0].selector.terms[1].rule == "animal")

            qb_assert(ruleset->rules[1].name == "Dog")
            qb_assert(ruleset->rules[1].selector.terms.size() == 1)
            qb_assert(ruleset->rules[1].selector.terms[0].index == 1)

            // no `:` is an empty selector: it picks the node the ruleset was built from
            qb_assert(ruleset->rules[2].name == "Bird")
            qb_assert(ruleset->rules[2].selector.terms.size() == 0)

            // no parentheses is an empty cst selector: nothing is mapped first
            qb_assert(ruleset->rules[0].cst_selector.terms.size() == 0)
            qb_assert(ruleset->rules[1].cst_selector.terms.size() == 0)
            qb_assert(ruleset->rules[2].cst_selector.terms.size() == 0)

            delete res.schema;
            delete syntax;
        })

        // a cst selector in parentheses maps the node the ruleset was given, and
        // the selector after the `:` reads what it maps
        qb_test("Ruleset with cst selectors", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal<\n"
                " Cat(animal): 0\n"
                " Dog()\n"
                " Bird\n"
                ">\n"
                "Cat:\n"
                " name = text_of()\n"
                "Dog:\n"
                " name = text_of()\n"
                "Bird:\n"
                " name = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            const semantics::Ruleset* ruleset = nullptr;
            for (const auto& it : res.schema->rules) {
                if (it.index() == 1) ruleset = &std::get<semantics::Ruleset>(it);
            }
            qb_assert(ruleset != nullptr)
            qb_assert(ruleset->rules.size() == 3)

            qb_assert(ruleset->rules[0].cst_selector.terms.size() == 1)
            qb_assert(ruleset->rules[0].cst_selector.terms[0].rule == "animal")
            qb_assert(ruleset->rules[0].selector.terms.size() == 1)

            // an empty one maps nothing, so the rule reads the node it was given
            qb_assert(ruleset->rules[1].name == "Dog")
            qb_assert(ruleset->rules[1].cst_selector.terms.size() == 0)
            qb_assert(ruleset->rules[1].selector.terms.size() == 0)

            qb_assert(ruleset->rules[2].cst_selector.terms.size() == 0)

            delete res.schema;
            delete syntax;
        })

        qb_test("Invalid CST rule in ruleset cst selector", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal<\n"
                " Cat(box): 0\n"
                ">\n"
                "Cat:\n"
                " name = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::GSF_INVALID_CST_RULE, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Invalid CST rule in ruleset selector", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal<\n"
                " Cat: 0.box\n"
                ">\n"
                "Cat:\n"
                " name = text_of()\n"
            );
            qb_assert_or(res.code == err::Code::GSF_INVALID_CST_RULE, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Comments are dropped", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "// a configuration\n"
                "\n"
                "[Zoo]: // the root rule\n"
                " // every animal, in order\n"
                " animals[] = #Animal(animal) // a list\n"
                "\n"
                "Animal:\n"
                " type = text_of() // the matched text\n"
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            qb_assert(res.schema->root->props.size() == 1)
            qb_assert(res.schema->rules.size() == 1)
            qb_assert(std::get<semantics::Rule>(res.schema->rules.front()).props.size() == 1)

            delete res.schema;
            delete syntax;
        })

        qb_test("Strict, GSF errors are fatal", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal:\n"
                " type = text_of()\n"
                "??\n"
            );
            qb_assert_or(res.code == err::Code::GSF_SYNTAX_ERROR, {
                delete res.schema;
                delete syntax;
            })
            delete res.schema;
            delete syntax;
        })

        qb_test("Best effort, GSF errors are ignored", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax,
                "[Zoo]:\n"
                " animals[] = #Animal(animal)\n"
                "Animal:\n"
                " type = text_of()\n"
                "??\n",
                false
            );
            qb_assert_or(res.code == err::Code::OK, {
                delete res.schema;
                delete syntax;
            })

            qb_assert(res.schema->root->name == "Zoo")
            qb_assert(res.schema->rules.size() == 1)

            delete res.schema;
            delete syntax;
        })
    })
    qb_describe("Errors", {

        qb_test("syntax errors carry positions", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            const std::string def = "[Root]:\n  raw = text_of()\n\nBroken line\n";
            auto res = semantics::build(*syntax, def);
            qb_assert(res.code == err::Code::GSF_SYNTAX_ERROR)
            qb_assert(res.errors.size() > 0)
            qb_assert(res.errors.front().kind == diag::Error::Kind::CST)

            bool located = false;
            for (const auto& it : res.errors) {
                if (it.pos == diag::NO_POSITION) continue;
                if (diag::locate(def, it.pos).line == 4) located = true;
            }
            qb_assert(located)

            delete syntax;
        })

        qb_test("missing rule", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Root]:\n  raw = #Missing(animal)\n");
            qb_assert(res.code == err::Code::GSF_MISSING_RULE)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::AST)
            qb_assert(res.errors[0].message() == "Missing AST rule 'Missing'")
            qb_assert(res.errors[0].pos == diag::NO_POSITION)
            delete syntax;
        })

        qb_test("invalid cst rule", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "[Root]:\n  raw = text_of(missing)\n");
            qb_assert(res.code == err::Code::GSF_INVALID_CST_RULE)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::AST)
            qb_assert(res.errors[0].message() == "Invalid CST rule 'missing'")
            delete syntax;
        })

        qb_test("missing root rule", {
            auto syntax = build_syntax(PARSER_SYNTAX);
            auto res = semantics::build(*syntax, "Animal:\n type = text_of()\n");
            qb_assert(res.code == err::Code::GSF_NO_ROOT_RULE)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::AST)
            qb_assert(res.errors[0].message() == "Missing root rule, mark one with [brackets]")
            delete syntax;
        })
    })
})
