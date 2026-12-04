#pragma once
#include "../../lib/test.h"

#include "core/semantics/compiler.h"

/*
    Every feature of a GSF has its test here: a gsf is written in C++, compiled into the
    tables a parser reads, and the tables are checked.
*/

namespace semantics_compiler_test {

static GSF::CSTRef cst(const GSF::Selector& selector) {
    return GSF::CSTRef{ selector };
}

static GSF::CSTRef cst(const GSF::Shaper& shaper) {
    return GSF::CSTRef{ std::make_shared<GSF::Shaper>(shaper) };
}

static GSF::Selector sel(const std::vector<GSF::Term>& terms) {
    return { .terms = terms };
}

/** A term of a selector: the rule it names, the occurrence of it, or the parent. */
static GSF::Term step(const std::string& rule, const uint8_t index = 0) {
    return { .rule = rule, .index = index };
}

static GSF::Term step(const uint8_t index) {
    return { .rule = "", .index = index };
}

static GSF::Term parent() {
    return { .rule = "", .index = 0, .parent = true };
}

static GSF::Transform text_of(const GSF::Selector& selector) {
    return GSF::Transform{ GSF::TextOfTransform{ .selector = selector } };
}

static GSF::Transform value_of(const GSF::Selector& selector) {
    return GSF::Transform{ GSF::ValueOfTransform{ .selector = selector } };
}

static GSF::Transform exists(const GSF::Selector& selector) {
    return GSF::Transform{ GSF::ExistsTransform{ .selector = selector } };
}

static GSF::Transform choice(const GSF::Shaper& shaper) {
    return GSF::Transform{ GSF::ChoiceTransform{ .shaper = shaper } };
}

static GSF::Transform node_of(const std::string& rule, const GSF::CSTRef& cst_ref) {
    return GSF::Transform{ GSF::RuleTransform{ .rule = rule, .cst_ref = cst_ref } };
}

static GSF::Transform ref(const std::vector<std::string>& path, const GSF::Selector& selector) {
    return GSF::Transform{ GSF::RefTransform{ .path = path, .selector = selector } };
}

static GSF::Variant variant(const std::vector<GSF::Transform>& transforms) {
    return { .transforms = transforms };
}

/** A prop of a rule: its key, what fills it, and how many times it may. */
static GSF::Prop prop_of(
    const std::string& key,
    const GSF::Variant& value,
    const GSF::Prop::Cardinality cardinality = GSF::Prop::SINGLE,
    const bool optional = false,
    const std::optional<GSF::Selector>& map_selector = std::nullopt
) {
    return {
        .key = key,
        .cardinality = cardinality,
        .optional = optional,
        .map_selector = map_selector,
        .variant = value
    };
}

static GSF::Rule rule_of(const std::string& name, const std::vector<std::pair<std::string, GSF::Prop>>& props) {
    std::unordered_map<std::string, GSF::Prop> held = {};
    for (const auto& it : props) held.emplace(it.first, it.second);
    return { .name = name, .props = held };
}

static GSF::RulesetRule ruleset_rule_of(const std::string& name, const GSF::Selector& cst_selector, const GSF::Selector& selector) {
    return { .name = name, .cst_selector = cst_selector, .selector = selector };
}

static GSF::Ruleset ruleset_of(const std::string& name, const std::vector<GSF::RulesetRule>& rules) {
    return { .name = name, .rules = rules };
}

}

using namespace semantics_compiler_test;

// The prop of a rule of a compiled gsf, by the name the gsf gives it
#define PROP_OF(GRAMMAR, RULE, KEY) \
    qb_assert((RULE) != nullptr) \
    const semantics::Prop* prop = nullptr; \
    for (uint32_t at = (RULE)->from; at < (RULE)->to; at++) { \
        if (std::string((GRAMMAR).props[at].key) == KEY) prop = &(GRAMMAR).props[at]; \
    } \
    qb_assert(prop != nullptr);


#define PROP_IS(PROP, CARDINALITY, OPTIONAL) \
    qb_assert((PROP)->cardinality == semantics::Prop::CARDINALITY) \
    qb_assert((PROP)->optional == OPTIONAL)

// The n-th transform of a prop, and the n-th term of the selector it reads
#define TRANSFORM_OF(PROP, NTH) \
    qb_assert((PROP)->to - (PROP)->from > (NTH)) \
    const semantics::Transform& transform = grammar.transforms[(PROP)->from + (NTH)];


#define TRANSFORM_IS(TRANSFORM, KIND) qb_assert((TRANSFORM).kind == semantics::Transform::KIND)

#define TERM_OF(TRANSFORM, NTH) \
    qb_assert((TRANSFORM).to - (TRANSFORM).from > (NTH)) \
    const semantics::Term& term = grammar.terms[(TRANSFORM).from + (NTH)];


#define STEP_IS(TERM, KIND) qb_assert((TERM).kind == semantics::Term::KIND)

#define TERM_NAMES(TERM, NAME, INDEX) \
    qb_assert(std::string((TERM).rule) == NAME) \
    qb_assert((TERM).index == INDEX)

qb_suite(semantics_compiler, "semantics > compiler", {

    qb_describe("Transforms", {

        qb_test("a text_of transform", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", { { "text", prop_of("text", variant({ text_of(sel({ step("word") })) })) } })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;
            qb_assert(grammar.root != nullptr)
            qb_assert(grammar.rule_count == 1)

            PROP_OF(grammar, grammar.root, "text")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, TEXT_OF)
            TERM_OF(transform, 0)
            STEP_IS(term, RULE)
            TERM_NAMES(term, "word", 0)
        })

        qb_test("a value_of transform", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", { { "size", prop_of("size", variant({ value_of(sel({ step((uint8_t) 2) })) })) } })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "size")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, VALUE_OF)
            TERM_OF(transform, 0)
            STEP_IS(term, INDEX)
            qb_assert(term.index == 2)
        })

        qb_test("an exists transform", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", { { "has", prop_of("has", variant({ exists(sel({ step("opt") })) })) } })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "has")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, EXISTS)
            TERM_OF(transform, 0)
            TERM_NAMES(term, "opt", 0)
        })

        qb_test("a choice transform", {
            const GSF::Shaper shaper = {
                .props = {
                    { "one", cst(sel({ step("a") })) },
                    { "two", cst(sel({ step("b") })) }
                }
            };

            GSF::Grammar gsf = {
                .root = rule_of("Root", { { "kind", prop_of("kind", variant({ choice(shaper) })) } })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "kind")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, CHOICE)
            // the branches of the choice are the props of a shaper
            qb_assert(transform.nested == true)
            qb_assert(transform.to - transform.from == 2)
            qb_assert(std::string(grammar.shapes[transform.from].key) == "one")
            qb_assert(std::string(grammar.shapes[transform.from + 1].key) == "two")
        })

        qb_test("a rule transform", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", { { "node", prop_of("node", variant({ node_of("Word", cst(sel({ step("word") }))) })) } }),
                .rules = { rule_of("Word", { { "text", prop_of("text", variant({ text_of(sel({ step("letter") })) })) } }) }
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "node")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, RULE)
            // the rule it builds is named by the gsf
            qb_assert(std::string(grammar.names[transform.name_from]) == "Word")
            TERM_OF(transform, 0)
            TERM_NAMES(term, "word", 0)
        })

        qb_test("a reference transform", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "first", prop_of("first", variant({ ref({ "Word", "text" }, sel({ step((uint8_t) 1) })) })) }
                })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "first")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, REF)
            // the path of the reference: the rule, then the props which lead to the text
            qb_assert(transform.name_to - transform.name_from == 2)
            qb_assert(std::string(grammar.names[transform.name_from]) == "Word")
            qb_assert(std::string(grammar.names[transform.name_from + 1]) == "text")
        })

        qb_test("a prop read by the first of its transforms", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "value", prop_of("value", variant({ text_of(sel({ step("a") })), value_of(sel({ step("b") })) })) }
                })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "value")
            qb_assert(prop->to - prop->from == 2)
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, TEXT_OF)
            qb_assert(grammar.transforms[prop->from + 1].kind == semantics::Transform::VALUE_OF)
        })
    })

    qb_describe("Props", {

        qb_test("a single prop", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", { { "text", prop_of("text", variant({ text_of(sel({ step("word") })) })) } })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "text")
            PROP_IS(prop, SINGLE, false)
            qb_assert(prop->key_to == prop->key_from)
        })

        qb_test("a list prop", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "words", prop_of("words", variant({ text_of(sel({ step("word") })) }), GSF::Prop::LIST) }
                })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "words")
            PROP_IS(prop, LIST, false)
        })

        qb_test("a map prop", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "entries", prop_of(
                        "entries",
                        variant({ node_of("Entry", cst(sel({ step("entry") }))) }),
                        GSF::Prop::MAP,
                        false,
                        sel({ step("key") })
                    ) }
                }),
                .rules = { rule_of("Entry", {}) }
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "entries")
            PROP_IS(prop, MAP, false)
            // the key of each entry is read by a selector of its own
            qb_assert(prop->key_to - prop->key_from == 1)
            const semantics::Term& key = grammar.terms[prop->key_from];
            STEP_IS(key, RULE)
            TERM_NAMES(key, "key", 0)
        })

        qb_test("an optional prop", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "maybe", prop_of("maybe", variant({ text_of(sel({ step("word") })) }), GSF::Prop::SINGLE, true) }
                })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "maybe")
            PROP_IS(prop, SINGLE, true)
        })
    })

    qb_describe("Selectors", {

        qb_test("a path of terms", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "deep", prop_of("deep", variant({ text_of(sel({ step("a"), step("b", 2), parent() })) })) }
                })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "deep")
            TRANSFORM_OF(prop, 0)
            qb_assert(transform.to - transform.from == 3)

            TERM_OF(transform, 0)
            TERM_NAMES(term, "a", 0)
            // a term with an index reads that occurrence of the rule, and only that one
            TERM_NAMES(grammar.terms[transform.from + 1], "b", 2)
            // `^` steps to the parent of the node it is read from
            STEP_IS(grammar.terms[transform.from + 2], PARENT)
        })

        qb_test("a group of a rule", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "inside", prop_of("inside", variant({ text_of(sel({ step("word_3") })) })) }
                })
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "inside")
            TRANSFORM_OF(prop, 0)
            TERM_OF(transform, 0)
            STEP_IS(term, RULE)
            // `word_3` is the group of the fourth term of the rule `word`
            TERM_NAMES(term, "word", 3)
            qb_assert(term.group == true)
        })
    })

    qb_describe("Rules", {

        qb_test("the root rule of a gsf", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", { { "text", prop_of("text", variant({ text_of(sel({ step("word") })) })) } }),
                .rules = { rule_of("Other", {}) }
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            qb_assert(grammar.root != nullptr)
            qb_assert(std::string(grammar.root->name) == "Root")
            qb_assert(grammar.rule_count == 2)
            qb_assert(grammar.find_rule("Root") == grammar.root)
            qb_assert(grammar.find_rule("Other") != nullptr)
            qb_assert(grammar.find_rule("Missing") == nullptr)
        })

        qb_test("a rule without props", {
            GSF::Grammar gsf = {
                .rules = { rule_of("Empty", {}) }
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            qb_assert(grammar.root == nullptr)
            const semantics::Rule* rule = grammar.find_rule("Empty");
            qb_assert(rule != nullptr)
            qb_assert(rule->from == rule->to)
        })

        qb_test("a ruleset", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {
                    { "node", prop_of("node", variant({ node_of("Shape", cst(sel({ step("shape") }))) })) }
                }),
                .rules = {
                    ruleset_of("Shape", {
                        ruleset_rule_of("Square", sel({}), sel({ step("square") })),
                        ruleset_rule_of("Circle", sel({ step("inner") }), sel({ step("circle") }))
                    }),
                    rule_of("Square", {}),
                    rule_of("Circle", {})
                }
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;

            qb_assert(grammar.ruleset_count == 1)
            const semantics::Ruleset* ruleset = grammar.find_ruleset("Shape");
            qb_assert(ruleset != nullptr)
            qb_assert(ruleset->to - ruleset->from == 2)

            // a case names the rule it builds, and reads it from a node of the cst
            const semantics::Case& first = grammar.cases[ruleset->from];
            qb_assert(std::string(first.name) == "Square")
            qb_assert(first.cst_to == first.cst_from)
            qb_assert(first.to - first.from == 1)

            const semantics::Case& second = grammar.cases[ruleset->from + 1];
            qb_assert(std::string(second.name) == "Circle")
            qb_assert(second.cst_to - second.cst_from == 1)
            qb_assert(std::string(grammar.terms[second.cst_from].rule) == "inner")
        })
    })

    qb_describe("Indexes", {

        qb_test("a rule says the kind of the nodes it builds", {
            GSF::Grammar gsf = {
                .root = rule_of("Root", {}),
                .rules = { rule_of("A", {}), rule_of("B", {}) }
            };

            auto compiled = semantics::compile(gsf);
            const semantics::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 3)

            // the rules are kept in the order the gsf declares them, the root last
            qb_assert(std::string(grammar.rules[0].name) == "A")
            qb_assert(std::string(grammar.rules[1].name) == "B")
            qb_assert(std::string(grammar.rules[2].name) == "Root")
            qb_assert(grammar.root == &grammar.rules[2])
        })
    })
})
