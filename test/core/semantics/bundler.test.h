#pragma once

/*
    What the bundling of a semantics is: the ast of a gsf is written as the code of one,
    compiled against nothing but the bundled header, and built out of a cst a test writes.
    As on the syntax side, one gsf of each shape is enough: the schema itself is tested by
    the semantics tests, and what is tested here is that a parser can be written of it.
*/

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../../lib/test.h"
#include "core/bundler.h"
#include "core/semantics/bundler.h"
#include "core/semantics/compiler.h"

namespace semantics_bundler_test {

    /** The lines a command prints, and whether it ended well. */
    inline std::string run(const std::string& command, bool& ok) {
        std::string out;
        FILE* pipe = popen((command + " 2>&1").c_str(), "r");
        if (pipe == nullptr) { ok = false; return out; }

        char buf[4096];
        while (fgets(buf, sizeof(buf), pipe) != nullptr) out += buf;
        ok = pclose(pipe) == 0;
        return out;
    }

    /** The header of every parser, written once for all of them. */
    inline bool header_of(std::string& path) {
        static bool written = false;
        static std::string held;
        if (written) { path = held; return true; }

        std::filesystem::create_directories("tmp/bundle");
        std::ofstream header("tmp/bundle/langmaker.h");
        header << bundle::LANGMAKER_HEADER;
        header.close();

        held = "tmp/bundle/langmaker.h";
        path = held;
        written = true;
        return true;
    }

    // A gsf written in C++: the schema a parser is written of

    inline GSF::Selector gsf_sel(const std::vector<GSF::Term>& terms) { return { .terms = terms }; }

    inline GSF::Term gsf_step(const std::string& rule, const uint8_t index = 0) { return { .rule = rule, .index = index }; }

    inline GSF::Transform gsf_text_of(const GSF::Selector& selector) {
        return GSF::Transform{ GSF::TextOfTransform{ .selector = selector } };
    }

    inline GSF::Transform gsf_value_of(const GSF::Selector& selector) {
        return GSF::Transform{ GSF::ValueOfTransform{ .selector = selector } };
    }

    inline GSF::Transform gsf_exists(const GSF::Selector& selector) {
        return GSF::Transform{ GSF::ExistsTransform{ .selector = selector } };
    }

    inline GSF::Transform gsf_node_of(const std::string& rule, const GSF::Selector& selector) {
        return GSF::Transform{ GSF::RuleTransform{ .rule = rule, .cst_ref = GSF::CSTRef{ selector } } };
    }

    inline GSF::Prop gsf_prop_of(
        const std::string& key,
        const std::vector<GSF::Transform>& list,
        const GSF::Prop::Cardinality cardinality = GSF::Prop::SINGLE,
        const bool optional = false
    ) {
        return {
            .key = key,
            .cardinality = cardinality,
            .optional = optional,
            .map_selector = std::nullopt,
            .variant = { .transforms = list }
        };
    }

    inline GSF::Rule gsf_rule_of(const std::string& name, const std::vector<std::pair<std::string, GSF::Prop>>& props) {
        std::unordered_map<std::string, GSF::Prop> held = {};
        for (const auto& it : props) held.emplace(it.first, it.second);
        return { .name = name, .props = held };
    }

    inline GSF::Ruleset gsf_ruleset_of(const std::string& name, const std::vector<GSF::RulesetRule>& rules) {
        return { .name = name, .rules = rules };
    }

    /**
        A document read with the parser of a gsf: the cst of it written by the test, as the
        code which builds it, and the text it was read from.
    */
    struct Document {
        const std::string name;
        const std::string input;
        const std::string cst;
    };

    /** The parser_of of a gsf, written for it and compiled: the ast of it, and a main which builds it. */
    inline const std::string& parser_of(const GSF::Grammar& gsf, const Document& one, bool& ok, std::string& why) {
        static std::string held = {};
        static uint32_t count = 0;

        held.clear();
        std::string header;
        header_of(header);

        const bundle::res_t ast = semantics::write_semantics_parser(one.name.c_str(), semantics::compile(gsf));
        if (!ast.ok || ast.parser == nullptr) {
            ok = false;
            why = "the gsf is not one a parser can be written of";
            delete ast.parser;
            return held;
        }
        const std::string& written = ast.parser->body;

        std::ostringstream base;
        base << "tmp/bundle/semantics" << count++;

        std::ofstream source(base.str() + ".cpp");
        source << written;
        source << "\n#include <fstream>\n#include <iostream>\n";
        source << "static CST::Node node(const char* rule, const uint32_t start, const uint32_t end, const uint8_t term = 0) {\n";
        source << "    CST::Node out;\n";
        source << "    out.kind = CST::Node::Kind::RULE;\n";
        source << "    out.rule = rule;\n";
        source << "    out.term = term;\n";
        source << "    out.start = start;\n";
        source << "    out.end = end;\n";
        source << "    return out;\n";
        source << "}\n";
        source << "static void add(CST::Node& parent, const CST::Node& child) { parent.children.push_back(child); }\n";
        source << "int main() {\n";
        source << one.cst;
        source << "    " << one.name << "::Node* ast = " << one.name << "::parse(root, " << '"' << one.input << '"' << ");\n";
        source << "    if (ast == nullptr) { std::cout << \"null\\n\"; return 0; }\n";
        source << "    std::cout << ast->to_str(" << '"' << one.input << '"' << ");\n";
        source << "    delete ast;\n";
        source << "    return 0;\n";
        source << "}\n";
        source.close();
        delete ast.parser;

        bool compiled = false;
        const std::string output = run("g++ -std=c++20 -Iinclude -Itmp/bundle -o " + base.str() + " " + base.str() + ".cpp", compiled);
        ok = compiled;
        if (!compiled) why = "the parser does not compile:\n" + output;
        else held = base.str();

        return held;
    }

    /** What the ast of a gsf holds, built out of the cst a test writes. */
    inline std::string reading_of(const GSF::Grammar& gsf, const Document& one, bool& ok, std::string& why) {
        const std::string& path = parser_of(gsf, one, ok, why);
        if (!ok) return "";
        return run(path, ok);
    }
}

using namespace semantics_bundler_test;

// What the ast a gsf was written into holds of a document, and what it says of it
#define READS(AST, EXPECTED) \
    { \
        bool read = true; \
        std::string why; \
        const std::string written = reading_of(gsf, one, read, why); \
        qb_assert_or(read == true, std::cout << "      " << why;) \
        qb_assert_or(written == EXPECTED, std::cout << "      written:\n" << written << "      expected:\n" << EXPECTED;) \
    }

qb_suite(semantics_bundler, "semantics > bundler", {

    qb_describe("Header", {

        // the ast of a gsf is a header of its own, which compiles against the bundled one
        qb_test("the header of a gsf is written and compiles", {
            const GSF::Grammar gsf = {
                .root = gsf_rule_of("Root", { { "node", gsf_prop_of("node", { gsf_node_of("Word", gsf_sel({ gsf_step("word") })) }) } }),
                .rules = { gsf_rule_of("Word", { { "text", gsf_prop_of("text", { gsf_text_of(gsf_sel({ gsf_step("letter") })) }) } }) }
            };

            std::string header;
            header_of(header);

            const bundle::res_t res = semantics::write_semantics_parser("test", semantics::compile(gsf));
            qb_assert(res.ok == true)
            qb_assert(res.parser != nullptr)
            const std::string& written = res.parser->body;

            qb_assert(written.find("namespace test") != std::string::npos)

            // a struct for each rule, forward declared before any of them is defined
            qb_assert(written.find("struct Root;") != std::string::npos)
            qb_assert(written.find("struct Word;") != std::string::npos)
            qb_assert(written.find("struct Root;") < written.find("struct Root : Node"))

            // the props of a rule are the members of its struct
            qb_assert(written.find("Word* node = {};") != std::string::npos)
            qb_assert(written.find("AST::Data text = {};") != std::string::npos)

            // and the parse of the document
            qb_assert(written.find("inline Root* parse(const CST::Node& cst") != std::string::npos)

            std::ofstream source("tmp/bundle/semantics_header.cpp");
            source << written;
            source << "int main() { return 0; }\n";
            source.close();

            bool compiled = false;
            const std::string output = run("g++ -std=c++20 -Wall -Wextra -Iinclude -Itmp/bundle -fsyntax-only tmp/bundle/semantics_header.cpp", compiled);
            qb_assert_or(compiled == true, std::cout << output;)
        })
    })

    qb_describe("Written parser", {

        qb_test("a node is built out of the cst a rule reads", {
            const GSF::Grammar gsf = {
                .root = gsf_rule_of("Root", { { "node", gsf_prop_of("node", { gsf_node_of("Word", gsf_sel({ gsf_step("word") })) }) } }),
                .rules = { gsf_rule_of("Word", { { "text", gsf_prop_of("text", { gsf_text_of(gsf_sel({ gsf_step("letter") })) }) } }) }
            };

            const Document one = {
                .name = "test",
                .input = "abc",
                .cst =
                    "    CST::Node root = node(\"Root\", 0, 3);\n"
                    "    { CST::Node word = node(\"word\", 0, 3); add(word, node(\"letter\", 0, 3)); add(root, word); }\n"
            };

            READS(ast, "Root [0:3]\n node:\n Word [0:3]\n  text: \"abc\"\n")
        })

        qb_test("the values of a node are kept", {
            const GSF::Grammar gsf = {
                .root = gsf_rule_of("Root", {
                    { "size", gsf_prop_of("size", { gsf_value_of(gsf_sel({ gsf_step("num") })) }) },
                    { "has", gsf_prop_of("has", { gsf_exists(gsf_sel({ gsf_step("opt") })) }) }
                })
            };

            const Document one = {
                .name = "test",
                .input = "42x",
                .cst =
                    "    CST::Node root = node(\"Root\", 0, 3);\n"
                    "    add(root, node(\"num\", 0, 2));\n"
                    "    add(root, node(\"opt\", 2, 3));\n"
            };

            // the props of a rule are a map, so their order is not the one they are written in
            bool read = true;
            std::string why;
            const std::string written = reading_of(gsf, one, read, why);
            qb_assert_or(read == true, std::cout << "      " << why;)
            qb_assert(written.find(" size: 42\n") != std::string::npos)
            qb_assert(written.find(" has: true\n") != std::string::npos)
        })

        qb_test("a list prop holds a node for each node it reads", {
            const GSF::Grammar gsf = {
                .root = gsf_rule_of("Root", {
                    { "words", gsf_prop_of("words", { gsf_node_of("Word", gsf_sel({ gsf_step("word") })) }, GSF::Prop::LIST) }
                }),
                .rules = { gsf_rule_of("Word", { { "text", gsf_prop_of("text", { gsf_text_of(gsf_sel({ gsf_step("letter") })) }) } }) }
            };

            const Document one = {
                .name = "test",
                .input = "abcd",
                .cst =
                    "    CST::Node root = node(\"Root\", 0, 4);\n"
                    "    { CST::Node word = node(\"word\", 0, 2); add(word, node(\"letter\", 0, 2)); add(root, word); }\n"
                    "    { CST::Node word = node(\"word\", 2, 4); add(word, node(\"letter\", 2, 4)); add(root, word); }\n"
            };

            READS(ast, "Root [0:4]\n words: 2 nodes\n"
                " Word [0:2]\n  text: \"ab\"\n"
                " Word [2:4]\n  text: \"cd\"\n")
        })

        qb_test("a rule of a ruleset builds the node of the case which reads", {
            const GSF::Grammar gsf = {
                .root = gsf_rule_of("Root", { { "node", gsf_prop_of("node", { gsf_node_of("Shape", gsf_sel({ gsf_step("shape") })) }) } }),
                .rules = {
                    gsf_ruleset_of("Shape", {
                        { .name = "Square", .cst_selector = gsf_sel({}), .selector = gsf_sel({ gsf_step("square") }) },
                        { .name = "Circle", .cst_selector = gsf_sel({ gsf_step("inner") }), .selector = gsf_sel({}) }
                    }),
                    gsf_rule_of("Square", { { "side", gsf_prop_of("side", { gsf_value_of(gsf_sel({ gsf_step("num") })) }) } }),
                    gsf_rule_of("Circle", {})
                }
            };

            const Document one = {
                .name = "test",
                .input = "42",
                .cst =
                    "    CST::Node root = node(\"Root\", 0, 2);\n"
                    "    { CST::Node square = node(\"square\", 0, 2); add(square, node(\"num\", 0, 2));\n"
                    "      CST::Node shape = node(\"shape\", 0, 2); add(shape, square); add(root, shape); }\n"
            };

            READS(ast, "Root [0:2]\n node:\n Square [0:2]\n  side: 42\n")
        })

        qb_test("a prop which reads nothing says so", {
            const GSF::Grammar gsf = {
                .root = gsf_rule_of("Root", { { "node", gsf_prop_of("node", { gsf_node_of("Word", gsf_sel({ gsf_step("word") })) }) } }),
                .rules = { gsf_rule_of("Word", {}) }
            };

            const Document one = {
                .name = "test",
                .input = "",
                .cst = "    CST::Node root = node(\"Root\", 0, 0);\n"
            };

            READS(ast, "Root [0:0]\n node:\nAST_MISSING_PROP: Root.node: no match\n")
        })
    })

    qb_describe("Grammar", {

        // a document is built from the root rule of a gsf, so a gsf without one is refused
        qb_test("a gsf without a root rule is not written", {
            const GSF::Grammar gsf = {
                .rules = { gsf_rule_of("Word", {}) }
            };

            const bundle::res_t res = semantics::write_semantics_parser("test", semantics::compile(gsf));
            qb_assert(res.ok == false)
            qb_assert(res.parser == nullptr)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::Bundle::NO_ROOT_RULE)
            qb_assert(res.errors[0].message() == "The gsf names no root rule, so there is no document to build")
        })
    })
})
