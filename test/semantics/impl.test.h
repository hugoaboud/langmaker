#pragma once
#include <memory>
#include <string>
#include <vector>
#include "ast.h"
#include "semantics/impl.h"

/*
    Fixtures
*/

struct DocNode : public ASTNode {
    Text text = {};
    DocNode(const CSTNode& cst, ASTSource& source): ASTNode(source, span_of(cst)) {
        text = { span_of(cst), &source };
    }
    const std::string to_str() const {
        return text;
    }
    const std::string to_json() const {
        return "{\"text\":\"" + json_escape(this->text) + "\"}";
    }
};

enum SampleKind {
    FIRST = 0x0,
    SECOND = 0x1,
    NONE = 0x2
};

static const std::string SAMPLE_INPUT = "cat dog 42";

static const CSTNode make_rule(const std::string& rule, const uint8_t term, const uint32_t start, const uint32_t end, const std::vector<CSTNode>& children = {}) {
    return CSTNode({
        .kind = CSTNode::Kind::RULE,
        .rule = rule,
        .term = term,
        .start = start,
        .end = end,
        .children = children
    });
}

static const CSTNode make_sample() {
    return make_rule("grammar", 0, 0, 10, {
        make_rule("animal", 0, 0, 3),
        make_rule("animal", 0, 4, 7),
        make_rule("number", 2, 8, 10)
    });
}

static const std::string generated_style(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, node, {"animal", 1})
    if (node == nullptr) return "";
    return _SMT_TEXT(*node);
}

qb_suite(test_semantics_impl, "semantics > implementation", {

    qb_describe("Fields", {

        // a field holds the alternatives of its prop, and no room for another
        qb_test("A field holds its own alternatives", {
            struct Holder { int value = 0; };
            using One = smt::Field<int Holder::*, smt::ValueKind, smt::Alt>;
            using Four = smt::Field<int Holder::*, smt::ValueKind, smt::Alt, smt::Alt, smt::Alt, smt::Alt>;
            qb_assert(std::tuple_size_v<decltype(One{}.alts)> == 1)
            qb_assert(std::tuple_size_v<decltype(Four{}.alts)> == 4)
            qb_assert(sizeof(Four) - sizeof(One) == 3 * sizeof(smt::Alt))
        })
    })

    qb_describe("Selectors", {

        qb_test("Term index", {
            const auto cst = make_sample();
            const CSTNode* node = smt::select(cst, {{nullptr, 2}});
            qb_assert(node != nullptr)
            qb_assert(node->text(SAMPLE_INPUT) == "42")
        })

        qb_test("Rule name", {
            const auto cst = make_sample();
            const CSTNode* node = smt::select(cst, {{"animal", 0}});
            qb_assert(node != nullptr)
            qb_assert(node->text(SAMPLE_INPUT) == "cat")
        })

        qb_test("Rule occurrence", {
            const auto cst = make_sample();
            const CSTNode* node = smt::select(cst, {{"animal", 1}});
            qb_assert(node != nullptr)
            qb_assert(node->text(SAMPLE_INPUT) == "dog")
        })

        qb_test("Missing term", {
            const auto cst = make_sample();
            qb_assert(smt::select(cst, {{nullptr, 1}}) == nullptr)
            qb_assert(smt::select(cst, {{nullptr, 3}}) == nullptr)
            qb_assert(smt::select(cst, {{"animal", 2}}) == nullptr)
            qb_assert(smt::select(cst, {{"shape", 0}}) == nullptr)
        })

        qb_test("Parent", {
            const auto cst = make_sample();
            qb_assert(smt::select(cst, {}) == &cst)
        })

        qb_test("Path", {
            const auto cst = make_rule("root", 0, 0, 3, {
                make_rule("group", 0, 0, 3, {
                    make_rule("leaf", 0, 0, 3)
                })
            });
            const CSTNode* node = smt::select(cst, {{"group", 0}, {"leaf", 0}});
            qb_assert(node != nullptr)
            qb_assert(node->text("cat") == "cat")
            qb_assert(smt::select(cst, {{"group", 0}, {"branch", 0}}) == nullptr)
            qb_assert(smt::select(cst, {{"missing", 0}, {"leaf", 0}}) == nullptr)
        })

        qb_test("Select all", {
            const auto cst = make_sample();
            const auto nodes = smt::select_all(cst, {{"animal", 0}});
            qb_assert(nodes.size() == 2)
            qb_assert(nodes.front()->text(SAMPLE_INPUT) == "cat")
            qb_assert(nodes.back()->text(SAMPLE_INPUT) == "dog")
        })

        qb_test("Select all, term index", {
            const auto cst = make_sample();
            qb_assert(smt::select_all(cst, {{nullptr, 0}}).size() == 2)
            qb_assert(smt::select_all(cst, {{nullptr, 2}}).size() == 1)
            qb_assert(smt::select_all(cst, {{nullptr, 1}}).size() == 0)
        })

        qb_test("Select all, occurrence", {
            const auto cst = make_sample();
            const auto nodes = smt::select_all(cst, {{"animal", 1}});
            qb_assert(nodes.size() == 1)
            qb_assert(nodes.front()->text(SAMPLE_INPUT) == "dog")
        })

        qb_test("Select all, parent", {
            const auto cst = make_sample();
            qb_assert(smt::select_all(cst, {}).size() == 0)
        })
    })

    qb_describe("Transformers", {

        qb_test("Text of", {
            const auto cst = make_sample();
            qb_assert(smt::text_of(cst, {{"animal", 1}}, SAMPLE_INPUT) == "dog")
            qb_assert(smt::text_of(cst, {}, SAMPLE_INPUT) == SAMPLE_INPUT)
            qb_assert(smt::text_of(cst, {{"animal", 2}}, SAMPLE_INPUT) == "")
        })

        qb_test("Value of", {
            const auto cst = make_sample();
            qb_assert(smt::value_of(cst, {{"number", 0}}, SAMPLE_INPUT) == 42)
            qb_assert(smt::value_of(cst, {{"animal", 0}}, SAMPLE_INPUT) == 0)
            qb_assert(smt::value_of(cst, {{"number", 1}}, SAMPLE_INPUT) == 0)
        })

        qb_test("Exists", {
            const auto cst = make_sample();
            qb_assert(smt::exists(cst, {{"animal", 0}}))
            qb_assert(smt::exists(cst, {{nullptr, 2}}))
            qb_assert(!smt::exists(cst, {{"animal", 2}}))
            qb_assert(!smt::exists(cst, {{"shape", 0}}))
        })

        qb_test("Choice", {
            qb_assert(smt::choice<SampleKind>(make_sample(), {{"first", {{nullptr, 0}}, nullptr, 0}, {"second", {{nullptr, 2}}, nullptr, 0}}) == FIRST)
            qb_assert(smt::choice<SampleKind>(make_sample(), {{"first", {{nullptr, 1}}, nullptr, 0}, {"second", {{nullptr, 2}}, nullptr, 0}}) == SECOND)
            qb_assert(smt::choice<SampleKind>(make_sample(), {{"first", {{nullptr, 1}}, nullptr, 0}, {"second", {{nullptr, 3}}, nullptr, 0}}) == NONE)
        })

        qb_test("Rule", {
            const auto cst = make_sample();
            ASTSource source(SAMPLE_INPUT);
            std::unique_ptr<DocNode> node(smt::rule<DocNode>(cst, {{"animal", 0}}, source));
            qb_assert(node != nullptr)
            qb_assert(node->text.str() == "cat")
            qb_assert(node->span.start == smt::select(cst, {{"animal", 0}})->start)
        })

        qb_test("Rule, missing", {
            const auto cst = make_sample();
            ASTSource source(SAMPLE_INPUT);
            std::unique_ptr<DocNode> node(smt::rule<DocNode>(cst, {{"animal", 2}}, source));
            qb_assert(node == nullptr)
        })
    })

    qb_describe("Shapers", {

        qb_test("Shaper", {
            const auto cst = make_sample();
            const CSTNode shape = smt::shape(cst, {
                {"x", {{"animal", 0}}, nullptr, 0},
                {"y", {{"animal", 1}}, nullptr, 0}
            });
            qb_assert(shape.children.size() == 2)
            qb_assert(shape.children[0].rule == "x")
            qb_assert(shape.children[0].term == 0)
            qb_assert(shape.children[1].rule == "y")
            qb_assert(shape.children[1].term == 1)
            qb_assert(smt::text_of(shape, {{"x", 0}}, SAMPLE_INPUT) == "cat")
            qb_assert(smt::text_of(shape, {{"y", 0}}, SAMPLE_INPUT) == "dog")
        })

        qb_test("Shaper, missing selector", {
            const auto cst = make_sample();
            const CSTNode shape = smt::shape(cst, {
                {"x", {{"animal", 2}}, nullptr, 0},
                {"y", {{"animal", 0}}, nullptr, 0}
            });
            qb_assert(shape.children.size() == 1)
            qb_assert(shape.children.front().rule == "y")
        })

        qb_test("Nested shaper", {
            const auto cst = make_sample();
            static const smt::Prop nested[] = {
                {"inner", {{"animal", 1}}, nullptr, 0}
            };
            const CSTNode shape = smt::shape(cst, {
                {"outer", {}, nested, 1}
            });
            qb_assert(shape.children.size() == 1)
            qb_assert(shape.children.front().rule == "outer")
            qb_assert(shape.children.front().children.size() == 1)
            qb_assert(smt::text_of(shape, {{"outer", 0}, {"inner", 0}}, SAMPLE_INPUT) == "dog")
        })

        qb_test("Shaper keeps text", {
            const auto cst = make_sample();
            const CSTNode shape = smt::shape(cst, {});
            qb_assert(shape.text(SAMPLE_INPUT) == SAMPLE_INPUT)
            qb_assert(shape.children.size() == 0)
        })
    })

    qb_describe("Macros", {

        qb_test("Selector and text", {
            qb_assert(generated_style(make_sample(), SAMPLE_INPUT) == "dog")
            qb_assert(generated_style(make_rule("grammar", 0, 0, 3, { make_rule("animal", 0, 0, 3) }), "cat") == "")
        })
    })
})
