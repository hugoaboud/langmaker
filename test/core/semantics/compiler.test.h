#pragma once
#include "test.h"

#include "core/semantics/compiler.h"

/*
    Every feature of a GSF has its test here: a gsf is written in C++ as the ast the parser
    of `gsf.gsf` builds out of a document, compiled into the tables a parser reads, and the
    tables are checked.
*/

namespace semantics_compiler_test {

    /** The nodes a case builds, freed once the program is done with them. The base of a
        node of an ast has no destructor to call, so each node is freed as what it is. */
    struct Owned {
        std::vector<std::pair<void*, void (*)(void*)>> nodes = {};
        ~Owned() {
            for (auto& one : this->nodes) one.second(one.first);
        }
    };

    inline Owned& owned() {
        static Owned held = {};
        return held;
    }

    /** Keeps a node of an ast, which is freed with the others at the end. */
    template <typename Node>
    Node* kept(Node* node) {
        owned().nodes.push_back({ node, [](void* one) { delete (Node*) one; } });
        return node;
    }

    /** The document a gsf is written in: every text of its ast is a place in it. */
    inline std::string& source() {
        static std::string held = "";
        return held;
    }

    inline AST::Data text(const std::string& value) {
        AST::Data out = {};
        out.kind = AST::Data::STRING;
        out.start = (uint32_t) source().size();
        source() += value;
        out.end = (uint32_t) source().size();
        return out;
    }

    inline AST::Data number(const int64_t value) {
        AST::Data out = {};
        out.kind = AST::Data::NUMBER;
        out.value.number = value;
        out.start = (uint32_t) source().size();
        source() += std::to_string(value);
        out.end = (uint32_t) source().size();
        return out;
    }

    inline AST::Data flag(const bool value) {
        AST::Data out = {};
        out.kind = AST::Data::BOOLEAN;
        out.value.boolean = value;
        return out;
    }

    // The steps of a selector: the rule it names, the occurrence of it, or the parent

    inline gsf::Step* step(const std::string& rule, const int64_t index = 0) {
        gsf::Step* out = kept(new gsf::Step());
        out->kind = gsf::Step::Kind::RULE;
        out->rule = text(rule);
        if (index != 0) out->index = number(index);
        return out;
    }

    inline gsf::Step* at(const int64_t index) {
        gsf::Step* out = kept(new gsf::Step());
        out->kind = gsf::Step::Kind::INDEX;
        out->index = number(index);
        return out;
    }

    inline gsf::Step* parent() {
        gsf::Step* out = kept(new gsf::Step());
        out->kind = gsf::Step::Kind::PARENT;
        return out;
    }

    inline gsf::Step* self() {
        gsf::Step* out = kept(new gsf::Step());
        out->kind = gsf::Step::Kind::SELF;
        return out;
    }

    inline gsf::Selector* sel(const std::vector<gsf::Step*>& steps) {
        gsf::Selector* out = kept(new gsf::Selector());
        out->steps = steps;
        return out;
    }

    /** A reference of the gsf: the text it names a node by, and what it reads of it. */
    inline gsf::Reference* reference(const std::string& name) {
        gsf::Reference* out = kept(new gsf::Reference());
        out->rule = text(name);
        return out;
    }

    // The cst a transform or an entry reads

    /** A cst of the alternatives of a selector, which the first one to read something is. */
    inline gsf::CST* alternatives(const std::vector<gsf::Selector*>& held) {
        gsf::CST* out = kept(new gsf::CST());
        out->kind = gsf::CST::Kind::SELECTOR;
        out->selectors = held;
        return out;
    }

    inline gsf::CST* on(const gsf::Selector* selector) {
        return alternatives({ const_cast<gsf::Selector*>(selector) });
    }

    inline gsf::CST* on(const gsf::Shaper* shaper) {
        gsf::CST* out = kept(new gsf::CST());
        out->kind = gsf::CST::Kind::SHAPER;
        out->shaper = const_cast<gsf::Shaper*>(shaper);
        return out;
    }

    inline gsf::Entry* entry(const std::string& key, const gsf::CST* cst) {
        gsf::Entry* out = kept(new gsf::Entry());
        out->key = text(key);
        out->cst = const_cast<gsf::CST*>(cst);
        return out;
    }

    inline gsf::Shaper* shaper(const std::vector<gsf::Entry*>& entries) {
        gsf::Shaper* out = kept(new gsf::Shaper());
        out->entries = entries;
        return out;
    }

    // The transforms of a variant

    inline gsf::Transform* text_of(const gsf::Selector* selector) {
        gsf::Transform* out = kept(new gsf::Transform());
        out->kind = gsf::Transform::Kind::TEXT_OF;
        out->cst = on(selector);
        return out;
    }

    inline gsf::Transform* text_of(const gsf::CST* cst) {
        gsf::Transform* out = kept(new gsf::Transform());
        out->kind = gsf::Transform::Kind::TEXT_OF;
        out->cst = const_cast<gsf::CST*>(cst);
        return out;
    }

    inline gsf::Transform* value_of(const gsf::Selector* selector) {
        gsf::Transform* out = kept(new gsf::Transform());
        out->kind = gsf::Transform::Kind::VALUE_OF;
        out->cst = on(selector);
        return out;
    }

    inline gsf::Transform* exists(const gsf::Selector* selector) {
        gsf::Transform* out = kept(new gsf::Transform());
        out->kind = gsf::Transform::Kind::EXISTS;
        out->cst = on(selector);
        return out;
    }

    inline gsf::Transform* enum_of(const gsf::Shaper* shaper) {
        gsf::Transform* out = kept(new gsf::Transform());
        out->kind = gsf::Transform::Kind::ENUM;
        out->cst = on(shaper);
        return out;
    }

    inline gsf::Transform* node_of(const std::string& rule, const gsf::CST* cst) {
        gsf::Transform* out = kept(new gsf::Transform());
        out->kind = gsf::Transform::Kind::NODE;
        out->rule = reference(rule);
        out->cst = const_cast<gsf::CST*>(cst);
        return out;
    }

    inline gsf::Variant* variant(const std::vector<gsf::Transform*>& transforms) {
        gsf::Variant* out = kept(new gsf::Variant());
        out->transforms = transforms;
        return out;
    }

    // The rules of a gsf

    inline gsf::Prop* prop_of(
        const std::string& key,
        const gsf::Variant* value,
        const gsf::Prop::Cardinality cardinality = gsf::Prop::Cardinality::SINGLE,
        const bool optional = false,
        const gsf::Selector* key_selector = nullptr
    ) {
        gsf::Prop* out = kept(new gsf::Prop());
        out->key = text(key);
        out->cardinality = cardinality;
        out->optional = flag(optional);
        out->key_selector = const_cast<gsf::Selector*>(key_selector);
        out->variant = const_cast<gsf::Variant*>(value);
        return out;
    }

    inline gsf::Rule* rule_of(const std::string& name, const std::vector<gsf::Prop*>& props, const bool is_root = false) {
        gsf::Rule* out = kept(new gsf::Rule());
        out->name = text(name);
        out->is_root = flag(is_root);
        out->props = props;
        return out;
    }

    inline gsf::Case* case_of(const std::string& name, const gsf::CST* mapped = nullptr, const gsf::CST* read = nullptr) {
        gsf::Case* out = kept(new gsf::Case());
        out->name = reference(name);
        out->mapped = const_cast<gsf::CST*>(mapped);
        out->read = const_cast<gsf::CST*>(read);
        return out;
    }

    inline gsf::Ruleset* ruleset_of(const std::string& name, const std::vector<gsf::Case*>& cases) {
        gsf::Ruleset* out = kept(new gsf::Ruleset());
        out->name = text(name);
        out->cases = cases;
        return out;
    }

    // The ast expressions of a case of a semantic ruleset

    /** A term of the path of an ast expression. */
    inline gsf::AstStep* ast_step(const gsf::AstStep::Kind kind, const std::string& key = "") {
        gsf::AstStep* out = kept(new gsf::AstStep());
        out->kind = kind;
        if (!key.empty()) out->key = text(key);
        return out;
    }

    /** A path of an ast expression, which a term of it holds when it has no comparison. */
    inline gsf::AstPath* ast_path_of(const std::vector<gsf::AstStep*>& steps) {
        gsf::AstPath* out = kept(new gsf::AstPath());
        out->steps = steps;
        return out;
    }

    /** A comparison of an ast expression: what its path reads, and what it is compared to. */
    inline gsf::Test* test_of(
        const gsf::Test::Op op,
        const std::vector<gsf::AstStep*>& steps,
        const std::string& rule = "",
        const std::string& held_text = ""
    ) {
        gsf::Test* out = kept(new gsf::Test());
        out->op = op;
        out->steps = steps;
        // a comparison of no rule is one of a text, which is written between quotes
        if (rule.empty()) out->text = text(held_text);
        else out->rule = text(rule);
        return out;
    }

    /** A comparison of a path to a rule of the ast. */
    inline gsf::Test* test_of(const std::vector<gsf::AstStep*>& steps, const std::string& rule) {
        return test_of(gsf::Test::Op::EQ, steps, rule);
    }

    /** A term of an ast expression: a comparison, an operator, or a group of them. */
    inline gsf::Item* item_of(const gsf::Test* test) {
        gsf::Item* out = kept(new gsf::Item());
        out->kind = gsf::Item::Kind::TEST;
        out->test = const_cast<gsf::Test*>(test);
        return out;
    }

    inline gsf::Item* item_of(const gsf::Expression* group) {
        gsf::Item* out = kept(new gsf::Item());
        out->kind = gsf::Item::Kind::GROUP;
        out->group = const_cast<gsf::Expression*>(group);
        return out;
    }

    inline gsf::Item* item_of(const gsf::AstPath* path) {
        gsf::Item* out = kept(new gsf::Item());
        out->kind = gsf::Item::Kind::PATH;
        out->path = const_cast<gsf::AstPath*>(path);
        return out;
    }

    inline gsf::Item* item_of(const gsf::Item::Kind kind) {
        gsf::Item* out = kept(new gsf::Item());
        out->kind = kind;
        return out;
    }

    inline gsf::Expression* expression_of(const std::vector<gsf::Item*>& items) {
        gsf::Expression* out = kept(new gsf::Expression());
        out->items = items;
        return out;
    }

    /** A reference: the ast expression which resolves it, and the cst it reads. */
    inline gsf::Transform* ref(const gsf::Expression* expression, const gsf::Selector* selector) {
        gsf::Transform* out = kept(new gsf::Transform());
        out->kind = gsf::Transform::Kind::REFERENCE;
        out->expression = const_cast<gsf::Expression*>(expression);
        out->cst = on(selector);
        return out;
    }

    /** A case of a semantic ruleset: the rule it builds, and the expression which picks it. */
    inline gsf::Case* semantic_case_of(const std::string& name, const gsf::Expression* expression, const gsf::CST* mapped = nullptr) {
        gsf::Case* out = case_of(name, mapped, nullptr);
        out->expression = const_cast<gsf::Expression*>(expression);
        return out;
    }

    inline gsf::Ruleset* semantic_ruleset_of(const std::string& name, const std::vector<gsf::Case*>& cases) {
        gsf::Ruleset* out = ruleset_of(name, cases);
        out->is_semantic = flag(true);
        return out;
    }

    inline gsf::Grammar grammar_of(const std::vector<gsf::Rule*>& rules, const std::vector<gsf::Ruleset*>& rulesets = {}) {
        gsf::Grammar out = {};
        out.rules = rules;
        out.rulesets = rulesets;
        return out;
    }

    /** A gsf compiled, and the tables it is read by. */
    struct Compiled {
        semantics::Compiled held;
        Compiled(const gsf::Grammar& gsf): held(semantics::compile(gsf, source())) {}
        operator const semantics::Grammar&() const { return this->held; }
    };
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
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("text", variant({ text_of(sel({ step("word") })) }))
            }, true) });

            const Compiled compiled(gsf);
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
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("size", variant({ value_of(sel({ at(2) })) }))
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "size")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, VALUE_OF)
            TERM_OF(transform, 0)
            STEP_IS(term, INDEX)
            qb_assert(term.index == 2)
        })

        qb_test("an exists transform", {
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("has", variant({ exists(sel({ step("opt") })) }))
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "has")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, EXISTS)
            TERM_OF(transform, 0)
            TERM_NAMES(term, "opt", 0)
        })

        qb_test("an enum transform", {
            const gsf::Shaper* held = shaper({
                entry("one", on(sel({ step("a") }))),
                entry("two", on(sel({ step("b") })))
            });

            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("kind", variant({ enum_of(held) }))
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "kind")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, ENUM)
            // the branches of an enum are the entries of a shaper
            qb_assert(transform.nested == true)
            qb_assert(transform.to - transform.from == 2)
            qb_assert(std::string(grammar.shapes[transform.from].key) == "one")
            qb_assert(std::string(grammar.shapes[transform.from + 1].key) == "two")
        })

        qb_test("a cst of the alternatives of a selector", {
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("name", variant({ text_of(alternatives({
                    sel({ step("name") }),
                    sel({ step("id") }),
                    sel({ self() })
                })) }))
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "name")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, TEXT_OF)

            // the alternatives are the terms of one selector, and a term separates them: the
            // first one which reads something is the one the prop is filled with
            TERM_OF(transform, 0)
            TERM_NAMES(term, "name", 0)
            qb_assert(grammar.terms[transform.from + 1].kind == semantics::Term::ALTERNATIVE)
            qb_assert(std::string(grammar.terms[transform.from + 2].rule) == "id")
            qb_assert(grammar.terms[transform.from + 3].kind == semantics::Term::ALTERNATIVE)
            qb_assert(grammar.terms[transform.from + 4].kind == semantics::Term::SELF)
            qb_assert(transform.to - transform.from == 5)
        })

        qb_test("a rule transform", {
            const gsf::Grammar gsf = grammar_of({
                rule_of("Root", {
                    prop_of("node", variant({ node_of("Word", on(sel({ step("word") }))) }))
                }, true),
                rule_of("Word", {
                    prop_of("text", variant({ text_of(sel({ step("letter") })) }))
                })
            });

            const Compiled compiled(gsf);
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
            const uint32_t from = (uint32_t) semantics_compiler_test::source().size();
            semantics_compiler_test::source() += "^* == Word";
            gsf::Expression* expression = expression_of({
                item_of(test_of({ ast_step(gsf::AstStep::Kind::ANY_PARENT) }, "Word"))
            });
            expression->start = from;
            expression->end = from + 10;

            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("first", variant({ ref(expression, sel({ at(1) })) }))
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "first")
            TRANSFORM_OF(prop, 0)
            TRANSFORM_IS(transform, REF)
            // the expression of the reference is the one it is resolved by, and its text is
            // what a reader of the ast is told the reference names
            qb_assert(transform.name_to - transform.name_from == 1)
            qb_assert(std::string(grammar.names[transform.name_from]) == "^* == Word")
            qb_assert(transform.expr_to - transform.expr_from == 1)
            qb_assert(grammar.conditions[transform.expr_from].kind == semantics::AstCondition::TEST)
            qb_assert(grammar.ast_terms[grammar.conditions[transform.expr_from].from].kind == semantics::AstTerm::ANCESTOR)
        })

        qb_test("a prop read by the first of its transforms", {
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("value", variant({ text_of(sel({ step("a") })), value_of(sel({ step("b") })) }))
            }, true) });

            const Compiled compiled(gsf);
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
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("text", variant({ text_of(sel({ step("word") })) }))
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "text")
            PROP_IS(prop, SINGLE, false)
            qb_assert(prop->key_to == prop->key_from)
        })

        qb_test("a list prop", {
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("words", variant({ text_of(sel({ step("word") })) }), gsf::Prop::Cardinality::LIST)
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "words")
            PROP_IS(prop, LIST, false)
        })

        qb_test("a map prop", {
            const gsf::Grammar gsf = grammar_of({
                rule_of("Root", {
                    prop_of(
                        "entries",
                        variant({ node_of("Entry", on(sel({ step("entry") }))) }),
                        gsf::Prop::Cardinality::MAP,
                        false,
                        sel({ step("key") })
                    )
                }, true),
                rule_of("Entry", {})
            });

            const Compiled compiled(gsf);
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
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("maybe", variant({ text_of(sel({ step("word") })) }), gsf::Prop::Cardinality::SINGLE, true)
            }, true) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            PROP_OF(grammar, grammar.root, "maybe")
            PROP_IS(prop, SINGLE, true)
        })
    })

    qb_describe("Selectors", {

        qb_test("a path of terms", {
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("deep", variant({ text_of(sel({ step("a"), step("b", 2), parent() })) }))
            }, true) });

            const Compiled compiled(gsf);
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
            const gsf::Grammar gsf = grammar_of({ rule_of("Root", {
                prop_of("inside", variant({ text_of(sel({ step("word_3") })) }))
            }, true) });

            const Compiled compiled(gsf);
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
            const gsf::Grammar gsf = grammar_of({
                rule_of("Root", {
                    prop_of("text", variant({ text_of(sel({ step("word") })) }))
                }, true),
                rule_of("Other", {})
            });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            qb_assert(grammar.root != nullptr)
            qb_assert(std::string(grammar.root->name) == "Root")
            qb_assert(grammar.rule_count == 2)
            qb_assert(grammar.find_rule("Root") == grammar.root)
            qb_assert(grammar.find_rule("Other") != nullptr)
            qb_assert(grammar.find_rule("Missing") == nullptr)
        })

        qb_test("a rule without props", {
            const gsf::Grammar gsf = grammar_of({ rule_of("Empty", {}) });

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            qb_assert(grammar.root == nullptr)
            const semantics::Rule* rule = grammar.find_rule("Empty");
            qb_assert(rule != nullptr)
            qb_assert(rule->from == rule->to)
        })

        qb_test("a ruleset", {
            const gsf::Grammar gsf = grammar_of(
                {
                    rule_of("Root", {
                        prop_of("node", variant({ node_of("Shape", on(sel({ step("shape") }))) }))
                    }, true),
                    rule_of("Square", {}),
                    rule_of("Circle", {})
                },
                {
                    ruleset_of("Shape", {
                        case_of("Square", nullptr, on(sel({ step("square") }))),
                        case_of("Circle", on(sel({ step("inner") })), on(sel({ step("circle") })))
                    })
                }
            );

            const Compiled compiled(gsf);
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

    qb_describe("Semantic rulesets", {

        qb_test("a ruleset of ast expressions", {
            const gsf::Grammar gsf = grammar_of(
                {
                    rule_of("Root", {
                        prop_of("node", variant({ node_of("Identifier", on(sel({ step("id") }))) }))
                    }, true),
                    rule_of("CatIdentifier", {}),
                    rule_of("DogIdentifier", {})
                },
                {
                    semantic_ruleset_of("Identifier", {
                        semantic_case_of("CatIdentifier", expression_of({
                            item_of(test_of({ ast_step(gsf::AstStep::Kind::PARENT) }, "Cat"))
                        })),
                        semantic_case_of("DogIdentifier", expression_of({
                            item_of(test_of({ ast_step(gsf::AstStep::Kind::PARENT) }, "Dog"))
                        }))
                    })
                }
            );

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            const semantics::Ruleset* ruleset = grammar.find_ruleset("Identifier");
            qb_assert(ruleset != nullptr)
            // a semantic ruleset picks the case of a node by the ast of it, and not by its cst
            qb_assert(ruleset->semantic == true)
            qb_assert(ruleset->to - ruleset->from == 2)

            // every case holds the conditions which pick it, in the order they are read
            const semantics::Case& first = grammar.cases[ruleset->from];
            qb_assert(std::string(first.name) == "CatIdentifier")
            qb_assert(first.expr_to - first.expr_from == 1)

            const semantics::AstCondition& condition = grammar.conditions[first.expr_from];
            qb_assert(condition.kind == semantics::AstCondition::TEST)
            qb_assert(condition.op == semantics::AstCondition::EQ)
            // the value a path is compared to is a rule of the ast
            qb_assert(condition.right == semantics::AstCondition::RULE)
            qb_assert(std::string(condition.value) == "Cat")

            // `^` is the first term of the path of the comparison
            qb_assert(condition.to - condition.from == 1)
            qb_assert(grammar.ast_terms[condition.from].kind == semantics::AstTerm::PARENT)
            qb_assert(grammar.ast_term_count == 2)
            qb_assert(grammar.condition_count == 2)
        })

        qb_test("a path of an ast expression", {
            const gsf::Grammar gsf = grammar_of(
                {
                    rule_of("Root", {
                        prop_of("node", variant({ node_of("Identifier", on(sel({ step("id") }))) }))
                    }, true),
                    rule_of("CatIdentifier", {})
                },
                {
                    semantic_ruleset_of("Identifier", {
                        semantic_case_of("CatIdentifier", expression_of({
                            item_of(test_of(gsf::Test::Op::NEQ, {
                                ast_step(gsf::AstStep::Kind::PARENT),
                                ast_step(gsf::AstStep::Kind::KEY, "kind"),
                                ast_step(gsf::AstStep::Kind::SELF)
                            }, "", "'cat'"))
                        }))
                    })
                }
            );

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            const semantics::Ruleset* ruleset = grammar.find_ruleset("Identifier");
            qb_assert(ruleset != nullptr)
            const semantics::AstCondition& condition = grammar.conditions[grammar.cases[ruleset->from].expr_from];

            qb_assert(condition.op == semantics::AstCondition::NEQ)
            // a text is compared to the value a prop holds, and is held without its quotes
            qb_assert(condition.right == semantics::AstCondition::TEXT)
            qb_assert(std::string(condition.value) == "cat")

            // the terms of the path, in the order they are written
            qb_assert(condition.to - condition.from == 3)
            qb_assert(grammar.ast_terms[condition.from].kind == semantics::AstTerm::PARENT)
            qb_assert(grammar.ast_terms[condition.from + 1].kind == semantics::AstTerm::PROP)
            qb_assert(std::string(grammar.ast_terms[condition.from + 1].key) == "kind")
            qb_assert(grammar.ast_terms[condition.from + 2].kind == semantics::AstTerm::SELF)
        })

        qb_test("an ast expression which is only a path", {
            const gsf::Grammar gsf = grammar_of(
                {
                    rule_of("Root", {
                        prop_of("node", variant({ node_of("Identifier", on(sel({ step("id") }))) }))
                    }, true),
                    rule_of("CatIdentifier", {})
                },
                {
                    semantic_ruleset_of("Identifier", {
                        semantic_case_of("CatIdentifier", expression_of({
                            item_of(ast_path_of({
                                ast_step(gsf::AstStep::Kind::KEY, "node"),
                                ast_step(gsf::AstStep::Kind::PARENT),
                                ast_step(gsf::AstStep::Kind::KEY, "name")
                            }))
                        }))
                    })
                }
            );

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            const semantics::Ruleset* ruleset = grammar.find_ruleset("Identifier");
            qb_assert(ruleset != nullptr)
            const semantics::AstCondition& condition = grammar.conditions[grammar.cases[ruleset->from].expr_from];

            qb_assert(condition.kind == semantics::AstCondition::EXISTS)
            qb_assert(condition.to - condition.from == 3)
            qb_assert(grammar.ast_terms[condition.from].kind == semantics::AstTerm::PROP)
            qb_assert(std::string(grammar.ast_terms[condition.from].key) == "node")
            qb_assert(grammar.ast_terms[condition.from + 1].kind == semantics::AstTerm::PARENT)
            qb_assert(grammar.ast_terms[condition.from + 2].kind == semantics::AstTerm::PROP)
            qb_assert(std::string(grammar.ast_terms[condition.from + 2].key) == "name")
        })

        qb_test("the terms of an ast expression are read in the order they are written", {
            const gsf::Expression* group = expression_of({
                item_of(test_of({ ast_step(gsf::AstStep::Kind::SELF) }, "Animal")),
                item_of(gsf::Item::Kind::AND),
                item_of(test_of({ ast_step(gsf::AstStep::Kind::PARENT) }, "Zoo"))
            });

            // `(a and b) or c`: the group is read where it stands, and the operator after it
            // holds the two of them
            const gsf::Grammar gsf = grammar_of(
                {
                    rule_of("Root", {
                        prop_of("node", variant({ node_of("Identifier", on(sel({ step("id") }))) }))
                    }, true),
                    rule_of("CatIdentifier", {})
                },
                {
                    semantic_ruleset_of("Identifier", {
                        semantic_case_of("CatIdentifier", expression_of({
                            item_of(group),
                            item_of(gsf::Item::Kind::AND),
                            item_of(test_of({ ast_step(gsf::AstStep::Kind::ANY_PARENT) }, "Document"))
                        }))
                    })
                }
            );

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            const semantics::Ruleset* ruleset = grammar.find_ruleset("Identifier");
            qb_assert(ruleset != nullptr)
            const semantics::Case& held = grammar.cases[ruleset->from];

            // `($ == Animal and ^ == Zoo) and ^* == Document`, as the five conditions it is:
            // the group is read where it stands, and the operator after it holds its two
            qb_assert(held.expr_to - held.expr_from == 5)
            qb_assert(grammar.conditions[held.expr_from].kind == semantics::AstCondition::TEST)
            qb_assert(grammar.conditions[held.expr_from + 1].kind == semantics::AstCondition::TEST)
            qb_assert(grammar.conditions[held.expr_from + 2].kind == semantics::AstCondition::AND)
            qb_assert(grammar.conditions[held.expr_from + 3].kind == semantics::AstCondition::TEST)
            qb_assert(grammar.conditions[held.expr_from + 4].kind == semantics::AstCondition::AND)

            // `^*` is the first term of the last comparison of it
            const semantics::AstCondition& last = grammar.conditions[held.expr_from + 3];
            qb_assert(std::string(last.value) == "Document")
            qb_assert(grammar.ast_terms[last.from].kind == semantics::AstTerm::ANCESTOR)
        })

        qb_test("a ruleset which is no semantic one holds no expression", {
            const gsf::Grammar gsf = grammar_of(
                {
                    rule_of("Root", {
                        prop_of("node", variant({ node_of("Shape", on(sel({ step("shape") }))) }))
                    }, true),
                    rule_of("Square", {})
                },
                {
                    ruleset_of("Shape", {
                        case_of("Square", nullptr, on(sel({ step("square") })))
                    })
                }
            );

            const Compiled compiled(gsf);
            const semantics::Grammar& grammar = compiled;

            const semantics::Ruleset* ruleset = grammar.find_ruleset("Shape");
            qb_assert(ruleset != nullptr)
            qb_assert(ruleset->semantic == false)
            qb_assert(grammar.cases[ruleset->from].expr_to == grammar.cases[ruleset->from].expr_from)
            qb_assert(grammar.condition_count == 0)
        })
    })

    qb_describe("Indexes", {

        qb_test("a rule says the kind of the nodes it builds", {
            const gsf::Grammar gsf = grammar_of({
                rule_of("Root", {}, true),
                rule_of("A", {}),
                rule_of("B", {})
            });

            const Compiled compiled(gsf);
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
