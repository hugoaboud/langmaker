#pragma once
#include "../lib/test.h"
#include "cst.h"
#include "semantics/parser.h"

qb_suite(test_semantics_parser, "semantics > parser", {

    qb_describe("Parse", {
    
        qb_test("Incomplete rule, must fail", {
            std::string input = "Box\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 1)
        })

        qb_test("Rule without prop, must fail", {
            std::string input = "Box:\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 1)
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
            std::string input = "Shape<Square, Circle>\n";
            auto root = semantics::parse(input);
            // std::cout << root.to_str(input) << std::endl;
            qb_assert(root.errors.size() == 0)
        })
    })

    // qb_describe("Build", {
    
    //     qb_test("Sample parser", {
    //         std::string input = "[Zoo]:\n animals[] = Animal(animal)\n Animal:\n type = text_of()";
    //         auto res = semantics::build(input);
    //         qb_assert(res.code == semantics::res_t::Code::OK)
    //         // std::cout << res.schema->to_str() << std::endl;
    //         delete res.schema;
    //     })
   
    // })
})