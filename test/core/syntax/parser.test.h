#pragma once
#include "../../test.h"

#ifndef RUNTIME_MODE
#define RUNTIME_MODE
#endif
#include "core/syntax/parser.h"

using namespace langmaker;

/*
    Every feature of a syntax schema has its test here: a schema is written in C++, a
    parser is set with it, and the CSTs of the texts it reads are checked. No peg is
    written here, as the parser reads a schema, not a grammar.
*/

namespace syntax_parser_test {

/** A term of a schema as a test writes it: the term, the ranges it holds, and the terms. */
struct T {
    syntax::Term term = {};
    std::vector<syntax::Range> ranges = {};
    std::vector<T> inner = {};
};

static T lit(const char* text) {
    T out;
    out.term.kind = syntax::Term::LITERAL;
    out.term.text = text;
    return out;
}

static T ref(const char* name) {
    T out;
    out.term.kind = syntax::Term::RULE;
    out.term.text = name;
    return out;
}

static T chr(const std::vector<syntax::Range>& ranges) {
    T out;
    out.term.kind = syntax::Term::CHARMAP;
    out.ranges = ranges;
    return out;
}

static T group(const std::vector<T>& inner) {
    T out;
    out.term.kind = syntax::Term::GROUP;
    out.inner = inner;
    return out;
}

/** The terms of a group as its alternatives: a choice stands between them. */
static T alt(const std::vector<T>& parts) {
    T out;
    out.term.kind = syntax::Term::GROUP;
    for (size_t i = 0; i < parts.size(); i++) {
        if (i > 0) {
            T choice;
            choice.term.kind = syntax::Term::CHOICE;
            out.inner.push_back(choice);
        }
        out.inner.push_back(parts[i]);
    }
    return out;
}

/** The terms a rule of a macro holds inside `{ }`, which an expansion fills. */
static T param(const std::vector<T>& inner) {
    T out;
    out.term.kind = syntax::Term::PARAMETER;
    out.inner = inner;
    return out;
}

/** The expansion of a macro, with the arguments it passes for the parameters of it. */
static T expand(const char* name, const std::vector<T>& args) {
    T out;
    out.term.kind = syntax::Term::MACRO;
    out.term.text = name;
    out.inner = args;
    return out;
}

static T optional(const T& term) {
    T out = term;
    out.term.modifier = syntax::Term::OPTIONAL;
    return out;
}

static T zero_or_n(const T& term) {
    T out = term;
    out.term.modifier = syntax::Term::ZERO_OR_N;
    return out;
}

static T one_or_n(const T& term) {
    T out = term;
    out.term.modifier = syntax::Term::ONE_OR_N;
    return out;
}

static T lookahead(const T& term) {
    T out = term;
    out.term.predicate = syntax::Term::AND;
    return out;
}

static T negate(const T& term) {
    T out = term;
    out.term.predicate = syntax::Term::NOT;
    return out;
}

/**
    A schema written by a test: the tables of it, and the text and ranges they point
    at. The terms of a rule are kept together, and the terms a group holds follow them,
    so the parser reads a rule and a group as a range of one list.
*/
struct SyntaxSchema {

    std::deque<std::string> texts = {};
    std::deque<syntax::Range> ranges = {};
    std::vector<syntax::Term> terms = {};
    std::vector<syntax::Rule> rules = {};

    const char* hold(const std::string& text) {
        texts.push_back(text);
        return texts.back().c_str();
    }

    /** A rule, and the terms of it, as the range of the list a parser reads. */
    SyntaxSchema& rule(const char* name, const std::vector<T>& body, const bool is_macro = false) {
        const uint32_t from = (uint32_t) terms.size();

        std::vector<std::pair<uint32_t, const T*>> held = {};
        for (const auto& it : body) held.emplace_back(place(it), &it);
        rules.push_back({ .name = hold(name), .from = from, .to = (uint32_t) terms.size(), .is_macro = is_macro });

        for (const auto& [at, node] : held) write(at, *node);
        return *this;
    }

    /** The schema, as the parser reads it: it holds the tables, they are not copied. */
    syntax::Grammar grammar() {
        return { .terms = terms.data(), .rules = rules.data(), .rule_count = (uint32_t) rules.size() };
    }

    private:

        /** Appends a term, holding the text and the ranges it points at. */
        uint32_t place(const T& node) {
            const uint32_t at = (uint32_t) terms.size();
            terms.push_back(node.term);

            if (node.term.kind == syntax::Term::LITERAL || node.term.kind == syntax::Term::RULE
                || node.term.kind == syntax::Term::MACRO) {
                terms[at].text = hold(node.term.text);
            }

            if (node.ranges.size() > 0) {
                const uint32_t from = (uint32_t) ranges.size();
                for (const auto& it : node.ranges) ranges.push_back(it);
                terms[at].ranges = &ranges[from];
                terms[at].range_count = (uint32_t) node.ranges.size();
            }
            return at;
        }

        /** Appends the terms a term holds, and then theirs, below the list of its rule. */
        void write(const uint32_t at, const T& node) {
            if (node.inner.empty()) return;

            const uint32_t from = (uint32_t) terms.size();
            std::vector<std::pair<uint32_t, const T*>> held = {};
            for (const auto& it : node.inner) held.emplace_back(place(it), &it);

            terms[at].from = from;
            terms[at].to = (uint32_t) terms.size();

            for (const auto& [child, inner] : held) write(child, *inner);
        }
};

}

using namespace syntax_parser_test;

// A reading of the parser: the text it took, its nodes, and why it took nothing
#define READS(RES, TEXT) \
    qb_assert((RES).ok == true) \
    qb_assert((RES).cst != nullptr) \
    qb_assert((RES).cst->kind == CST::Node::Kind::GRAMMAR) \
    qb_assert((RES).cst->rule == "grammar") \
    qb_assert((RES).cst->text(TEXT) == TEXT)

#define FAILS(RES) \
    qb_assert((RES).ok == false) \
    qb_assert((RES).cst != nullptr) \
    qb_assert((RES).errors.size() > 0)

// A node: its kind, the term of the rule which read it, and the text it covers
#define NODE(N, KIND, TERM, START, END) \
    qb_assert((N).kind == CST::Node::Kind::KIND) \
    qb_assert((N).term == TERM) \
    qb_assert((N).start == START) \
    qb_assert((N).end == END)

// The node of a rule reference, which names the rule it read
#define RULE_NODE(N, NAME, TERM, START, END) \
    NODE(N, RULE, TERM, START, END) \
    qb_assert((N).rule == NAME)

// The node of a group of a rule, which holds the terms written inside `( )`
#define GROUP_NODE(N, TERM, START, END) NODE(N, GROUP, TERM, START, END)

qb_suite(syntax_parser, "syntax > parser", {

    qb_describe("Terms", {

        qb_test("a literal reads the text it was written with", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("abc") });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 3)
            delete read.cst;

            const syntax::res_t fails = syntax::parse(grammar, "ab");
            FAILS(fails)
            delete fails.cst;
        })

        qb_test("a charmap reads a byte of any of its ranges", {
            SyntaxSchema schema;
            schema.rule("grammar", { chr({ { 'a', 'z' }, { '0', '9' } }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "a");
            READS(read, "a")
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            delete read.cst;

            const syntax::res_t digit = syntax::parse(grammar, "5");
            READS(digit, "5")
            delete digit.cst;

            const syntax::res_t fails = syntax::parse(grammar, "-");
            FAILS(fails)
            delete fails.cst;
        })

        qb_test("a rule reads the rule it names", {
            SyntaxSchema schema;
            schema.rule("grammar", { ref("word") });
            schema.rule("word", { chr({ { 'a', 'z' } }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "w");
            READS(read, "w")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "word", 0, 0, 1)
            // what the rule read is below the node of the reference to it
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)
            delete read.cst;

            const syntax::res_t fails = syntax::parse(grammar, "1");
            FAILS(fails)
            delete fails.cst;
        })

        qb_test("a group reads its terms in order", {
            SyntaxSchema schema;
            schema.rule("grammar", { group({ lit("a"), lit("b") }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "ab");
            READS(read, "ab")
            qb_assert(read.cst->children.size() == 1)
            GROUP_NODE(read.cst->children[0], 0, 0, 2)
            qb_assert(read.cst->children[0].children.size() == 2)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 1, 2)
            delete read.cst;

            const syntax::res_t fails = syntax::parse(grammar, "a");
            FAILS(fails)
            delete fails.cst;
        })

        qb_test("a choice reads the first alternative which matches", {
            SyntaxSchema schema;
            schema.rule("grammar", { alt({ lit("ab"), lit("ac") }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t first = syntax::parse(grammar, "ab");
            READS(first, "ab")
            qb_assert(first.cst->children[0].children.size() == 1)
            NODE(first.cst->children[0].children[0], LITERAL, 0, 0, 2)
            delete first.cst;

            // the second alternative is read when the first one does not match
            const syntax::res_t second = syntax::parse(grammar, "ac");
            READS(second, "ac")
            NODE(second.cst->children[0].children[0], LITERAL, 2, 0, 2)
            delete second.cst;

            const syntax::res_t fails = syntax::parse(grammar, "zz");
            FAILS(fails)
            delete fails.cst;
        })

        qb_test("a term of a rule says which term read it", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("a"), lit("b"), lit("c") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[2], LITERAL, 2, 2, 3)
            delete read.cst;
        })
    })

    qb_describe("Modifiers", {

        qb_test("an optional term may read nothing", {
            SyntaxSchema schema;
            schema.rule("grammar", { optional(lit("a")), lit("b") });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t both = syntax::parse(grammar, "ab");
            READS(both, "ab")
            qb_assert(both.cst->children.size() == 2)
            delete both.cst;

            // a term which read nothing leaves no node
            const syntax::res_t only_b = syntax::parse(grammar, "b");
            READS(only_b, "b")
            qb_assert(only_b.cst->children.size() == 1)
            NODE(only_b.cst->children[0], LITERAL, 1, 0, 1)
            delete only_b.cst;
        })

        qb_test("a term read one or more times", {
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(chr({ { 'a', 'a' } })) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "aaa");
            READS(read, "aaa")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[2], LITERAL, 0, 2, 3)
            delete read.cst;

            // one or more needs the first reading
            const syntax::res_t fails = syntax::parse(grammar, "b");
            FAILS(fails)
            delete fails.cst;
        })

        qb_test("a term read zero or more times", {
            SyntaxSchema schema;
            schema.rule("grammar", { zero_or_n(chr({ { 'a', 'a' } })), lit("b") });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t many = syntax::parse(grammar, "aab");
            READS(many, "aab")
            qb_assert(many.cst->children.size() == 3)
            delete many.cst;

            const syntax::res_t none = syntax::parse(grammar, "b");
            READS(none, "b")
            qb_assert(none.cst->children.size() == 1)
            delete none.cst;
        })
    })

    qb_describe("Predicates", {

        qb_test("a lookahead reads without taking text", {
            SyntaxSchema schema;
            schema.rule("grammar", { lookahead(lit("a")), lit("a") });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "a");
            READS(read, "a")
            // no text and no node for the term which looked ahead
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 1, 0, 1)
            delete read.cst;

            const syntax::res_t fails = syntax::parse(grammar, "b");
            FAILS(fails)
            delete fails.cst;
        })

        qb_test("a negation reads when the term does not", {
            SyntaxSchema schema;
            schema.rule("grammar", { negate(lit("b")), chr({ { 'a', 'z' } }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 1, 0, 1)
            delete read.cst;

            const syntax::res_t fails = syntax::parse(grammar, "b");
            FAILS(fails)
            delete fails.cst;
        })
    })

    qb_describe("Macros", {

        qb_test("a macro keeps what the rule of it read", {
            SyntaxSchema schema;
            schema.rule("grammar", { zero_or_n(alt({ ref("verb_decl"), ref("method") })) });
            schema.rule("verb_decl", { lit("#verb "), ref("@verb"), chr({ { '\n', '\n' } }) });
            schema.rule("method", { expand("@verb", {}), lit(" "), one_or_n(chr({ { 'a', 'z' } })), chr({ { '\n', '\n' } }) });
            schema.rule("@verb", { one_or_n(chr({ { 'a', 'z' } })) }, true);

            const syntax::Grammar grammar = schema.grammar();
            const std::string text = "#verb post\n#verb get\npost card\nget card\n";
            const syntax::res_t read = syntax::parse(grammar, text);
            READS(read, text)
            qb_assert(read.cst->children.size() == 4)

            // the two declarations, then the two methods the macros made readable
            qb_assert(read.cst->children[0].children[0].rule == "verb_decl")
            qb_assert(read.cst->children[2].children[0].rule == "method")

            // the expansion read the text the macro kept, where the method wrote it
            const CST::Node& method = read.cst->children[2].children[0];
            qb_assert(method.text(text) == "post card\n")
            qb_assert(method.children.size() == 10)
            qb_assert(method.children[3].text(text) == "t")

            // the expansion stands for the terms of the macro, the method reads on after them
            NODE(method.children[4], LITERAL, 4, 25, 26)
            delete read.cst;
        })

        qb_test("an expansion fills the parameters of a macro", {
            SyntaxSchema schema;
            schema.rule("grammar", { zero_or_n(alt({ ref("op_decl"), ref("expr") })) });
            schema.rule("op_decl", { lit("#op "), ref("@op"), chr({ { '\n', '\n' } }) });
            schema.rule("expr", {
                expand("@op", { group({ one_or_n(chr({ { 'a', 'z' } })) }), group({ chr({ { 'a', 'z' } }) }) }),
                chr({ { '\n', '\n' } })
            });
            schema.rule("@op", { param({ chr({ { 'A', 'A' } }) }), chr({ { ' ', '~' } }), param({ chr({ { 'B', 'B' } }) }) }, true);

            const syntax::Grammar grammar = schema.grammar();
            const std::string text = "#op A+B\n#op A*B\nq+i\na*z\n";
            const syntax::res_t read = syntax::parse(grammar, text);
            READS(read, text)
            qb_assert(read.cst->children.size() == 4)

            // the argument of the expansion is read where the parameter of the macro was
            const CST::Node& expr = read.cst->children[2].children[0];
            qb_assert(expr.rule == "expr")
            qb_assert(expr.text(text) == "q+i\n")
            delete read.cst;
        })
    })

    qb_describe("Recursion", {

        qb_test("a left recursive rule grows to the longest text it reads", {
            SyntaxSchema schema;
            schema.rule("grammar", { ref("expr") });
            schema.rule("expr", {
                ref("expr"), lit("+"), ref("num"),
                T{ .term = { .kind = syntax::Term::CHOICE } },
                ref("num")
            });
            schema.rule("num", { one_or_n(chr({ { '0', '9' } })) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "1+2+3");
            READS(read, "1+2+3")
            qb_assert(read.cst->children.size() == 1)

            // every growth holds the reading below it
            const CST::Node& outer = read.cst->children[0];
            RULE_NODE(outer, "expr", 0, 0, 5)
            qb_assert(outer.children.size() == 3)
            RULE_NODE(outer.children[0], "expr", 0, 0, 3)
            delete read.cst;
        })
    })

    qb_describe("Errors", {

        qb_test("a text which ends too soon says what was required", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("a"), lit("b"), lit("c") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "ab");
            FAILS(read)
            qb_assert(read.cst->children.size() > 0)
            delete read.cst;
        })

        qb_test("a text nothing reads is kept as the error it is", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("ab") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "abz");
            FAILS(read)
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], LITERAL, 0, 0, 2)
            NODE(read.cst->children[1], SYNTAX_ERROR, 0, 2, 3)
            delete read.cst;
        })

        qb_test("a rule which ends inside the text says where it stopped", {
            SyntaxSchema schema;
            schema.rule("grammar", { ref("word"), lit("!") });
            schema.rule("word", { lit("a"), lit("b") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "a!");
            FAILS(read)
            qb_assert(read.cst->children.size() > 0)
            delete read.cst;
        })
    })
})
