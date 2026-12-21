#pragma once
#include "test.h"

#include "core/syntax/compiler.h"

/*
    Every feature of a PEG has its test here: the ast a parser of the notation holds is
    written in C++, compiled into the tables a parser reads, and the tables are checked.

    An ast holds where the text of a prop was read, not the text itself, so a case writes
    the text of it into one source first, and the ast holds the offsets it took there.
*/

namespace syntax_compiler_test {

    /** The text the ast points at, as one document: a case writes the text of a prop into it. */
    inline std::string& source() {
        static std::string held = "";
        return held;
    }

    /** Keeps a node of an ast: a node owns the nodes it holds, so the grammar of a case
        deletes the tree of it where the case is done with it. */
    template <typename Node>
    Node* kept(Node* node) {
        return node;
    }

    /** A text of the ast, as the place the text it holds took in the source. */
    inline AST::Data text(const std::string& value) {
        AST::Data out = {};
        out.kind = AST::Data::STRING;
        out.start = (uint32_t) source().size();
        source() += value;
        out.end = (uint32_t) source().size();
        return out;
    }

    /** A flag of the ast. */
    inline AST::Data flag(const bool value) {
        AST::Data out = {};
        out.kind = AST::Data::BOOLEAN;
        out.value.boolean = value;
        return out;
    }

    // The content of a term, which is what the node of the cst it read says it is

    inline peg::Node* ast_lit(const std::string& value) {
        peg::Literal* out = kept(new peg::Literal());
        out->value = text(value);
        return out;
    }

    inline peg::Node* ast_chars(const std::string& value) {
        peg::Charmap* out = kept(new peg::Charmap());
        out->value = text(value);
        return out;
    }

    inline peg::Node* ast_ref(const std::string& name) {
        peg::Rule* out = kept(new peg::Rule());
        out->name = text(name);
        return out;
    }

    inline peg::Node* ast_mac(const std::string& name) {
        peg::Macro* out = kept(new peg::Macro());
        out->name = text(name);
        return out;
    }

    inline peg::Node* ast_stack(const std::string& name) {
        peg::Stack* out = kept(new peg::Stack());
        out->name = text(name);
        return out;
    }

    /** A sign which splits the terms of a stack rule in two, written as the text it is. */
    inline peg::Node* ast_sign_left() {
        peg::MarkerLeft* out = kept(new peg::MarkerLeft());
        out->sign = text("<<");
        return out;
    }

    inline peg::Node* ast_sign_right() {
        peg::MarkerRight* out = kept(new peg::MarkerRight());
        out->sign = text(">>");
        return out;
    }

    // The terms of the ast

    /** The branch of the ast a content of the cst is read as. */
    inline peg::Term::Kind kind_of(const peg::Node* content) {
        if (dynamic_cast<const peg::Literal*>(content) != nullptr) return peg::Term::Kind::LITERAL;
        if (dynamic_cast<const peg::Charmap*>(content) != nullptr) return peg::Term::Kind::CHARMAP;
        if (dynamic_cast<const peg::Parameter*>(content) != nullptr) return peg::Term::Kind::PARAMETER;
        if (dynamic_cast<const peg::Macro*>(content) != nullptr) return peg::Term::Kind::MACRO;
        if (dynamic_cast<const peg::Stack*>(content) != nullptr) return peg::Term::Kind::STACK;
        if (dynamic_cast<const peg::MarkerLeft*>(content) != nullptr) return peg::Term::Kind::MARKER_LEFT;
        if (dynamic_cast<const peg::MarkerRight*>(content) != nullptr) return peg::Term::Kind::MARKER_RIGHT;
        if (dynamic_cast<const peg::Rule*>(content) != nullptr) return peg::Term::Kind::RULE;
        return peg::Term::Kind::GROUP;
    }

    /** The content of a term, which is a variant of the rules a term of the ast holds. */
    inline peg::Content content_of(peg::Node* content) {
        if (auto* one = dynamic_cast<peg::Literal*>(content)) return peg::Content(one);
        if (auto* one = dynamic_cast<peg::Charmap*>(content)) return peg::Content(one);
        if (auto* one = dynamic_cast<peg::Parameter*>(content)) return peg::Content(one);
        if (auto* one = dynamic_cast<peg::Macro*>(content)) return peg::Content(one);
        if (auto* one = dynamic_cast<peg::Stack*>(content)) return peg::Content(one);
        if (auto* one = dynamic_cast<peg::MarkerLeft*>(content)) return peg::Content(one);
        if (auto* one = dynamic_cast<peg::MarkerRight*>(content)) return peg::Content(one);
        if (auto* one = dynamic_cast<peg::Rule*>(content)) return peg::Content(one);
        return peg::Content();
    }

    /** A term which reads a node of the cst, with the predicate and the modifier of it. */
    inline peg::Term* ast_term(
        peg::Node* content,
        const peg::Term::Predicate predicate = peg::Term::Predicate::NONE,
        const peg::Term::Modifier modifier = peg::Term::Modifier::NONE
    ) {
        peg::Term* out = kept(new peg::Term());
        out->kind = kind_of(content);
        out->content = content_of(content);
        out->predicate = predicate;
        out->modifier = modifier;
        return out;
    }

    /** An alternative of a rule or of a group: the terms written in it. */
    inline peg::Alternative* ast_alt(const std::vector<peg::Term*>& terms) {
        peg::Alternative* out = kept(new peg::Alternative());
        for (peg::Term* one : terms) out->terms.push_back(one);
        return out;
    }

    /** A group: a term which reads the alternatives written inside it, and nothing of
        its own. */
    inline peg::Term* ast_group(
        const std::vector<peg::Term*>& terms,
        const peg::Term::Predicate predicate = peg::Term::Predicate::NONE,
        const peg::Term::Modifier modifier = peg::Term::Modifier::NONE
    ) {
        peg::Term* out = ast_term(nullptr, predicate, modifier);
        out->kind = peg::Term::Kind::GROUP;
        out->alternatives.push_back(ast_alt(terms));
        return out;
    }

    /** A group written as the alternatives it holds. */
    inline peg::Term* ast_group_of(const std::vector<std::vector<peg::Term*>>& alternatives) {
        peg::Term* out = ast_term(nullptr);
        out->kind = peg::Term::Kind::GROUP;
        for (const auto& one : alternatives) out->alternatives.push_back(ast_alt(one));
        return out;
    }

    /** A parameter of a macro: a group whose text an expansion fills. */
    inline peg::Term* ast_param(const std::vector<peg::Term*>& terms) {
        peg::Parameter* parameter = kept(new peg::Parameter());
        parameter->alternatives.push_back(ast_alt(terms));
        peg::Term* out = ast_term(parameter);
        out->kind = peg::Term::Kind::PARAMETER;
        return out;
    }

    /** A call of a macro, with the terms of each argument written in it. */
    inline peg::Term* ast_call_of(const std::string& name, const std::vector<std::vector<peg::Term*>>& arguments) {
        peg::Term* out = ast_term(ast_mac(name));
        for (const auto& one : arguments) {
            peg::Argument* argument = kept(new peg::Argument());
            for (peg::Term* term : one) argument->terms.push_back(term);
            out->arguments.push_back(argument);
        }
        return out;
    }

    /** A call of a macro, written with one term for each argument. */
    inline peg::Term* ast_call(const std::string& name, const std::vector<peg::Term*>& arguments) {
        std::vector<std::vector<peg::Term*>> held = {};
        for (peg::Term* one : arguments) held.push_back({ one });
        return ast_call_of(name, held);
    }

    // The rules of the ast

    /** A rule of the ast, written as the alternatives it holds. */
    inline peg::Definition* ast_alt_def(const std::string& name, const std::vector<std::vector<peg::Term*>>& alternatives,
        const bool is_macro = false, const bool is_stack = false, const bool root_permanent = false) {
        peg::Definition* out = kept(new peg::Definition());
        out->name = text(name);
        out->is_macro = flag(is_macro);
        out->is_stack = flag(is_stack);
        out->root_permanent = flag(root_permanent);
        for (const auto& one : alternatives) out->alternatives.push_back(ast_alt(one));
        return out;
    }

    /** A rule of the ast written as one alternative. */
    inline peg::Definition* ast_def(const std::string& name, const std::vector<peg::Term*>& terms,
        const bool is_macro = false, const bool is_stack = false, const bool root_permanent = false) {
        return ast_alt_def(name, { terms }, is_macro, is_stack, root_permanent);
    }

    /** The grammar of a document: a definition for each rule of it. */
    inline peg::Grammar ast_grammar(const std::vector<peg::Definition*>& definitions) {
        peg::Grammar out = {};
        for (peg::Definition* one : definitions) out.rules.push_back(one);
        return out;
    }
}

using namespace syntax_compiler_test;

// The rule of a schema by its name, as an ast has no order and the tables keep one
inline const syntax::Rule* schema_rule(const syntax::Grammar& grammar, const char* name) {
    for (uint32_t at = 0; at < grammar.rule_count; at++) {
        if (std::string(grammar.rules[at].name) == name) return &grammar.rules[at];
    }
    return nullptr;
}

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

// A rule declared as a stack is read by the terms which name it, and never as a rule
#define STACK_OF(GRAMMAR, NAME, COUNT) \
    const syntax::Rule* rule = schema_rule(GRAMMAR, NAME); \
    qb_assert(rule != nullptr) \
    qb_assert(rule->is_stack == true) \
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
            const peg::Grammar peg = ast_grammar({ ast_def("grammar", { ast_term(ast_lit("abc")) }) });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 1)

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], LITERAL)
            TERM_SAYS(grammar.terms[rule->from], "abc")
            TERM_IS_READ(grammar.terms[rule->from], NONE, ONCE)
        })

        qb_test("a literal of the byte 0 is the end of the text", {
            const peg::Grammar peg = ast_grammar({ ast_def("grammar", { ast_term(ast_lit("'\\0'")) }) });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], END)
            TERM_SAYS(grammar.terms[rule->from], "")
        })

        qb_test("a charmap", {
            const peg::Grammar peg = ast_grammar({ ast_def("grammar", { ast_term(ast_chars("a-z0-9")) }) });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            const syntax::Term& charted = grammar.terms[rule->from];
            TERM_IS(charted, CHARMAP)
            qb_assert(charted.range_count == 2)
            qb_assert(charted.ranges[0].from == 'a')
            qb_assert(charted.ranges[0].to == 'z')
            qb_assert(charted.ranges[1].from == '0')
            qb_assert(charted.ranges[1].to == '9')
        })

        qb_test("a literal is read without the quotes around it", {
            const peg::Grammar held = ast_grammar({ ast_def("grammar", { ast_term(ast_lit("'abc'")) }) });

            auto compiled = syntax::compile(held, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], LITERAL)
            TERM_SAYS(grammar.terms[rule->from], "abc")
        })

        qb_test("a charmap is read without the brackets around it", {
            const peg::Grammar held = ast_grammar({ ast_def("grammar", { ast_term(ast_chars("[a-z]")) }) });

            auto compiled = syntax::compile(held, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            const syntax::Term& term = grammar.terms[rule->from];
            TERM_IS(term, CHARMAP)
            qb_assert(term.range_count == 1)
            qb_assert(term.ranges[0].from == 'a')
            qb_assert(term.ranges[0].to == 'z')
        })

        qb_test("a rule reference", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_ref("digit")) }),
                ast_def("digit", { ast_term(ast_chars("0-9")) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 2)

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], RULE)
            TERM_SAYS(grammar.terms[rule->from], "digit")
        })

        qb_test("a group", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_group({ ast_term(ast_lit("a")), ast_term(ast_lit("b")) }) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], GROUP)
            // the terms of the group follow it in the list
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 3)
            TERM_SAYS(grammar.terms[rule->from + 1], "a")
            TERM_SAYS(grammar.terms[rule->from + 2], "b")
        })

        qb_test("a nested group", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", {
                    ast_group({ ast_term(ast_lit("a")), ast_group({ ast_term(ast_lit("b")) }) })
                })
            });

            auto compiled = syntax::compile(peg, source());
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
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_lit("a"), peg::Term::Predicate::AND), ast_term(ast_lit("b"), peg::Term::Predicate::NOT) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 2)
            TERM_IS_READ(grammar.terms[rule->from], AND, ONCE)
            TERM_IS_READ(grammar.terms[rule->from + 1], NOT, ONCE)
        })

        qb_test("a modifier", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", {
                    ast_term(ast_lit("a"), peg::Term::Predicate::NONE, peg::Term::Modifier::OPTIONAL),
                    ast_term(ast_lit("b"), peg::Term::Predicate::NONE, peg::Term::Modifier::ZERO_OR_N),
                    ast_term(ast_lit("c"), peg::Term::Predicate::NONE, peg::Term::Modifier::ONE_OR_N)
                })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 3)
            TERM_IS_READ(grammar.terms[rule->from], NONE, OPTIONAL)
            TERM_IS_READ(grammar.terms[rule->from + 1], NONE, ZERO_OR_N)
            TERM_IS_READ(grammar.terms[rule->from + 2], NONE, ONE_OR_N)
        })

        qb_test("a predicate on a group", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_group({ ast_term(ast_lit("a")) }, peg::Term::Predicate::AND, peg::Term::Modifier::OPTIONAL) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], GROUP)
            TERM_IS_READ(grammar.terms[rule->from], AND, OPTIONAL)
        })
    })

    qb_describe("Macros", {

        qb_test("a macro rule", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_ref("@verb")) }),
                ast_def("@verb", { ast_term(ast_chars("a-z"), peg::Term::Predicate::NONE, peg::Term::Modifier::ONE_OR_N) }, true)
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 2)

            MACRO_OF(grammar, "@verb", 1)
            TERM_IS(grammar.terms[rule->from], CHARMAP)
        })

        qb_test("a macro expansion", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_call("op", { ast_group({ ast_term(ast_chars("a-z")) }) }) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], MACRO)
            TERM_SAYS(grammar.terms[rule->from], "op")
            // the arguments of the expansion follow it in the list
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 2)
            TERM_IS(grammar.terms[rule->from + 1], GROUP)
        })

        qb_test("a macro with parameters", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_ref("@op")) }),
                ast_def("@op", {
                    ast_param({ ast_term(ast_lit("A")) }),
                    ast_term(ast_chars(" -~")),
                    ast_param({ ast_term(ast_lit("B")) })
                }, true)
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            MACRO_OF(grammar, "@op", 3)
            // the terms of a parameter follow the terms of the rule, as a group does
            TERM_IS(grammar.terms[rule->from], PARAMETER)
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 3, rule->from + 4)
            TERM_SAYS(grammar.terms[rule->from + 3], "A")
            TERM_IS(grammar.terms[rule->from + 2], PARAMETER)
            TERM_HOLDS(grammar.terms[rule->from + 2], rule->from + 4, rule->from + 5)
            TERM_SAYS(grammar.terms[rule->from + 4], "B")
        })
    })

    qb_describe("Stacks", {

        qb_test("a stack rule", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_ref("stack")) }),
                ast_def("stack", { ast_term(ast_chars("a-z"), peg::Term::Predicate::NONE, peg::Term::Modifier::ONE_OR_N) }, false, true)
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 2)

            STACK_OF(grammar, "stack", 1)
            qb_assert(rule->root_permanent == false)
            TERM_IS(grammar.terms[rule->from], CHARMAP)
        })

        qb_test("a stack rule whose first value stays", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_ref("stack")) }),
                ast_def("stack", { ast_term(ast_chars("a-z")) }, false, true, true)
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            STACK_OF(grammar, "stack", 1)
            qb_assert(rule->root_permanent == true)
        })

        qb_test("a term which reads a stack", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_stack("stack")) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], STACK)
            TERM_SAYS(grammar.terms[rule->from], "stack")
        })

        qb_test("the signs of a stack rule read the literals they are written as", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_ref("stack")) }),
                ast_def("stack", {
                    ast_term(ast_chars("a-z")),
                    ast_term(ast_sign_left()),
                    ast_term(ast_chars("0-9")),
                    ast_term(ast_sign_right())
                }, false, true)
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            STACK_OF(grammar, "stack", 4)
            // the term of a rule which is a stack starts where the rule does
            TERM_IS(grammar.terms[rule->from + 1], LITERAL)
            TERM_SAYS(grammar.terms[rule->from + 1], "<<")
            TERM_IS(grammar.terms[rule->from + 3], LITERAL)
            TERM_SAYS(grammar.terms[rule->from + 3], ">>")
        })
    })

    qb_describe("Alternatives", {

        qb_test("a choice stands between the alternatives of a rule", {
            const peg::Grammar peg = ast_grammar({
                ast_alt_def("grammar", { { ast_term(ast_lit("a")) }, { ast_term(ast_lit("b")) } })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            // the parser reads a rule as the alternatives a choice separates
            RULE_OF(grammar, "grammar", 3)
            TERM_IS(grammar.terms[rule->from], LITERAL)
            TERM_IS(grammar.terms[rule->from + 1], CHOICE)
            TERM_IS(grammar.terms[rule->from + 2], LITERAL)
            TERM_SAYS(grammar.terms[rule->from + 2], "b")
        })

        qb_test("a rule of one alternative holds no choice", {
            const peg::Grammar peg = ast_grammar({
                ast_alt_def("grammar", { { ast_term(ast_lit("a")), ast_term(ast_lit("b")) } })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 2)
            TERM_IS(grammar.terms[rule->from], LITERAL)
            TERM_IS(grammar.terms[rule->from + 1], LITERAL)
        })

        qb_test("a choice stands between the alternatives of a group", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", {
                    ast_group_of({ { ast_term(ast_lit("a")) }, { ast_term(ast_lit("b")) } })
                })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], GROUP)
            // the alternatives of the group follow it in the list
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 4)
            TERM_IS(grammar.terms[rule->from + 1], LITERAL)
            TERM_IS(grammar.terms[rule->from + 2], CHOICE)
            TERM_IS(grammar.terms[rule->from + 3], LITERAL)
        })

        qb_test("an argument of a macro holds the terms it is written in", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_call_of("op", { { ast_term(ast_lit("a")), ast_term(ast_lit("b")) } }) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 1)
            TERM_IS(grammar.terms[rule->from], MACRO)
            // one group for each argument, and the terms of it below
            TERM_HOLDS(grammar.terms[rule->from], rule->from + 1, rule->from + 2)
            TERM_IS(grammar.terms[rule->from + 1], GROUP)
            TERM_HOLDS(grammar.terms[rule->from + 1], rule->from + 2, rule->from + 4)
            TERM_SAYS(grammar.terms[rule->from + 2], "a")
            TERM_SAYS(grammar.terms[rule->from + 3], "b")
        })
    })

    qb_describe("Rules", {

        qb_test("every rule of a grammar is compiled", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_ref("word")) }),
                ast_def("word", { ast_term(ast_lit("w")) }),
                ast_def("other", { ast_term(ast_lit("o")) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;
            qb_assert(grammar.rule_count == 3)

            // every rule holds a range of the one list of terms
            for (uint32_t at = 0; at < grammar.rule_count; at++) {
                const syntax::Rule& held = grammar.rules[at];
                qb_assert(held.from < held.to)
                qb_assert(held.to <= 3)
            }
        })

        qb_test("the terms of a rule are kept in the order it writes them", {
            const peg::Grammar peg = ast_grammar({
                ast_def("grammar", { ast_term(ast_lit("a")), ast_term(ast_ref("b")), ast_term(ast_chars("0-9")) })
            });

            auto compiled = syntax::compile(peg, source());
            const syntax::Grammar& grammar = compiled;

            RULE_OF(grammar, "grammar", 3)
            TERM_IS(grammar.terms[rule->from], LITERAL)
            TERM_IS(grammar.terms[rule->from + 1], RULE)
            TERM_IS(grammar.terms[rule->from + 2], CHARMAP)
        })
    })
})
