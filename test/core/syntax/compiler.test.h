#pragma once
#include "../../lib/test.h"

#include "core/syntax/compiler.h"

/*
    Every feature of a PEG has its test here: a grammar is written in C++, compiled into
    the tables a parser reads, and the tables are checked.
*/

namespace syntax_compiler_test {

/** The rule of a schema by its name, as a grammar is a map and has no order. */
inline const syntax::Rule* schema_rule(const syntax::Grammar& grammar, const char* name) {
    for (uint32_t at = 0; at < grammar.rule_count; at++) {
        if (std::string(grammar.rules[at].name) == name) return &grammar.rules[at];
    }
    return nullptr;
}

}

using namespace syntax_compiler_test;

// The n-th term of a rule of a schema, after its range was checked
#define RULE_OF(GRAMMAR, NAME, COUNT) \
    const syntax::Rule* rule = schema_rule(GRAMMAR, NAME); \
    qb_assert(rule != nullptr) \
    qb_assert(rule->is_macro == false) \
    qb_assert(rule->to - rule->from == COUNT)

// A rule declared as a macro keeps the text it reads, for the expansions of it
#define MACRO_OF(GRAMMAR, NAME, COUNT) \
    const syntax::Rule* rule = schema_rule(GRAMMAR, NAME); \
    qb_assert(rule != nullptr) \
    qb_assert(rule->is_macro == true) \
    qb_assert(rule->to - rule->from == COUNT)

// A term of the rule: what it is, and what it reads
#define TERM_IS(TERM, KIND) qb_assert((TERM).kind == syntax::Term::KIND)

#define TERM_SAYS(TERM, TEXT) qb_assert(std::string((TERM).text) == TEXT)

#define TERM_HOLDS(TERM, FROM, TO) \
    qb_assert((TERM).from == FROM) \
    qb_assert((TERM).to == TO)

#define TERM_IS_READ(TERM, PREDICATE, MODIFIER) \
    qb_assert((TERM).predicate == syntax::Term::PREDICATE) \
    qb_assert((TERM).modifier == syntax::Term::MODIFIER)

qb_suite(syntax_compiler, "syntax > compiler", {

    qb_describe("Terms", {

        qb_test("a literal", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = { PEG::Term::literal("abc") } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 1)

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], LITERAL)
            TERM_SAYS(grammar.terms[rule->from], "abc")
            TERM_IS_READ(grammar.terms[rule->from], NONE, ONCE)
        })

        qb_test("a charmap", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = { PEG::Term::charmap({ { 'a', 'z' }, { '0', '9' } }) } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            const syntax::Term& term = grammar.terms[rule->from];
            TERM_IS(term, CHARMAP)
            qb_assert(term.range_count == 2)
            qb_assert(term.ranges[0].from == 'a')
            qb_assert(term.ranges[0].to == 'z')
            qb_assert(term.ranges[1].from == '0')
            qb_assert(term.ranges[1].to == '9')
        })

        qb_test("a rule reference", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = { PEG::Term::identifier("digit") } } },
                { "digit", { .name = "digit", .terms = { PEG::Term::charmap({ { '0', '9' } }) } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 2)

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], RULE)
            TERM_SAYS(grammar.terms[rule->from], "digit")
        })

        qb_test("a group", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = {
                    PEG::Term::group({ PEG::Term::literal("a"), PEG::Term::literal("b") })
                } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], GROUP)
            // the terms of the group follow it in the list
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 3)
            TERM_SAYS(grammar.terms[rule->from + 1], "a")
            TERM_SAYS(grammar.terms[rule->from + 2], "b")
        })

        qb_test("a choice", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = {
                    PEG::Term::group({
                        PEG::Term::literal("a"),
                        PEG::Term::choice(),
                        PEG::Term::literal("b")
                    })
                } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 4)
            TERM_IS(grammar.terms[rule->from + 2], CHOICE)
        })

        qb_test("a nested group", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = {
                    PEG::Term::group({
                        PEG::Term::literal("a"),
                        PEG::Term::group({ PEG::Term::literal("b") })
                    })
                } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            // the outer group holds its own terms, then those of the inner one
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 3)
            TERM_IS(grammar.terms[rule->from + 2], GROUP)
            TERM_HOLDS(grammar.terms[rule->from + 2], rule->from + 3, rule->from + 4)
            TERM_SAYS(grammar.terms[rule->from + 3], "b")
        })
    })

    qb_describe("Predicates and modifiers", {

        qb_test("a predicate", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = {
                    PEG::Term::literal("a", PEG::Term::Predicate::AND),
                    PEG::Term::literal("b", PEG::Term::Predicate::NOT)
                } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 2)
            TERM_IS_READ(grammar.terms[rule->from], AND, ONCE)
            TERM_IS_READ(grammar.terms[rule->from + 1], NOT, ONCE)
        })

        qb_test("a modifier", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = {
                    PEG::Term::literal("a", PEG::Term::Predicate::NONE, PEG::Term::Modifier::OPTIONAL),
                    PEG::Term::literal("b", PEG::Term::Predicate::NONE, PEG::Term::Modifier::ZERO_OR_N),
                    PEG::Term::literal("c", PEG::Term::Predicate::NONE, PEG::Term::Modifier::ONE_OR_N)
                } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 3)
            TERM_IS_READ(grammar.terms[rule->from], NONE, OPTIONAL)
            TERM_IS_READ(grammar.terms[rule->from + 1], NONE, ZERO_OR_N)
            TERM_IS_READ(grammar.terms[rule->from + 2], NONE, ONE_OR_N)
        })

        qb_test("a predicate on a group", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = {
                    PEG::Term::group({ PEG::Term::literal("a") }, PEG::Term::Predicate::AND, PEG::Term::Modifier::OPTIONAL)
                } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], GROUP)
            TERM_IS_READ(grammar.terms[rule->from], AND, OPTIONAL)
        })
    })

    qb_describe("Macros", {

        qb_test("a macro rule", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = { PEG::Term::identifier("@verb") } } },
                { "@verb", { .name = "@verb", .terms = {
                    PEG::Term::charmap({ { 'a', 'z' } }, PEG::Term::Predicate::NONE, PEG::Term::Modifier::ONE_OR_N)
                }, .is_macro = true } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 2)

            MACRO_OF(grammar, "@verb", 1)
            TERM_IS(grammar.terms[rule->from], CHARMAP)
        })

        qb_test("a parameter", {
            PEG::Grammar peg = {
                { "@op", { .name = "@op", .terms = {
                    PEG::Term::group_macro({ PEG::Term::charmap({ { 'a', 'z' } }) }),
                    PEG::Term::literal("-")
                }, .is_macro = true } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            MACRO_OF(grammar, "@op", 2)
            TERM_IS(grammar.terms[rule->from], PARAMETER)
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 2, rule->from + 3)
            TERM_IS(grammar.terms[rule->from + 2], CHARMAP)
        })

        qb_test("a macro expansion", {
            PEG::macro_t expandable = { "op", { PEG::Term::group({ PEG::Term::charmap({ { 'a', 'z' } }) }) } };

            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = { PEG::Term::macro(expandable) } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], MACRO)
            TERM_SAYS(grammar.terms[rule->from], "op")
            // the arguments of the expansion follow it in the list
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 2)
            TERM_IS(grammar.terms[rule->from + 1], GROUP)
        })
    })

    qb_describe("Rules", {

        qb_test("every rule of a grammar is compiled", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = { PEG::Term::identifier("word") } } },
                { "word", { .name = "word", .terms = { PEG::Term::literal("w") } } },
                { "other", { .name = "other", .terms = { PEG::Term::literal("o") } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 3)

            // every rule holds a range of the one list of terms
            for (uint32_t at = 0; at < grammar.rule_count; at++) {
                const syntax::Rule& rule = grammar.rules[at];
                qb_assert(rule.from < rule.to)
                qb_assert(rule.to <= 3)
            }
        })

        qb_test("the terms of a rule are kept in the order it writes them", {
            PEG::Grammar peg = {
                { "grammar", { .name = "grammar", .terms = {
                    PEG::Term::literal("a"),
                    PEG::Term::identifier("b"),
                    PEG::Term::charmap({ { '0', '9' } })
                } } }
            };

            auto compiled = syntax::compile(peg);
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 3)
            TERM_IS(grammar.terms[rule->from], LITERAL)
            TERM_IS(grammar.terms[rule->from + 1], RULE)
            TERM_IS(grammar.terms[rule->from + 2], CHARMAP)
        })
    })
})
