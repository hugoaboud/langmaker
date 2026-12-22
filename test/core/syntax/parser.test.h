#pragma once
#include "test.h"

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
/** A term which reads the end of the text, which a grammar writes as `'\0'`. */
static T end_of_text() {
    T out;
    out.term.kind = syntax::Term::END;
    return out;
}

/** A term which reads a stack: what the term read before it is the value of the stack. */
static T stack(const char* name) {
    T out;
    out.term.kind = syntax::Term::STACK;
    out.term.text = name;
    return out;
}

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
    SyntaxSchema& rule(const char* name, const std::vector<T>& body, const bool is_macro = false,
                       const bool is_stack = false, const bool root_permanent = false,
                       const bool terminal = false) {
        const uint32_t from = (uint32_t) terms.size();

        std::vector<std::pair<uint32_t, const T*>> held = {};
        for (const auto& it : body) held.emplace_back(place(it), &it);
        rules.push_back({
            .name = hold(name),
            .from = from,
            .to = (uint32_t) terms.size(),
            .is_macro = is_macro,
            .is_stack = is_stack,
            .root_permanent = root_permanent,
            .terminal = terminal
        });

        for (const auto& [at, node] : held) write(at, *node);
        return *this;
    }

    /** A stack rule: a rule whose value is kept for the terms which name it. */
    SyntaxSchema& stack_rule(const char* name, const std::vector<T>& body, const bool root_permanent = false) {
        return this->rule(name, body, false, true, root_permanent);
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

            const syntax::res_t fails = syntax::parse(grammar, "ab");
            FAILS(fails)
        })

        qb_test("a charmap reads a byte of any of its ranges", {
            SyntaxSchema schema;
            schema.rule("grammar", { chr({ { 'a', 'z' }, { '0', '9' } }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "a");
            READS(read, "a")
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            const syntax::res_t digit = syntax::parse(grammar, "5");
            READS(digit, "5")

            const syntax::res_t fails = syntax::parse(grammar, "-");
            FAILS(fails)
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

            const syntax::res_t fails = syntax::parse(grammar, "1");
            FAILS(fails)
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

            const syntax::res_t fails = syntax::parse(grammar, "a");
            FAILS(fails)
        })

        qb_test("a choice reads the first alternative which matches", {
            SyntaxSchema schema;
            schema.rule("grammar", { alt({ lit("ab"), lit("ac") }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t first = syntax::parse(grammar, "ab");
            READS(first, "ab")
            qb_assert(first.cst->children[0].children.size() == 1)
            NODE(first.cst->children[0].children[0], LITERAL, 0, 0, 2)

            // the second alternative is read when the first one does not match
            const syntax::res_t second = syntax::parse(grammar, "ac");
            READS(second, "ac")
            NODE(second.cst->children[0].children[0], LITERAL, 2, 0, 2)

            const syntax::res_t fails = syntax::parse(grammar, "zz");
            FAILS(fails)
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
        })

        qb_test("a rule written #name reads the text of its terms, and holds no node below it", {
            // `grammar <- word`, `#word <- letter+`: the node of a word is the text of it, and
            // the letters it read are no nodes of the tree
            SyntaxSchema schema;
            schema.rule("grammar", { ref("word") });
            schema.rule("word", { one_or_n(ref("letter")) }, false, false, false, true);
            schema.rule("letter", { chr({ { 'a', 'z' } }) });

            const syntax::res_t read = syntax::parse(schema.grammar(), "abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "word", 0, 0, 3)
            qb_assert(read.cst->children[0].children.size() == 0)
            qb_assert(read.cst->children[0].text("abc") == "abc")
        })

        qb_test("the end of the text is where a rule stops reading", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("a"), end_of_text() });

            const syntax::res_t read = syntax::parse(schema.grammar(), "a");
            READS(read, "a")

            // a text which reads on is not at the end of it
            const syntax::res_t more = syntax::parse(schema.grammar(), "ab");
            FAILS(more)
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

            // a term which read nothing leaves no node
            const syntax::res_t only_b = syntax::parse(grammar, "b");
            READS(only_b, "b")
            qb_assert(only_b.cst->children.size() == 1)
            NODE(only_b.cst->children[0], LITERAL, 1, 0, 1)
        })

        qb_test("a term read one or more times", {
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(chr({ { 'a', 'a' } })) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "aaa");
            READS(read, "aaa")
            // a run of text is one node, which says where the run starts and where it ends
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 3)

            // one or more needs the first reading
            const syntax::res_t fails = syntax::parse(grammar, "b");
            FAILS(fails)
        })

        qb_test("a term read zero or more times", {
            SyntaxSchema schema;
            schema.rule("grammar", { zero_or_n(chr({ { 'a', 'a' } })), lit("b") });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t many = syntax::parse(grammar, "aab");
            READS(many, "aab")
            // the run of the term, and the literal after it
            qb_assert(many.cst->children.size() == 2)
            NODE(many.cst->children[0], LITERAL, 0, 0, 2)
            NODE(many.cst->children[1], LITERAL, 1, 2, 3)

            const syntax::res_t none = syntax::parse(grammar, "b");
            READS(none, "b")
            qb_assert(none.cst->children.size() == 1)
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

            const syntax::res_t fails = syntax::parse(grammar, "b");
            FAILS(fails)
        })

        qb_test("a negation reads when the term does not", {
            SyntaxSchema schema;
            schema.rule("grammar", { negate(lit("b")), chr({ { 'a', 'z' } }) });

            const syntax::Grammar grammar = schema.grammar();
            const syntax::res_t read = syntax::parse(grammar, "a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 1, 0, 1)

            const syntax::res_t fails = syntax::parse(grammar, "b");
            FAILS(fails)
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
            // the expansion, the space after it, the run of the text and the end of the line
            qb_assert(method.children.size() == 4)

            // the node of the macro stays where the method expanded it, and the terms of
            // the macro are below it
            RULE_NODE(method.children[0], "@verb", 0, 21, 25)
            qb_assert(method.children[0].text(text) == "post")
            // the run of the text the macro read is one node of it
            qb_assert(method.children[0].children.size() == 1)
            qb_assert(method.children[0].children[0].text(text) == "post")

            // the method reads on after the expansion, at the term which follows it: the
            // expansion stood for one step of the macro, which read the run of the text
            NODE(method.children[1], LITERAL, 1, 25, 26)
        })

        qb_test("an expansion keeps the node of the macro it reads", {
            // `@macro` and `macro` read the same text, and each keeps the node of the macro
            SyntaxSchema schema;
            schema.rule("grammar", { ref("input"), ref("output") });
            schema.rule("input", { expand("macro", {}) });
            schema.rule("output", { ref("macro") });
            schema.rule("macro", { lit("a"), lit("b") }, true);

            const std::string text = "abab";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
            qb_assert(read.cst->children.size() == 2)

            const CST::Node& input = read.cst->children[0];
            RULE_NODE(input, "input", 0, 0, 2)
            qb_assert(input.children.size() == 1)
            RULE_NODE(input.children[0], "macro", 0, 0, 2)
            qb_assert(input.children[0].children.size() == 2)
            qb_assert(input.children[0].children[0].text(text) == "a")
            qb_assert(input.children[0].children[1].text(text) == "b")

            const CST::Node& output = read.cst->children[1];
            RULE_NODE(output, "output", 1, 2, 4)
            qb_assert(output.children.size() == 1)
            RULE_NODE(output.children[0], "macro", 0, 2, 4)
            qb_assert(output.children[0].children.size() == 2)
            qb_assert(output.children[0].children[0].text(text) == "a")
            qb_assert(output.children[0].children[1].text(text) == "b")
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
        })
    })

    qb_describe("Stacks", {

        qb_test("a stack read where it is empty acts as the terms of it", {
            // nothing is on the stack at a depth 0 term, so each rule reads [a-z]+ and ':'
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("rule")) });
            schema.rule("rule", { stack("stack"), lit(":") });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })) });

            const std::string text = "a:bc:def:";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
            qb_assert(read.cst->children.size() == 3)
        })

        qb_test("a stack keeps the node of the rule it reads", {
            // both the first read of the stack and its value kept from before are below the
            // node of the stack, where the rule wrote it
            SyntaxSchema schema;
            schema.rule("grammar", { ref("rule") });
            schema.rule("rule", { stack("stack"), stack("stack") });
            schema.stack_rule("stack", { lit("a"), lit("b") }, true);

            const std::string text = "abab";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
            qb_assert(read.cst->children.size() == 1)

            const CST::Node& rule = read.cst->children[0];
            RULE_NODE(rule, "rule", 0, 0, 4)
            qb_assert(rule.children.size() == 2)

            RULE_NODE(rule.children[0], "stack", 0, 0, 2)
            qb_assert(rule.children[0].children.size() == 2)
            qb_assert(rule.children[0].children[0].text(text) == "a")
            qb_assert(rule.children[0].children[1].text(text) == "b")

            RULE_NODE(rule.children[1], "stack", 1, 2, 4)
            qb_assert(rule.children[1].children.size() == 1)
            qb_assert(rule.children[1].children[0].text(text) == "ab")
        })

        qb_test("a stack read again grows by what the rule read of it", {
            // the rule below reads what the rule above it read, and then the next letter
            SyntaxSchema schema;
            schema.rule("grammar", { ref("rule") });
            schema.rule("rule", { stack("stack"), lit(":"), optional(ref("rule")) });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })) });

            const std::string text = "a:ab:abc:";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
        })

        qb_test("a stack read again refuses a text it does not grow", {
            SyntaxSchema schema;
            schema.rule("grammar", { ref("rule") });
            schema.rule("rule", { stack("stack"), lit(":"), optional(ref("rule")) });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })) });

            const syntax::res_t read = syntax::parse(schema.grammar(), "a:ab:bab:");
            FAILS(read)
        })

        qb_test("the terms after the sign of a stack read the value before them", {
            // `>>` reads the value the term read before, and then the terms after the sign
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("rule")) });
            schema.rule("rule", { stack("stack"), lit("("), zero_or_n(ref("rule")), lit(")") });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })), lit(">>"), chr({ { '0', '9' } }) });

            const std::string text = "a(a0()a1())b(b0()b1())";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
        })

        qb_test("the terms before the sign of a stack read before the value", {
            // `<<` reads the terms before the sign first, and the value read before after them
            SyntaxSchema schema;
            schema.rule("grammar", { ref("rule") });
            schema.rule("rule", { stack("stack"), lit(":"), optional(ref("rule")) });
            schema.stack_rule("stack", { lit("#"), chr({ { '0', '9' } }), lit("<<"), one_or_n(chr({ { 'a', 'z' } })) });

            const std::string text = "ab:#1ab:#2#1ab:";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
        })

        qb_test("a stack whose first value stays is read again as it is", {
            // `%%` keeps what it read at a depth, so every child of it reads the same value
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("rule")) });
            schema.rule("rule", { stack("stack"), lit("("), zero_or_n(ref("rule")), lit(")") });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })), lit(">>"), chr({ { '0', '9' } }) }, true);

            const std::string text = "a(a0()a0())a(a0()a0())";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
        })

        qb_test("a stack whose first value stays refuses a root which differs from it", {
            // the first value of the stack is kept for the rule which read it, and for the
            // rules written after it at the same depth
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("rule")) });
            schema.rule("rule", { stack("stack"), lit("("), zero_or_n(ref("rule")), lit(")") });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })), lit(">>"), chr({ { '0', '9' } }) }, true);

            const syntax::res_t read = syntax::parse(schema.grammar(), "a(a0())b(b0())");
            FAILS(read)
        })

        qb_test("a stack whose first value stays refuses a child which grew again", {
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("rule")) });
            schema.rule("rule", { stack("stack"), lit("("), zero_or_n(ref("rule")), lit(")") });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })), lit(">>"), chr({ { '0', '9' } }) }, true);

            const syntax::res_t read = syntax::parse(schema.grammar(), "a(a0()a1())b(b0()b1())");
            FAILS(read)
        })

        qb_test("a stack whose first value stays reads a depth again after the ones below it", {
            // `a0` is read after the child of a child, and `a` again where a rule starts
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("rule")) });
            schema.rule("rule", { stack("stack"), lit("("), zero_or_n(ref("rule")), lit(")") });
            schema.stack_rule("stack", { one_or_n(chr({ { 'a', 'z' } })), lit(">>"), chr({ { '0', '9' } }) }, true);

            const std::string text = "a(a0()a0(a00())a0())a(a0()a0())";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
        })

        qb_test("a stack whose first value stays reads a line again where its level is read", {
            // a level is as many `#` as its depth, and the level of a line is read again
            // after the lines below it, so the value of a depth is kept for each of them
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("line")) });
            schema.rule("line", { stack("iden"), ref("name"), lit(":"), ref("value") });
            schema.rule("value", { alt({
                group({ lit("("), zero_or_n(ref("line")), lit(")") }),
                one_or_n(chr({ { '0', '9' } }))
            }) });
            schema.rule("name", { chr({ { 'a', 'z' } }) });
            schema.stack_rule("iden", { zero_or_n(chr({ { ' ', ' ' } })), lit(">>"), lit("#") }, true);

            const std::string text = "x:(#y:(##a:5)#z:3)a:9";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
            // the line of the level 1 is read again after the line of the level 2 read
            qb_assert(read.cst->children.size() == 2)
            qb_assert(read.cst->children[0].rule == "line")
            qb_assert(read.cst->children[0].text(text) == "x:(#y:(##a:5)#z:3)")
        })

        qb_test("a stack whose first value stays reads an indented level again", {
            // a level is one more space of indent than the level above it, and the keys of
            // a level are read again after the keys below them, as a tree of keys is read
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("line")) });
            schema.rule("line", { stack("iden"), ref("name"), lit(":"), ref("value") });
            schema.rule("value", { alt({
                one_or_n(group({ zero_or_n(ref("nl")), ref("line") })),
                group({ zero_or_n(chr({ { ' ', ' ' } })), one_or_n(ref("text")), ref("nl") })
            }) });
            schema.rule("text", { one_or_n(chr({ { ' ', '~' } })) });
            schema.rule("name", { chr({ { 'a', 'z' } }) });
            schema.rule("nl", { chr({ { '\n', '\n' } }) });
            schema.stack_rule("iden", {
                zero_or_n(chr({ { ' ', ' ' } })),
                lit(">>"),
                one_or_n(chr({ { ' ', ' ' } }))
            }, true);

            const std::string text = "x:\n y:\n  a:\n   b:5\n   b:6\n  u:2\n z:3\nl:9\n";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
            // the key of a level is read again after the keys below it, and the indent of
            // the level below it is no part of it
            qb_assert(read.cst->children.size() == 2)
            qb_assert(read.cst->children[0].text(text) == "x:\n y:\n  a:\n   b:5\n   b:6\n  u:2\n z:3\n")
            qb_assert(read.cst->children[1].text(text) == "l:9\n")
        })

        qb_test("a stack whose first value stays keeps it for the rules of a level", {
            // a declaration at a level reads the indent the first declaration of it read,
            // though another rule of the level read the declaration after it
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(alt({ ref("decl"), ref("nl") })) });
            schema.rule("decl", { alt({ ref("axiom_decl"), ref("set_decl") }) });
            schema.rule("axiom_decl", {
                stack("iden"), lit("axiom"), zero_or_n(chr({ { ' ', ' ' } })), ref("name"), lit(":"), ref("nl"), ref("axiom_val")
            });
            schema.rule("axiom_val", { one_or_n(group({ optional(ref("axiom_line")), ref("nl") })) });
            schema.rule("axiom_line", { stack("iden"), lit("let"), zero_or_n(chr({ { ' ', ' ' } })), ref("name") });
            schema.rule("set_decl", { stack("iden"), lit("set"), lit(":"), ref("set_val") });
            schema.rule("set_val", { ref("nl"), zero_or_n(ref("set_prop")) });
            schema.rule("set_prop", { ref("set_attr") });
            schema.rule("set_attr", { stack("iden"), ref("name"), lit(":"), ref("nl") });
            schema.rule("name", { one_or_n(chr({ { 'a', 'z' } })) });
            schema.rule("nl", { lit("\n") });
            schema.stack_rule("iden", {
                zero_or_n(chr({ { ' ', ' ' } })),
                lit(">>"),
                one_or_n(chr({ { ' ', ' ' } }))
            }, true);

            // the second declaration is one the grammar reads by another rule, and it is as
            // indented as the axiom: the stack holds the indent of the level for both
            const syntax::res_t indented = syntax::parse(schema.grammar(), "axiom b:\n  let a\n  schema y:\n    b:\n");
            FAILS(indented)

            // the keys below the declaration are read from the root indent, not from the
            // deeper indent the axiom lines read before it
            const std::string text = "axiom b:\n  let a\nset:\n  b:\n";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
        })

        qb_test("a level a rule read is no level of the rule after it", {
            // a level is as indented as the rule which holds it, so two declarations of a
            // document each grow their own: the level a declaration read is the one its rules
            // read, and a declaration after it grows the levels it holds from its own indent
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("line")) });
            schema.rule("line", { stack("iden"), ref("name"), lit(":"), ref("value") });
            schema.rule("value", { alt({
                one_or_n(group({ zero_or_n(ref("nl")), ref("line") })),
                group({ zero_or_n(chr({ { ' ', ' ' } })), one_or_n(ref("text")), ref("nl") })
            }) });
            schema.rule("text", { one_or_n(chr({ { ' ', '~' } })) });
            schema.rule("name", { chr({ { 'a', 'z' } }) });
            schema.rule("nl", { chr({ { '\n', '\n' } }) });
            schema.stack_rule("iden", {
                zero_or_n(chr({ { ' ', ' ' } })),
                lit(">>"),
                one_or_n(chr({ { ' ', ' ' } }))
            }, true);

            // the level of the first declaration is indented by two, and the one of the
            // declaration after it by one, and the level below each of them by four
            const std::string text = "x:\n  y:\n    a:5\nz:\n y:\n    b:6\n";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
            qb_assert(read.cst->children.size() == 2)
        })

        qb_test("a declaration is read at the indent of the rule which holds it", {
            // a declaration read after a block is read at the indent of the block, and not at
            // the indent the block read for the rules it holds: a level is the level a rule
            // grew, and no level of a rule read after it
            SyntaxSchema schema;
            schema.rule("grammar", { ref("set_decl") });
            schema.rule("set_decl", { stack("iden"), lit("schema"), zero_or_n(chr({ { ' ', ' ' } })), ref("name"), lit(":"), ref("set_val") });
            schema.rule("set_val", { ref("nl"), zero_or_n(ref("set_prop")) });
            schema.rule("set_prop", { alt({ ref("set_attr"), ref("axiom_decl"), ref("set_decl") }) });
            schema.rule("axiom_decl", {
                stack("iden"), lit("axiom"), zero_or_n(chr({ { ' ', ' ' } })), ref("name"), lit(":"), ref("nl"), ref("axiom_val")
            });
            schema.rule("axiom_val", { one_or_n(group({ optional(ref("axiom_line")), ref("nl") })) });
            schema.rule("axiom_line", { stack("iden"), lit("let"), zero_or_n(chr({ { ' ', ' ' } })), ref("name") });
            schema.rule("set_attr", { stack("iden"), ref("name"), lit(":"), ref("nl") });
            schema.rule("name", { one_or_n(chr({ { 'a', 'z' } })) });
            schema.rule("nl", { lit("\n") });
            schema.stack_rule("iden", {
                zero_or_n(chr({ { ' ', ' ' } })),
                lit(">>"),
                one_or_n(chr({ { ' ', ' ' } }))
            }, true);

            // a declaration at the indent of the axiom is a rule of the block it is written in
            const std::string text = "schema q:\n  axiom b:\n    let a\n  schema y:\n    b:\n";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)

            // a declaration at the indent of the line of the axiom is indented deeper than the
            // axiom which holds it, so it is a rule of the block as well: the level it is read
            // at is the one it grew, and not the one the line above it read
            const std::string deeper = "schema q:\n  axiom b:\n    let a\n    schema y:\n      b:\n";
            const syntax::res_t below = syntax::parse(schema.grammar(), deeper);
            READS(below, deeper)
        })

        qb_test("a stack whose first value stays keeps it through the rules of a line", {
            // a line of a block is read by a rule of its own, and the level of the block is
            // read by the rule which reads the line: the line after it reads the level the
            // line before it read, though the rule of it read the level itself
            SyntaxSchema schema;
            schema.rule("grammar", { ref("decl") });
            schema.rule("decl", {
                stack("iden"), lit("axiom"), zero_or_n(chr({ { ' ', ' ' } })), ref("name"), lit(":"), ref("nl"), one_or_n(ref("line"))
            });
            schema.rule("line", { alt({ ref("line_let"), ref("nl") }) });
            schema.rule("line_let", { stack("iden"), lit("let"), zero_or_n(chr({ { ' ', ' ' } })), ref("name") });
            schema.rule("name", { chr({ { 'a', 'z' } }) });
            schema.rule("nl", { lit("\n") });
            schema.stack_rule("iden", {
                zero_or_n(chr({ { ' ', ' ' } })),
                lit(">>"),
                one_or_n(chr({ { ' ', ' ' } }))
            }, true);

            const std::string text = "axiom a:\n  let b\n  let d\n";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)

            // a line indented deeper than the one before it reads no level of the block, which
            // is the one the block read, and not the one the line before it grew
            const syntax::res_t deeper = syntax::parse(schema.grammar(), "axiom a:\n  let b\n   let d\n");
            FAILS(deeper)
        })

        qb_test("a stack a rule read and did not keep leaves no value behind", {
            // a rule which names a stack and reads nothing puts the values of it back as they
            // were, so a rule after it reads the stack as the rule which names it reads one
            SyntaxSchema schema;
            schema.rule("grammar", { ref("decl") });
            schema.rule("decl", { alt({ ref("premise"), ref("alias") }) });
            schema.rule("premise", { stack("iden"), lit("premise"), one_or_n(chr({ { ' ', ' ' } })), ref("name") });
            schema.rule("alias", { ref("monad") });
            schema.rule("monad", {
                stack("iden"), lit("monad"), one_or_n(chr({ { ' ', ' ' } })), ref("name"), lit(":"), ref("blank"), ref("name")
            });
            schema.rule("name", { one_or_n(chr({ { 'a', 'z' } })) });
            schema.rule("blank", { one_or_n(chr({ { ' ', ' ' } })) });
            schema.stack_rule("iden", {
                zero_or_n(chr({ { ' ', ' ' } })),
                lit(">>"),
                one_or_n(chr({ { ' ', ' ' } }))
            }, true);

            // the level of the rule which read nothing is no level of the rule after it, which
            // reads the stack as the first rule of the text does
            const std::string text = "monad print: self";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            READS(read, text)
        })
    })

    qb_describe("Recursion", {

        qb_test("a rule which reads nothing stops growing where it reads no more", {
            // a rule which reads nothing grows by reading itself again, and the recovery of a
            // text it does not read reads it again where it read nothing: the rule grows to
            // the longest text it reads, and it stops where it reads no more of it
            SyntaxSchema schema;
            schema.rule("grammar", { ref("expr"), lit(";") });
            schema.rule("expr", { alt({
                group({ ref("expr"), lit("+"), ref("num") }),
                optional(ref("num"))
            }) });
            schema.rule("num", { one_or_n(chr({ { '0', '9' } })) });

            // the text is read as `1`, and `+` is what the recovery of it reads: a rule which
            // reads nothing grows to the seed it read, and not to a seed of its own
            const syntax::res_t read = syntax::parse(schema.grammar(), "1+");
            FAILS(read)
        })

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
        })
    })

    qb_describe("Errors", {

        qb_test("a text which ends too soon says what was required", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("a"), lit("b"), lit("c") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "ab");
            FAILS(read)
            qb_assert(read.cst->children.size() > 0)
        })

        qb_test("a text nothing reads is kept as the error it is", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("ab") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "abz");
            FAILS(read)
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], LITERAL, 0, 0, 2)
            NODE(read.cst->children[1], SYNTAX_ERROR, 0, 2, 3)
        })

        qb_test("a rule which ends inside the text says where it stopped", {
            SyntaxSchema schema;
            schema.rule("grammar", { ref("word"), lit("!") });
            schema.rule("word", { lit("a"), lit("b") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "a!");
            FAILS(read)
            qb_assert(read.cst->children.size() > 0)
            // what the text wanted is one error: the rule it stopped in and the terms of it
            // after the one it could not read say nothing more of it
            qb_assert(read.errors.size() == 1)
        })

        qb_test("one character nothing reads is one error, where it is", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("cat"), lit("!"), lit("dog") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "cat?dog");
            FAILS(read)
            // the terms after the character the text is not read at are read again, so the
            // one character is one error and the tree of the text holds the rest of it
            qb_assert(read.errors.size() == 1)
            qb_assert(read.errors.front().code == err::CST::UNEXPECTED_TEXT)
            qb_assert(read.errors.front().start == 3)
            qb_assert(read.errors.front().end == 4)
        })

        qb_test("a text which ends too soon is one error at its end", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("ab"), lit("cd") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "ab");
            FAILS(read)
            // nothing is there to be marked: the error is where the text ends
            qb_assert(read.errors.size() == 1)
            qb_assert(read.errors.front().code == err::CST::UNEXPECTED_END)
            qb_assert(read.errors.front().start == 2)
            qb_assert(read.errors.front().end == 2)
        })

        qb_test("a text nothing reads is one error over it", {
            SyntaxSchema schema;
            schema.rule("grammar", { lit("cat") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "bird");
            FAILS(read)
            // a text which is not of the language at all is one node, and one error
            qb_assert(read.errors.size() == 1)
            qb_assert(read.errors.front().start == 0)
            qb_assert(read.errors.front().end == 1)
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], SYNTAX_ERROR, 0, 0, 4)
        })

        qb_test("two characters nothing reads are two errors", {
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(group({ lit("cat"), lit("!"), lit("dog") })) });

            const syntax::res_t read = syntax::parse(schema.grammar(), "cat?dogcat?dog");
            FAILS(read)
            // a text which is not read in two places is two errors, one for each place
            qb_assert(read.errors.size() == 2)
            qb_assert(read.errors[0].start == 3)
            qb_assert(read.errors[1].start == 10)
        })

        qb_test("a character which is not read is one error, and the text after it is read", {
            // a document of four words, and a character nothing reads in the second of them:
            // the text after the character is read as it is, so a document which is being
            // written is not a document of errors
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("word")) });
            schema.rule("word", { chr({ { 'a', 'z' } }), chr({ { '0', '9' } }) });

            const syntax::res_t read = syntax::parse(schema.grammar(), "a1b2c3d4");
            READS(read, "a1b2c3d4")

            // one character which is not read, and no other: the words after it are nodes
            const syntax::res_t broken = syntax::parse(schema.grammar(), "a1b2?3d4");
            FAILS(broken)
            qb_assert(broken.errors.size() == 1)
            qb_assert(broken.errors.front().start == 4)

            // the words before and after the character are the nodes of the tree still
            size_t words = 0;
            for (const CST::Node& one : broken.cst->children) {
                if (one.rule == "word") words++;
            }
            qb_assert(words == 3)
        })

        qb_test("a text which is one character wrong is one error, wherever it is wrong", {
            // a character which is not read says one thing of one place: the terms around it
            // are what follows from it, and a reader is told the character once
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("line")) });
            schema.rule("line", { ref("word"), lit(" = "), ref("word"), lit("\n") });
            schema.rule("word", { one_or_n(chr({ { 'a', 'z' } })) });

            const std::string text = "aa = bb\ncc?? dd\nee = ff\n";
            const syntax::res_t read = syntax::parse(schema.grammar(), text);
            FAILS(read)
            // the two characters which are not read are two errors, and the lines around them
            // are the nodes of the tree
            qb_assert(read.errors.size() <= 2)
            size_t lines = 0;
            for (const CST::Node& one : read.cst->children) {
                if (one.rule == "line" && one.text(text).find('\n') != std::string::npos) lines++;
            }
            qb_assert(lines >= 2)
        })

        qb_test("a text which recovery reads is still a text which is not read", {
            // recovery reads what it can, so a text is not of a language because recovery
            // read the whole of it: the error is what the grammar wanted where it stopped
            SyntaxSchema schema;
            schema.rule("grammar", { lit("ab") });

            const syntax::res_t read = syntax::parse(schema.grammar(), "abab");
            FAILS(read)
            qb_assert(read.errors.size() == 1)
        })

        qb_test("a rule which is not read is a node of that rule, holding the parts of it which are", {
            // `grammar <- decl+` and `decl <- name ' = ' value '\n'`: the declaration which
            // does not end is a node of a declaration, and the ones around it are read as
            // they are, so a document being written is a tree with a hole where it is not read
            SyntaxSchema schema;
            schema.rule("grammar", { one_or_n(ref("decl")) });
            schema.rule("decl", { ref("name"), lit(" = "), ref("value"), lit("\n") });
            schema.rule("name", { chr({ { 'a', 'z' } }) });
            schema.rule("value", { chr({ { 'a', 'z' } }) });

            const syntax::res_t read = syntax::parse(schema.grammar(), "a = b\nc =\nd = e\n");
            FAILS(read)

            // the declarations around the one which is not read are the nodes of the text
            qb_assert(read.cst->children.size() == 4)
            RULE_NODE(read.cst->children[0], "decl", 0, 0, 6)
            RULE_NODE(read.cst->children[3], "decl", 0, 10, 16)

            // the declaration which is not read is a node of a declaration as well, holding
            // the part of it which is read, and saying where it stopped
            RULE_NODE(read.cst->children[1], "decl", 0, 6, 7)
            qb_assert(read.cst->children[1].children.size() == 1)
            RULE_NODE(read.cst->children[1].children[0], "name", 0, 6, 7)
            qb_assert(read.cst->children[1].errors.size() == 1)

            // what no declaration read is the hole between them, and it is what a reader marks
            NODE(read.cst->children[2], SYNTAX_ERROR, 0, 7, 10)
        })

        qb_test("a text which ends where a rule is read keeps the rule it stopped in", {
            // a document which is being written ends where the writer is: the rule the text
            // stops in is a node of that rule, and not a text with no tree at all
            SyntaxSchema schema;
            schema.rule("grammar", { ref("decl"), ref("decl") });
            schema.rule("decl", { ref("name"), lit(" = "), ref("value"), lit("\n") });
            schema.rule("name", { chr({ { 'a', 'z' } }) });
            schema.rule("value", { chr({ { 'a', 'z' } }) });

            const syntax::res_t read = syntax::parse(schema.grammar(), "a = b\nd =");
            FAILS(read)

            // the second declaration is where the text stops, and what it read of it is held
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "decl", 0, 0, 6)
            RULE_NODE(read.cst->children[1], "decl", 1, 6, 7)
            qb_assert(read.cst->children[1].children.size() == 1)
            RULE_NODE(read.cst->children[1].children[0], "name", 0, 6, 7)
        })
    })
})
