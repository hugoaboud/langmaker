#pragma once
#include "test.h"

#include <deque>

#ifndef RUNTIME_MODE
#define RUNTIME_MODE
#endif
#include "core/semantics/parser.h"
#include "core/semantics/checker.h"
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

/** Where the nodes a test builds are kept: the nodes below a node are a range of the store
    of a tree, so a test reads the nodes it builds into one of them. */
static CST::Store TEST_STORE = {};

/** A cst node a test writes: the rule it was read by, its span, and what it holds. */
static CST::Node cst_node(const std::string& rule, const uint32_t start, const uint32_t end, const uint8_t term = 0) {
    // a node holds where the name of the rule is, and no text of its own: a name a test
    // writes is kept where it is written
    TERM_NAMES.push_back(rule);
    CST::Node out;
    out.kind = CST::Node::Kind::RULE;
    out.rule = TERM_NAMES.back().c_str();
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
    // the nodes a node holds are a range of the store, so a node a test adds to a node reads
    // the ones it holds into the store again, and the ones it held before are no part of a
    // tree any more
    CST::Node* kids = TEST_STORE.nodes(parent.children.count + 1);
    for (uint32_t at = 0; at < parent.children.count; at++) kids[at] = parent.children[at];
    kids[parent.children.count] = child;
    parent.children = { kids, parent.children.count + 1 };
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
    std::vector<semantics::AstTerm> ast_terms = {};
    std::vector<semantics::AstCondition> conditions = {};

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

    /** A reference: what its expression resolves to, and the cst it reads the text of. */
    semantics::Transform references(const std::string& expression, const std::vector<semantics::Term>& steps, const std::vector<semantics::AstCondition>& list) {
        semantics::Transform out;
        out.kind = semantics::Transform::REF;
        out.from = selector(steps);
        out.to = (uint32_t) terms.size();
        out.name_from = (uint32_t) names.size();
        names.push_back(hold(expression));
        out.name_to = (uint32_t) names.size();
        out.expr_from = (uint32_t) conditions.size();
        for (const auto& it : list) conditions.push_back(it);
        out.expr_to = (uint32_t) conditions.size();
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

    /** A transform which builds the node of a rule out of the alternatives written since `from`. */
    semantics::Transform build_any(const std::string& name, const uint32_t from) {
        semantics::Transform out = build(name, {});
        out.from = from;
        out.to = (uint32_t) terms.size();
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

    // The ast expressions of a semantic ruleset

    /** A comparison of an ast expression: what its path reads, and what it is compared to. */
    semantics::AstCondition compares(
        const std::vector<semantics::AstTerm>& path,
        const semantics::AstCondition::Right right,
        const std::string& value,
        const semantics::AstCondition::Op op = semantics::AstCondition::EQ
    ) {
        semantics::AstCondition out = {};
        out.kind = semantics::AstCondition::TEST;
        out.op = op;
        out.right = right;
        out.value = hold(value);

        out.from = (uint32_t) ast_terms.size();
        for (const auto& it : path) ast_terms.push_back(it);
        out.to = (uint32_t) ast_terms.size();
        return out;
    }

    /** A comparison of a path to a rule of the ast. */
    semantics::AstCondition compares_rule(const std::vector<semantics::AstTerm>& path, const std::string& rule) {
        return compares(path, semantics::AstCondition::RULE, rule);
    }

    /** A comparison of a path to a text, which a prop of a node holds. */
    semantics::AstCondition compares_text(const std::vector<semantics::AstTerm>& path, const std::string& text) {
        return compares(path, semantics::AstCondition::TEXT, text);
    }

    /** A path which has no comparison: it holds when it reads anything at all. */
    semantics::AstCondition path_exists(const std::vector<semantics::AstTerm>& path) {
        semantics::AstCondition out = {};
        out.kind = semantics::AstCondition::EXISTS;
        out.from = (uint32_t) ast_terms.size();
        for (const auto& it : path) ast_terms.push_back(it);
        out.to = (uint32_t) ast_terms.size();
        return out;
    }

    /** The operator of two comparisons. */
    static semantics::AstCondition operator_of(const semantics::AstCondition::Kind kind) {
        return { .kind = kind };
    }

    /** A case of a semantic ruleset: the rule it builds, and the expression which picks it. */
    semantics::Case semantic_case_of(
        const std::string& name,
        const std::vector<semantics::AstCondition>& expression,
        const std::vector<semantics::Term>& cst_steps = {}
    ) {
        semantics::Case out = {};
        out.name = hold(name);
        out.cst_from = selector(cst_steps);
        out.cst_to = (uint32_t) terms.size();
        out.expr_from = (uint32_t) conditions.size();
        for (const auto& it : expression) conditions.push_back(it);
        out.expr_to = (uint32_t) conditions.size();
        return out;
    }

    void ruleset(const char* name, const std::vector<semantics::Case>& list, const bool semantic = false) {
        const uint32_t from = (uint32_t) cases.size();
        for (const auto& it : list) cases.push_back(it);
        rulesets.push_back({ .name = hold(name), .from = from, .to = (uint32_t) cases.size(), .semantic = semantic });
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
            .ast_terms = ast_terms.data(),
            .conditions = conditions.data(),
            .ast_term_count = (uint32_t) ast_terms.size(),
            .condition_count = (uint32_t) conditions.size(),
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

/** `^`: the parent of the node an ast expression is read from. */
static semantics::AstTerm ast_parent() {
    return { .kind = semantics::AstTerm::PARENT };
}

/** `^*`: every parent of the node an ast expression is read from, up to the root of the ast. */
static semantics::AstTerm ast_ancestor() {
    return { .kind = semantics::AstTerm::ANCESTOR };
}

/** `$`: the node an ast expression is read from. */
static semantics::AstTerm ast_self() {
    return { .kind = semantics::AstTerm::SELF };
}

/** A prop of the node an ast expression read last, which holds a node or a text. */
static semantics::AstTerm ast_prop(const std::string& key) {
    TERM_NAMES.push_back(key);

    semantics::AstTerm out;
    out.kind = semantics::AstTerm::PROP;
    out.key = TERM_NAMES.back().c_str();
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
            // the branch is said as the name it is, as the parser written of the gsf says it
            const std::string json = res.ast->to_json("c");
            qb_assert(json.find("\"kind\":\"circle\"") != std::string::npos)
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

        qb_test("a reference is resolved by the ast expression which starts on its rule", {
            SemanticsSchema schema;
            const uint32_t root = schema.rule("Root", {
                schema.prop("first", { schema.references("$ == Root", { by_rule("ref") }, {
                    schema.compares_rule({ ast_self() }, "Root")
                }) })
            });
            schema.root = root;

            CST::Node tree = cst_node("Root", 0, 2);
            add_child(tree, cst_node("ref", 0, 2));

            const semantics::Grammar grammar = schema.grammar();
            const semantics::res_t res = semantics::parse(grammar, tree, "12");
            qb_assert(res.ok == true)
            const semantics::Checked checked = semantics::check(*res.ast, grammar, "12");
            qb_assert(checked.ok == true)
            delete res.ast;
        })

        qb_test("a reference whose ast expression reads nothing is unresolved", {
            SemanticsSchema schema;
            const uint32_t root = schema.rule("Root", {
                schema.prop("first", { schema.references("$ == None", { by_rule("ref") }, {
                    schema.compares_rule({ ast_self() }, "None")
                }) })
            });
            schema.root = root;

            CST::Node tree = cst_node("Root", 0, 2);
            add_child(tree, cst_node("ref", 0, 2));

            const semantics::Grammar grammar = schema.grammar();
            const semantics::res_t res = semantics::parse(grammar, tree, "12");
            qb_assert(res.ok == true)
            const semantics::Checked checked = semantics::check(*res.ast, grammar, "12");
            qb_assert(checked.ok == false)
            qb_assert(checked.errors.size() == 1)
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

        qb_test("a case reads the node its own selector read of the one the ruleset was handed", {
            SemanticsSchema schema;
            const uint32_t leaf = schema.rule("Leaf", {});
            schema.ruleset("Shape", {
                schema.case_of("Leaf", { by_rule("inner") }, { by_rule("square") })
            });
            schema.root = schema.rule("Root", {
                schema.prop("node", { schema.build("Shape", { by_rule("shape") }) })
            });

            // shape -> inner -> square: the case maps `inner` of the shape, and reads
            // `square` of the node it mapped, which the shape does not hold
            CST::Node tree = cst_node("Root", 0, 3);
            CST::Node shape = cst_node("shape", 0, 3);
            CST::Node inner = cst_node("inner", 1, 3);
            add_child(inner, cst_node("square", 2, 3));
            add_child(shape, inner);
            add_child(tree, shape);

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abc");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "node")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == leaf)
            NODE_SPAN(prop->value.node, 2, 3)
            delete res.ast;
        })
    })

    qb_describe("Semantic rulesets", {

        qb_test("a semantic ruleset builds the case whose ast expression holds", {
            SemanticsSchema schema;
            const uint32_t cat = schema.rule("Cat", {
                schema.prop("animal", { schema.build("Animal", { by_rule("animal") }) })
            });
            schema.rule("Dog", {});
            const uint32_t cat_identifier = schema.rule("CatIdentifier", {});
            schema.rule("DogIdentifier", {});
            schema.ruleset("Identifier", {
                schema.semantic_case_of("CatIdentifier", { schema.compares_rule({ ast_parent() }, "Cat") }),
                schema.semantic_case_of("DogIdentifier", { schema.compares_rule({ ast_parent() }, "Dog") })
            }, true);
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = cat;

            // Cat -> animal, so the `Animal` node is built below a `Cat` one
            CST::Node tree = cst_node("Cat", 0, 3);
            add_child(tree, cst_node("animal", 0, 3));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abc");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "animal")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == animal)

            // `^` is the node which called the ruleset, which is the `Cat` one here
            const AST::Prop* name = prop->value.node->at("name");
            qb_assert(name != nullptr)
            PROP_KIND(name, NODE)
            qb_assert(name->value.node->kind == cat_identifier)
            delete res.ast;
        })

        qb_test("a case of a semantic ruleset reads a text a prop of the node holds", {
            SemanticsSchema schema;
            const uint32_t cat_identifier = schema.rule("CatIdentifier", {});
            const uint32_t other_identifier = schema.rule("OtherIdentifier", {});
            schema.ruleset("Identifier", {
                schema.semantic_case_of("CatIdentifier", { schema.compares_text({ ast_prop("text") }, "cat") }),
                schema.semantic_case_of("OtherIdentifier", {
                    schema.compares({ ast_prop("text") }, semantics::AstCondition::TEXT, "cat", semantics::AstCondition::NEQ)
                })
            }, true);
            const uint32_t animal = schema.rule("Animal", {
                // a case reads the props a rule filled before the one the ruleset fills
                schema.prop("text", { schema.read(semantics::Transform::TEXT_OF, { by_rule("word") }) }),
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = animal;

            const semantics::Grammar grammar = schema.grammar();

            CST::Node cat = cst_node("Animal", 0, 3);
            add_child(cat, cst_node("word", 0, 3));

            const semantics::res_t first = semantics::parse(grammar, cat, "cat");
            qb_assert(first.ok == true)
            {
                AST_PROP(first.ast, "name")
                PROP_KIND(prop, NODE)
                qb_assert(prop->value.node->kind == cat_identifier)
            }
            delete first.ast;

            // a text which is not the one of the first case is the one of the second
            CST::Node dog = cst_node("Animal", 0, 3);
            add_child(dog, cst_node("word", 0, 3));

            const semantics::res_t second = semantics::parse(grammar, dog, "dog");
            qb_assert(second.ok == true)
            {
                AST_PROP(second.ast, "name")
                PROP_KIND(prop, NODE)
                qb_assert(prop->value.node->kind == other_identifier)
            }
            delete second.ast;
        })

        qb_test("a path of an ast expression reads any parent of a node", {
            SemanticsSchema schema;
            const uint32_t zoo = schema.rule("Zoo", {
                schema.prop("cat", { schema.build("Cat", { by_rule("cat") }) })
            });
            schema.rule("Cat", {
                schema.prop("animal", { schema.build("Animal", { by_rule("animal") }) })
            });
            const uint32_t deep_identifier = schema.rule("DeepIdentifier", {});
            schema.ruleset("Identifier", {
                schema.semantic_case_of("DeepIdentifier", { schema.compares_rule({ ast_ancestor() }, "Zoo") })
            }, true);
            schema.rule("Animal", {
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = zoo;

            // Zoo -> Cat -> Animal: the ruleset is called on the `Animal` node, which holds
            // no `Zoo` above it but as the parent of its parent
            CST::Node animal = cst_node("animal", 0, 3);
            add_child(animal, cst_node("word", 0, 3));
            CST::Node cat = cst_node("cat", 0, 3);
            add_child(cat, animal);
            CST::Node tree = cst_node("Zoo", 0, 3);
            add_child(tree, cat);

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abc");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "cat")
            PROP_KIND(prop, NODE)
            const AST::Prop* animal_prop = prop->value.node->at("animal");
            qb_assert(animal_prop != nullptr)
            PROP_KIND(animal_prop, NODE)
            const AST::Prop* name = animal_prop->value.node->at("name");
            qb_assert(name != nullptr)
            PROP_KIND(name, NODE)
            qb_assert(name->value.node->kind == deep_identifier)
            delete res.ast;
        })

        qb_test("a path of an ast expression reads the node it is called on", {
            SemanticsSchema schema;
            const uint32_t self_identifier = schema.rule("SelfIdentifier", {});
            schema.ruleset("Identifier", {
                schema.semantic_case_of("SelfIdentifier", { schema.compares_rule({ ast_self() }, "Animal") })
            }, true);
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = animal;

            const CST::Node tree = cst_node("Animal", 0, 0);
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "name")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == self_identifier)
            delete res.ast;
        })

        qb_test("a path of an ast expression reads a parent after a prop", {
            SemanticsSchema schema;
            const uint32_t identifier = schema.rule("Identifier", {});
            schema.rule("Set", {});
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.read(semantics::Transform::TEXT_OF, { by_rule("word") }) }),
                schema.prop("set", { schema.build("Set", { by_rule("set") }) }),
                schema.prop("id", { schema.build("Identifier", {}) })
            });
            schema.ruleset("Choice", {
                schema.semantic_case_of("Identifier", {
                    schema.compares_text({ ast_prop("set"), ast_parent(), ast_prop("name") }, "cat")
                })
            }, true);
            schema.root = animal;

            // Animal -> set -> Set, and the parent of the `Set` node is the `Animal` one
            CST::Node tree = cst_node("Animal", 0, 3);
            add_child(tree, cst_node("word", 0, 3));
            add_child(tree, cst_node("set", 0, 3));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "cat");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "id")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == identifier)
            delete res.ast;
        })

        qb_test("an ast expression of a path holds when the path reads anything", {
            SemanticsSchema schema;
            const uint32_t identifier = schema.rule("Identifier", {});
            schema.rule("Missing", {});
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.read(semantics::Transform::TEXT_OF, { by_rule("word") }) }),
                schema.prop("id", { schema.build("Identifier", {}) })
            });
            schema.ruleset("Choice", {
                schema.semantic_case_of("Missing", { schema.path_exists({ ast_prop("nope") }) }),
                schema.semantic_case_of("Identifier", { schema.compares_rule({ ast_self() }, "Animal") })
            }, true);
            schema.root = animal;

            CST::Node tree = cst_node("Animal", 0, 3);
            add_child(tree, cst_node("word", 0, 3));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "cat");
            qb_assert(res.ok == true)

            // the path `nope` reads no prop of the node, so the case after it is the one built
            AST_PROP(res.ast, "id")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == identifier)
            delete res.ast;
        })

        qb_test("the comparisons of an ast expression are read from left to right", {
            SemanticsSchema schema;
            schema.rule("FirstIdentifier", {});
            const uint32_t second = schema.rule("SecondIdentifier", {});

            // `^ == Zoo or $ == Animal and $ == None`: read from left to right, the two on
            // the left are read first, and the one on the right holds the two of them, so
            // the case holds nothing at all
            schema.ruleset("Identifier", {
                schema.semantic_case_of("FirstIdentifier", {
                    schema.compares_rule({ ast_parent() }, "Zoo"),
                    schema.compares_rule({ ast_self() }, "Animal"),
                    schema.operator_of(semantics::AstCondition::OR),
                    schema.compares_rule({ ast_self() }, "None"),
                    schema.operator_of(semantics::AstCondition::AND)
                }),
                schema.semantic_case_of("SecondIdentifier", { schema.compares_rule({ ast_self() }, "Animal") })
            }, true);
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = animal;

            const CST::Node tree = cst_node("Animal", 0, 0);
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "name")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == second)
            delete res.ast;
        })

        qb_test("the comparisons of an ast expression are grouped by parentheses", {
            SemanticsSchema schema;
            const uint32_t first = schema.rule("FirstIdentifier", {});
            schema.rule("SecondIdentifier", {});

            // `^ == Zoo or ($ == Animal and $ == Animal)`: the group is read where it stands,
            // so the case holds when any of the two of it holds
            schema.ruleset("Identifier", {
                schema.semantic_case_of("FirstIdentifier", {
                    schema.compares_rule({ ast_parent() }, "Zoo"),
                    schema.compares_rule({ ast_self() }, "Animal"),
                    schema.compares_rule({ ast_self() }, "Animal"),
                    schema.operator_of(semantics::AstCondition::AND),
                    schema.operator_of(semantics::AstCondition::OR)
                }),
                schema.semantic_case_of("SecondIdentifier", { schema.compares_rule({ ast_self() }, "Animal") })
            }, true);
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = animal;

            const CST::Node tree = cst_node("Animal", 0, 0);
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "name")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == first)
            delete res.ast;
        })

        qb_test("a case of a semantic ruleset maps the node it builds", {
            SemanticsSchema schema;
            const uint32_t mapped_identifier = schema.rule("MappedIdentifier", {
                schema.prop("value", { schema.read(semantics::Transform::TEXT_OF, { by_rule("word") }) })
            });
            schema.ruleset("Identifier", {
                schema.semantic_case_of("MappedIdentifier", { schema.compares_rule({ ast_self() }, "Animal") }, { by_rule("inner") })
            }, true);
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = animal;

            // the node the case builds is the one the selector of it reads, and not the node
            // the ruleset was handed
            CST::Node tree = cst_node("Animal", 0, 6);
            CST::Node inner = cst_node("inner", 0, 6);
            add_child(inner, cst_node("word", 0, 6));
            add_child(tree, inner);

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abcdef");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "name")
            PROP_KIND(prop, NODE)
            qb_assert(prop->value.node->kind == mapped_identifier)
            NODE_SPAN(prop->value.node, 0, 6)
            delete res.ast;
        })

        qb_test("a semantic ruleset of no case which holds fills nothing", {
            SemanticsSchema schema;
            schema.rule("Never", {});
            schema.ruleset("Identifier", {
                schema.semantic_case_of("Never", { schema.compares_rule({ ast_self() }, "Nothing") })
            }, true);
            const uint32_t animal = schema.rule("Animal", {
                schema.prop("name", { schema.build("Identifier", {}) })
            });
            schema.root = animal;

            const CST::Node tree = cst_node("Animal", 0, 0);
            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "");
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors.front().code == err::AST::MISSING_PROP)
            qb_assert(res.errors.front().message() == "AST property 'Animal.name' missing")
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
            CST::link_parents(&tree);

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

        qb_test("a list reads every alternative of its selector, in the order of the cst", {
            SemanticsSchema schema;
            // `premise_val / promise_block.premise_val`: the premise values of the node, and
            // the ones the promise blocks of it hold
            const uint32_t held = schema.alternatives({ { by_rule("premise_val") }, { by_rule("promise_block"), by_rule("premise_val") } });
            schema.root = schema.rule("Root", {
                schema.prop("values", { schema.read_any(semantics::Transform::TEXT_OF, held) }, semantics::Prop::LIST)
            });

            // the promise block holds a premise value which the first alternative does not
            // read, and which is held between the ones of the node it is a child of
            CST::Node tree = cst_node("Root", 0, 8);
            add_child(tree, cst_node("premise_val", 0, 2));
            CST::Node block = cst_node("promise_block", 2, 6);
            add_child(block, cst_node("premise_val", 2, 4));
            add_child(tree, block);
            add_child(tree, cst_node("premise_val", 6, 8));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abcdefgh");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "values")
            PROP_KIND(prop, VALUES)
            qb_assert(prop->value.values.size() == 3)
            qb_assert(prop->value.values[0].text("abcdefgh") == "ab")
            qb_assert(prop->value.values[1].text("abcdefgh") == "cd")
            qb_assert(prop->value.values[2].text("abcdefgh") == "gh")
            delete res.ast;
        })

        qb_test("a list builds the nodes of every alternative of its selector", {
            SemanticsSchema schema;
            const uint32_t word = schema.rule("Word", {});
            const uint32_t held = schema.alternatives({ { by_rule("word") }, { by_rule("block"), by_rule("word") } });
            schema.root = schema.rule("Root", {
                schema.prop("words", { schema.build_any("Word", held) }, semantics::Prop::LIST)
            });

            // the block holds a word of its own, which the first alternative does not read
            CST::Node tree = cst_node("Root", 0, 6);
            add_child(tree, cst_node("word", 0, 2));
            CST::Node block = cst_node("block", 2, 6);
            add_child(block, cst_node("word", 2, 4));
            add_child(tree, block);
            add_child(tree, cst_node("word", 4, 6));

            const semantics::res_t res = semantics::parse(schema.grammar(), tree, "abcdef");
            qb_assert(res.ok == true)

            AST_PROP(res.ast, "words")
            PROP_KIND(prop, VECTOR)
            qb_assert(prop->value.vector.size() == 3)
            NODE_SPAN(&prop->value.vector[0], 0, 2)
            NODE_SPAN(&prop->value.vector[1], 2, 4)
            NODE_SPAN(&prop->value.vector[2], 4, 6)
            qb_assert(prop->value.vector[1].kind == word)
            delete res.ast;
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
            qb_assert(res.errors.front().message() == "AST property 'Root.missing' missing")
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
