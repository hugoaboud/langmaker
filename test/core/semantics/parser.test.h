#pragma once
#include "test.h"

#include <deque>

#ifndef RUNTIME_MODE
#define RUNTIME_MODE
#endif
#include "core/semantics/parser.h"
#include "core/syntax/tree.h"

using namespace langmaker;

/*
    Every feature of a semantics schema has its test here: a schema is written in C++, a
    cst is written by hand, and the ast the spider builds out of it is checked. No gsf is
    written here, as the parser reads a schema, not a grammar.
*/

namespace semantics_parser_test {

/** The names a term of a selector points at, kept where the schema cannot move them. */
static std::deque<std::string> TERM_NAMES = {};

/** A cst node a test writes: the rule it was read by, its span, and what it holds. */
static CST::Node cst_node(const std::string& rule, const uint32_t start, const uint32_t end, const uint8_t term = 0) {
    CST::Node out;
    out.kind = CST::Node::Kind::RULE;
    out.rule = rule;
    out.term = term;
    out.start = start;
    out.end = end;
    return out;
}

/** A cst node of a group of a rule, which is the n-th term of it. */
static CST::Node cst_group(const uint32_t term, const uint32_t start, const uint32_t end) {
    CST::Node out;
    out.kind = CST::Node::Kind::GROUP;
    out.term = (uint8_t) term;
    out.start = start;
    out.end = end;
    return out;
}

static void add_child(CST::Node& parent, const CST::Node& child) {
    parent.children.push_back(child);
}

/**
    A schema written by a test: the tables of it, the names they point at, and the rule
    a document is built from. A selector, a shaper and the props of a rule are ranges of
    the one list of each, so a test builds them in the order a gsf would.
*/
struct SemanticsSchema {

    std::deque<std::string> texts = {};
    std::vector<const char*> names = {};
    std::vector<semantics::Term> terms = {};
    std::vector<semantics::Transform> transforms = {};
    std::vector<semantics::Prop> props = {};
    std::vector<semantics::Rule> rules = {};
    std::vector<semantics::Case> cases = {};
    std::vector<semantics::Ruleset> rulesets = {};
    std::vector<semantics::Shape> shapes = {};

    /** The place of the rule a document is built from, in the list of rules. */
    uint32_t root = 0;

    const char* hold(const std::string& text) {
        texts.push_back(text);
        return texts.back().c_str();
    }

    // Selectors

    uint32_t selector(const std::vector<semantics::Term>& steps) {
        const uint32_t from = (uint32_t) terms.size();
        for (const auto& it : steps) terms.push_back(it);
        return from;
    }

    /** The alternatives of a selector, and where they start in the list of the terms. */
    uint32_t alternatives(const std::vector<std::vector<semantics::Term>>& held) {
        const uint32_t from = (uint32_t) terms.size();

        bool first = true;
        for (const auto& one : held) {
            if (!first) terms.push_back({ .kind = semantics::Term::ALTERNATIVE });
            first = false;
            selector(one);
        }

        return from;
    }

    // Transforms

    /** A transform which reads the alternatives written since `from`. */
    semantics::Transform read_any(const semantics::Transform::Kind kind, const uint32_t from) {
        semantics::Transform out;
        out.kind = kind;
        out.from = from;
        out.to = (uint32_t) terms.size();
        return out;
    }

    semantics::Transform read(const semantics::Transform::Kind kind, const std::vector<semantics::Term>& steps) {
        semantics::Transform out;
        out.kind = kind;
        out.from = selector(steps);
        out.to = (uint32_t) terms.size();
        return out;
    }

    /** A transform which builds the node of a rule, or of a ruleset, out of a selector. */
    semantics::Transform build(const std::string& name, const std::vector<semantics::Term>& steps) {
        semantics::Transform out;
        out.kind = semantics::Transform::RULE;
        out.from = selector(steps);
        out.to = (uint32_t) terms.size();
        out.name_from = (uint32_t) names.size();
        names.push_back(hold(name));
        out.name_to = (uint32_t) names.size();
        return out;
    }

    /** An enum: the branches are the props of a shaper, and the one which reads wins. */
    semantics::Transform enumerated(const std::vector<semantics::Shape>& branches) {
        semantics::Transform out;
        out.kind = semantics::Transform::ENUM;
        out.from = (uint32_t) shapes.size();
        for (const auto& it : branches) shapes.push_back(it);
        out.to = (uint32_t) shapes.size();
        out.nested = true;
        return out;
    }

    /** A prop of a shaper: the name it gives what it reads, and the selector which reads it. */
    semantics::Shape shaped(const std::string& key, const std::vector<semantics::Term>& steps) {
        semantics::Shape out;
        out.key = hold(key);
        out.from = selector(steps);
        out.to = (uint32_t) terms.size();
        return out;
    }

    // Props and rules

    /** A prop of a rule: what fills it, how many times it may, and the key of a map entry. */
    semantics::Prop prop(
        const char* key,
        const std::vector<semantics::Transform>& list,
        const semantics::Prop::Cardinality cardinality = semantics::Prop::SINGLE,
        const bool optional = false,
        const std::vector<semantics::Term>& keys = {}
    ) {
        semantics::Prop out;
        out.key = hold(key);
        out.cardinality = cardinality;
        out.optional = optional;

        if (keys.size() > 0) {
            out.key_from = selector(keys);
            out.key_to = (uint32_t) terms.size();
        }

        out.from = (uint32_t) transforms.size();
        for (const auto& it : list) transforms.push_back(it);
        out.to = (uint32_t) transforms.size();
        return out;
    }

    /** A rule holding the props given, and its place in the list of rules. */
    uint32_t rule(const char* name, const std::vector<semantics::Prop>& list) {
        const uint32_t from = (uint32_t) props.size();
        for (const auto& it : list) props.push_back(it);
        rules.push_back({ .name = hold(name), .from = from, .to = (uint32_t) props.size() });
        return (uint32_t) rules.size() - 1;
    }

    /** A case of a ruleset: the rule it builds, and the cst node it reads it from. */
    semantics::Case case_of(const std::string& name, const std::vector<semantics::Term>& cst_steps, const std::vector<semantics::Term>& steps) {
        semantics::Case out = {};
        out.name = hold(name);
        out.cst_from = selector(cst_steps);
        out.cst_to = (uint32_t) terms.size();
        out.from = selector(steps);
        out.to = (uint32_t) terms.size();
        return out;
    }

    void ruleset(const char* name, const std::vector<semantics::Case>& list) {
        const uint32_t from = (uint32_t) cases.size();
        for (const auto& it : list) cases.push_back(it);
        rulesets.push_back({ .name = hold(name), .from = from, .to = (uint32_t) cases.size() });
    }

    /** The tables, as the parser reads them: the schema holds them, they are not copied. */
    semantics::Grammar grammar() {
        return {
            .terms = terms.data(),
            .transforms = transforms.data(),
            .props = props.data(),
            .rules = rules.data(),
            .cases = cases.data(),
            .rulesets = rulesets.data(),
            .shapes = shapes.data(),
            .names = names.data(),
            .rule_count = (uint32_t) rules.size(),
            .ruleset_count = (uint32_t) rulesets.size(),
            .root = &rules[root]
        };
    }
};

// A selector step: a rule, its occurrence, the index of a term, or the parent node
static semantics::Term by_rule(const std::string& rule, const uint16_t index = 0) {
    TERM_NAMES.push_back(rule);

    semantics::Term out;
    out.kind = semantics::Term::RULE;
    out.rule = TERM_NAMES.back().c_str();
    out.index = index;
    return out;
}

/** The group of the n-th term of a rule, which a gsf writes `rule_3`. */
static semantics::Term by_group(const std::string& rule, const uint16_t term) {
    semantics::Term out = by_rule(rule);
    out.index = term;
    out.group = true;
    return out;
}

static semantics::Term by_index(const uint16_t index) {
    semantics::Term out;
    out.kind = semantics::Term::INDEX;
    out.index = index;
    return out;
}

static semantics::Term by_parent() {
    semantics::Term out;
    out.kind = semantics::Term::PARENT;
    return out;
}

/** `$`: the node it is read from, which a selector of an alternative reads. */
static semantics::Term by_self() {
    semantics::Term out;
    out.kind = semantics::Term::SELF;
    return out;
}

}

using namespace semantics_parser_test;

// A prop of the ast by the name the gsf gives it: a node, a list, a map, or a value
#define AST_PROP(NODE, KEY) \
    qb_assert((NODE) != nullptr) \
    const AST::Prop* prop = (NODE)->at(KEY); \
    qb_assert(prop != nullptr);

#define PROP_KIND(PROP, KIND) qb_assert((PROP)->kind == AST::Prop::KIND)

#define PROP_TEXT(PROP, FILE, TEXT) \
    PROP_KIND(PROP, DATA) \
    qb_assert((PROP)->value.data.kind == AST::Data::STRING) \
    qb_assert((PROP)->value.data.text(FILE) == TEXT)

#define PROP_NUMBER(PROP, VALUE) \
    PROP_KIND(PROP, DATA) \
    qb_assert((PROP)->value.data.kind == AST::Data::NUMBER) \
    qb_assert((PROP)->value.data.value.number == VALUE)

#define PROP_FLAG(PROP, VALUE) \
    PROP_KIND(PROP, DATA) \
    qb_assert((PROP)->value.data.kind == AST::Data::BOOLEAN) \
    qb_assert((PROP)->value.data.value.boolean == VALUE)

#define NODE_SPAN(NODE, START, END) \
    qb_assert((NODE)->start == START) \
    qb_assert((NODE)->end == END)

qb_suite(semantics_parser, "semantics > parser", {

    qb_describe("Values", {

        qb_test("a text_of prop reads the text of a node", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("text", { schema.read(semantics::Transform::TEXT_OF, { by_rule("word") }) })
            });

            CST::Node tree = cst_node("Root", 0, 3);
            add_child(tree, cst_node("word", 0, 3));

            const std::string input = "abc";
            const auto res = semantics::parse(schema.grammar(), tree, input);
            qb_assert(res.ok == true)
            qb_assert(res.ast != nullptr)
            qb_assert(res.ast->kind == 0)

            AST_PROP(res.ast, "text")
            PROP_TEXT(prop, input, "abc")
            qb_assert(prop->value.data.start == 0)
            qb_assert(prop->value.data.end == 3)
            delete res.ast;
        })

        qb_test("a value_of prop reads the number of a node", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("size", { schema.read(semantics::Transform::VALUE_OF, { by_rule("num") }) })
            });

            CST::Node tree = cst_node("Root", 0, 2);
            add_child(tree, cst_node("num", 0, 2));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "42");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "size")
            PROP_NUMBER(prop, 42)
            delete res.ast;
        })

        qb_test("an exists prop reads whether a node is there", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("has", { schema.read(semantics::Transform::EXISTS, { by_rule("opt") }) })
            });

            const semantics::Grammar grammar = schema.grammar();

            CST::Node with = cst_node("Root", 0, 1);
            add_child(with, cst_node("opt", 0, 1));
            const auto yes = semantics::parse(grammar, with, "a");
            qb_assert(yes.ok == true)
            {
                AST_PROP(yes.ast, "has")
                PROP_FLAG(prop, true)
            }
            delete yes.ast;

            const CST::Node without = cst_node("Root", 0, 0);
            const auto no = semantics::parse(grammar, without, "");
            qb_assert(no.ok == true)
            {
                AST_PROP(no.ast, "has")
                PROP_FLAG(prop, false)
            }
            delete no.ast;
        })

        qb_test("an enum prop names the branch which reads", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("kind", { schema.enumerated({
                    schema.shaped("square", { by_rule("square") }),
                    schema.shaped("circle", { by_rule("circle") })
                }) })
            });

            CST::Node tree = cst_node("Root", 0, 1);
            add_child(tree, cst_node("circle", 0, 1));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "c");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "kind")
            PROP_KIND(prop, DATA)
            qb_assert(std::string(prop->value.data.value.string) == "circle")
            delete res.ast;
        })

        qb_test("a reference prop reads the text it is written with, and the rule it names", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("first", { schema.read(semantics::Transform::REF, { by_rule("ref") }) })
            });

            CST::Node tree = cst_node("Root", 0, 2);
            add_child(tree, cst_node("ref", 0, 2));

            const std::string input = "12";
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, input);
            qb_assert(res.ok == true)

            // a reference says the text it is written with, and the path of the rule it names,
            // which the tables of the language hold: a table written by hand names none
            AST_PROP(res.ast, "first")
            PROP_KIND(prop, DATA)
            qb_assert(prop->value.data.kind == AST::Data::REF)
            qb_assert(prop->value.data.text(input) == "12")
            qb_assert(prop->value.data.path().empty())
            delete res.ast;
        })
    })

    qb_describe("Nodes", {

        qb_test("a rule prop builds the node of a rule", {
            SemanticsSchema schema;
            const uint32_t word = schema.rule("Word", {
                schema.prop("text", { schema.read(semantics::Transform::TEXT_OF, { by_rule("letter") }) })
            });
            schema.root = schema.rule("Root", {
                schema.prop("node", { schema.build("Word", { by_rule("word") }) })
            });

            CST::Node tree = cst_node("Root", 0, 3);
            CST::Node word_node = cst_node("word", 0, 3);
            add_child(word_node, cst_node("letter", 0, 3));
            add_child(tree, word_node);

            const std::string input = "abc";
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, input);
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "node")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == word)
            NODE_SPAN(prop->value.node, 0, 3)

            // the prop holds the node the rule built out of the node of the cst
            const AST::Prop* text = prop->value.node->at("text");
            qb_assert(text != nullptr)
            PROP_TEXT(text, input, "abc")
            delete res.ast;
        })

        qb_test("a list prop builds the node of each node it reads", {
            SemanticsSchema schema;
            const uint32_t word = schema.rule("Word", {});
            schema.root = schema.rule("Root", {
                schema.prop("words", { schema.build("Word", { by_rule("word") }) }, semantics::Prop::LIST)
            });

            CST::Node tree = cst_node("Root", 0, 4);
            add_child(tree, cst_node("word", 0, 2));
            add_child(tree, cst_node("word", 2, 4));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "ab cd ");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "words")
            PROP_KIND(prop, VECTOR)
            qb_assert(prop->value.vector.size() == 2)
            qb_assert(prop->value.vector[0].kind == word)
            NODE_SPAN(&prop->value.vector[0], 0, 2)
            NODE_SPAN(&prop->value.vector[1], 2, 4)
            delete res.ast;
        })

        qb_test("a map prop keys each node by what a selector reads", {
            SemanticsSchema schema;
            const uint32_t entry = schema.rule("Entry", {});
            schema.root = schema.rule("Root", {
                schema.prop(
                    "entries",
                    { schema.build("Entry", { by_rule("entry") }) },
                    semantics::Prop::MAP,
                    false,
                    { by_rule("key") }
                )
            });

            CST::Node tree = cst_node("Root", 0, 6);
            CST::Node first = cst_node("entry", 0, 3);
            add_child(first, cst_node("key", 0, 1));
            add_child(tree, first);
            CST::Node second = cst_node("entry", 3, 6);
            add_child(second, cst_node("key", 3, 4));
            add_child(tree, second);

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "ab cd ");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "entries")
            PROP_KIND(prop, MAP)
            qb_assert(prop->value.map.size() == 2)
            qb_assert(prop->value.map.count("a") == 1)
            qb_assert(prop->value.map.count("c") == 1)
            qb_assert(prop->value.map.at("c").kind == entry)
            delete res.ast;
        })

        qb_test("a rule of a ruleset builds the node of the case which reads", {
            SemanticsSchema schema;
            const uint32_t square = schema.rule("Square", {});
            schema.rule("Circle", {});
            schema.ruleset("Shape", {
                schema.case_of("Square", {}, { by_rule("square") }),
                schema.case_of("Circle", { by_rule("inner") }, {})
            });
            schema.root = schema.rule("Root", {
                schema.prop("node", { schema.build("Shape", { by_rule("shape") }) })
            });

            CST::Node tree = cst_node("Root", 0, 2);
            CST::Node shape = cst_node("shape", 0, 2);
            add_child(shape, cst_node("square", 0, 2));
            add_child(tree, shape);

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "ab");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "node")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == square)
            delete res.ast;
        })
    })

    qb_describe("Selectors", {

        qb_test("a selector reads the index of a term", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("second", { schema.read(semantics::Transform::TEXT_OF, { by_index(1) }) })
            });

            CST::Node tree = cst_node("Root", 0, 2);
            add_child(tree, cst_node("one", 0, 1, 0));
            add_child(tree, cst_node("two", 1, 2, 1));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "ab");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "second")
            PROP_TEXT(prop, "ab", "b")
            delete res.ast;
        })

        qb_test("a selector reads one occurrence of a rule", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("last", { schema.read(semantics::Transform::TEXT_OF, { by_rule("word", 1) }) })
            });

            CST::Node tree = cst_node("Root", 0, 4);
            add_child(tree, cst_node("word", 0, 2));
            add_child(tree, cst_node("word", 2, 4));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abcd");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "last")
            PROP_TEXT(prop, "abcd", "cd")
            delete res.ast;
        })

        qb_test("a selector steps to the parent of a node", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("whole", { schema.read(semantics::Transform::TEXT_OF, { by_rule("inner"), by_parent() }) })
            });

            CST::Node tree = cst_node("Root", 0, 4);
            add_child(tree, cst_node("inner", 1, 3));
            CST::link_parents(tree);

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abcd");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "whole")
            PROP_TEXT(prop, "abcd", "abcd")
            delete res.ast;
        })

        qb_test("a selector reads the first of its alternatives which reads something", {
            SemanticsSchema schema;
            const uint32_t held = schema.alternatives({ { by_rule("name") }, { by_rule("id") } });
            schema.root = schema.rule("Root", {
                schema.prop("text", { schema.read_any(semantics::Transform::TEXT_OF, held) })
            });

            const semantics::Grammar grammar = schema.grammar();

            // a node of both rules is read as the first alternative, which is the one written
            CST::Node both = cst_node("Root", 0, 4);
            add_child(both, cst_node("id", 0, 2));
            add_child(both, cst_node("name", 2, 4));

            const auto first = semantics::parse(grammar, both, "abab");
            qb_assert(first.ok == true)
            {
                AST_PROP(first.ast, "text")
                PROP_TEXT(prop, "abab", "ab")
            }
            delete first.ast;

            // a node of the second rule is read as the alternative which reads it, since the
            // first one reads nothing
            CST::Node second = cst_node("Root", 0, 2);
            add_child(second, cst_node("id", 0, 2));

            const auto only = semantics::parse(grammar, second, "ab");
            qb_assert(only.ok == true)
            {
                AST_PROP(only.ast, "text")
                PROP_TEXT(prop, "ab", "ab")
            }
            delete only.ast;
        })

        qb_test("a selector reads the node it is read from, which is no child of it", {
            SemanticsSchema schema;
            const uint32_t held = schema.alternatives({ { by_rule("name") }, { by_self() } });
            schema.root = schema.rule("Root", {
                schema.prop("text", { schema.read_any(semantics::Transform::TEXT_OF, held) })
            });

            // a node which holds no `name` is read as itself, which is what `$` names
            CST::Node tree = cst_node("Root", 0, 4);
            add_child(tree, cst_node("word", 0, 4));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abcd");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "text")
            PROP_TEXT(prop, "abcd", "abcd")
            delete res.ast;
        })

        qb_test("a selector reads the group of a term of a rule", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("group", { schema.read(semantics::Transform::TEXT_OF, { by_rule("word"), by_group("word", 1) }) })
            });

            // word -> the group of its second term -> letter
            CST::Node tree = cst_node("Root", 0, 2);
            CST::Node word = cst_node("word", 0, 2);
            CST::Node group = cst_group(1, 0, 2);
            add_child(group, cst_node("letter", 0, 2));
            add_child(word, group);
            add_child(tree, word);

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "ab");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "group")
            PROP_TEXT(prop, "ab", "ab")
            delete res.ast;
        })
    })

    qb_describe("Errors", {

        qb_test("a prop which reads nothing is an error", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("missing", { schema.read(semantics::Transform::TEXT_OF, { by_rule("absent") }) })
            });

            const CST::Node tree = cst_node("Root", 0, 0);
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "");
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors.front().code == err::AST::MISSING_PROP)
            qb_assert(res.errors.front().message() == "Root.missing: no value reads it")
            delete res.ast;
        })

        qb_test("an optional prop which reads nothing is no error", {
            SemanticsSchema schema;
            schema.root = schema.rule("Root", {
                schema.prop("maybe", { schema.read(semantics::Transform::TEXT_OF, { by_rule("absent") }) }, semantics::Prop::SINGLE, true)
            });

            const CST::Node tree = cst_node("Root", 0, 0);
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "");
            qb_assert(res.ok == true)
            qb_assert(res.ast->at("maybe") == nullptr)
            delete res.ast;
        })

        qb_test("a gsf without a root rule builds no node", {
            SemanticsSchema schema;
            schema.rule("Root", {});

            // the rule of a document is not named, so there is no document to build
            semantics::Grammar grammar = schema.grammar();
            grammar.root = nullptr;

            const CST::Node tree = cst_node("Root", 0, 0);
            const semantics::res_t res = semantics::parse(grammar, tree, "");
            qb_assert(res.ok == false)
            qb_assert(res.ast == nullptr)
        })
    })
})
