#pragma once
#include "../lib/test.h"
#define RUNTIME_GRAMMAR
#include "syntax/parser.h"

/*
    Every test of the notation in test/lang/peg.test.h has its parser here: a grammar is
    set as a parser, which then reads a text it must read into the CST checked below, and
    a text it must not read at all.
*/

// A parser the test writes: the grammar of it, and the CSTs it reads, freed with it
struct ParserTest {
    const std::string def;
    const PEG::res_t peg;
    std::vector<const CST::Node*> csts = {};

    explicit ParserTest(const std::string& def):
        def(def),
        peg(PEG::parse(def)) {}

    ~ParserTest() {
        for (const auto* cst : this->csts) delete cst;
        delete this->peg.grammar;
    }

    /** What the parser reads of a text, kept for the test to check, and to free. */
    syntax::res_t read(const std::string& text) {
        auto grammar = syntax::compile(*this->peg.grammar);
        const syntax::res_t res = syntax::parse(grammar, text);
        this->csts.push_back(res.cst);
        return res;
    }
};

#define READS(RES, TEXT) \
    qb_assert((RES).ok == true) \
    qb_assert((RES).cst->kind == CST::Node::Kind::GRAMMAR) \
    qb_assert((RES).cst->rule == "grammar") \
    qb_assert((RES).cst->text(TEXT) == TEXT)

#define FAILS(RES) qb_assert((RES).ok == false)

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

// The errors a node holds, and the n-th of them by its code and the message it reads as
#define NODE_ERRORS(N, COUNT) qb_assert((N).errors.size() == COUNT)

#define NODE_ERROR(N, NTH, CODE, MESSAGE) \
    qb_assert((N).errors[NTH].code == err::CST::CODE) \
    qb_assert((N).errors[NTH].message() == MESSAGE)

// Three rules a grammar references by name, one byte each
#define RULES_123 "a <- '1'\nb <- '2'\nc <- '3'\n"

qb_suite(syntax_parser, "syntax > parser", {

    qb_describe("Comment", {

        qb_test("a full line comment", {
            ParserTest parser("// comment\ngrammar <- 'a'\n");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("a comment after a rule", {
            ParserTest parser("grammar <- 'a' // trailing\n");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("an indented comment", {
            ParserTest parser("  // indented\ngrammar <- 'a'\n");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("a lone slash '/' is not a comment", {
            ParserTest parser("grammar <- '/' '/' 'x'\n");

            const auto read = parser.read("//x");
            READS(read, "//x")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[2], LITERAL, 2, 2, 3)

            FAILS(parser.read("//y"))
        })

    })

    qb_describe("Rule", {

        qb_test("grammar <- 'a' 'b' 'c'", {
            ParserTest parser("grammar <- 'a' 'b' 'c'");

            const auto read = parser.read("abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[2], LITERAL, 2, 2, 3)

            FAILS(parser.read("ab"))
        })

        qb_test("a rule written twice reads as the last of it", {
            ParserTest parser("grammar <- 'a' rule1\nrule1 <- 'b'\nrule1 <- 'c'");

            const auto read = parser.read("ac");
            READS(read, "ac")
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            RULE_NODE(read.cst->children[1], "rule1", 1, 1, 2)
            qb_assert(read.cst->children[1].children.size() == 1)
            NODE(read.cst->children[1].children[0], LITERAL, 0, 1, 2)

            FAILS(parser.read("ab"))
        })

    })

    qb_describe("Literal", {

        qb_test("grammar <- 'literal'", {
            ParserTest parser("grammar <- 'literal'");

            const auto read = parser.read("literal");
            READS(read, "literal")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 7)

            FAILS(parser.read("litera"))
        })

        qb_test("grammar <- '\\''", {
            ParserTest parser("grammar <- '\\''");

            const auto read = parser.read("'");
            READS(read, "'")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

    })

    qb_describe("CharMap", {

        qb_test("grammar <- [abc]", {
            ParserTest parser("grammar <- [abc]");

            const auto read = parser.read("b");
            READS(read, "b")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("d"))
        })

        qb_test("grammar <- [a-c]", {
            ParserTest parser("grammar <- [a-c]");

            const auto read = parser.read("b");
            READS(read, "b")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("d"))
        })

        qb_test("grammar <- [-c]", {
            ParserTest parser("grammar <- [-c]");

            const auto read = parser.read("-");
            READS(read, "-")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- [a-]", {
            ParserTest parser("grammar <- [a-]");

            const auto read = parser.read("-");
            READS(read, "-")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- [\\n\\t\\r\\0]", {
            ParserTest parser("grammar <- [\\n\\t\\r\\0]");

            const auto read = parser.read("\n");
            READS(read, "\n")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- [\\a]", {
            ParserTest parser("grammar <- [\\a]");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- [\\\\]", {
            ParserTest parser("grammar <- [\\\\]");

            const auto read = parser.read("\\");
            READS(read, "\\")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- [\\[]", {
            ParserTest parser("grammar <- [\\[]");

            const auto read = parser.read("[");
            READS(read, "[")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- [\\]]", {
            ParserTest parser("grammar <- [\\]]");

            const auto read = parser.read("]");
            READS(read, "]")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- [']", {
            ParserTest parser("grammar <- [']");

            const auto read = parser.read("'");
            READS(read, "'")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- [a-c0-4]", {
            ParserTest parser("grammar <- [a-c0-4]");

            const auto read = parser.read("2");
            READS(read, "2")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("5"))
        })

        qb_test("grammar <- [#x20]", {
            ParserTest parser("grammar <- [#x20]");

            const auto read = parser.read(" ");
            READS(read, " ")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- [#x20#x09]", {
            ParserTest parser("grammar <- [#x20#x09]");

            const auto read = parser.read("\t");
            READS(read, "\t")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a"))
        })

    })

    qb_describe("Group", {

        qb_test("grammar <- ('a')", {
            ParserTest parser("grammar <- ('a')");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- ('a' 'b' 'c')", {
            ParserTest parser("grammar <- ('a' 'b' 'c')");

            const auto read = parser.read("abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 3)
            qb_assert(read.cst->children[0].children.size() == 3)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[0].children[2], LITERAL, 2, 2, 3)

            FAILS(parser.read("ab"))
        })

        qb_test("grammar <- ('a' 'b') 'c' 'd'", {
            ParserTest parser("grammar <- ('a' 'b') 'c' 'd'");

            const auto read = parser.read("abcd");
            READS(read, "abcd")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], GROUP, 0, 0, 2)
            qb_assert(read.cst->children[0].children.size() == 2)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[1], LITERAL, 1, 2, 3)
            NODE(read.cst->children[2], LITERAL, 2, 3, 4)

            FAILS(parser.read("abx"))
        })

    })

    qb_describe("Identifier", {

        qb_test("grammar <- rule1", {
            ParserTest parser("grammar <- rule1\nrule1 <- 'a'");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "rule1", 0, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- rule1, the rule written with blanks after it", {
            ParserTest parser("grammar <- rule1   \nrule1 <- 'a'");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "rule1", 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- rule1, the rule written with a line end after it", {
            ParserTest parser("grammar <- rule1\nrule1 <- 'a'\n");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "rule1", 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- rule1 rule3", {
            ParserTest parser("grammar <- rule1 rule3\nrule1 <- 'a'\nrule3 <- 'b'");

            const auto read = parser.read("ab");
            READS(read, "ab")
            qb_assert(read.cst->children.size() == 2)
            RULE_NODE(read.cst->children[0], "rule1", 0, 0, 1)
            RULE_NODE(read.cst->children[1], "rule3", 1, 1, 2)

            FAILS(parser.read("a"))
        })

    })

    qb_describe("Or", {

        qb_test("grammar <- 'a' / 'b'", {
            ParserTest parser("grammar <- 'a' / 'b'");

            const auto first = parser.read("a");
            READS(first, "a")
            qb_assert(first.cst->children.size() == 1)
            NODE(first.cst->children[0], LITERAL, 0, 0, 1)

            const auto second = parser.read("b");
            READS(second, "b")
            qb_assert(second.cst->children.size() == 1)
            NODE(second.cst->children[0], LITERAL, 2, 0, 1)

            FAILS(parser.read("c"))
        })

    })

    qb_describe("Macro", {

        qb_test("@grammar <- [a-z]+", {
            ParserTest parser("@grammar <- [a-z]+");

            const auto read = parser.read("abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 0, 2, 3)

            FAILS(parser.read("1"))
        })

        qb_test("a rule written without the sign is no macro", {
            ParserTest parser("grammar <- [a-z]+");

            const auto read = parser.read("ab");
            READS(read, "ab")
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)

            FAILS(parser.read("1"))
        })

        // an expansion reads the text a macro of that name kept, as the macro rule read it
        qb_test("grammar <- @verb", {
            ParserTest parser("grammar <- verb '\\n' @verb\n@verb <- [a-z]+");

            const auto read = parser.read("ab\nab");
            READS(read, "ab\nab")
            qb_assert(read.cst->children.size() == 4)
            RULE_NODE(read.cst->children[0], "verb", 0, 0, 2)
            qb_assert(read.cst->children[0].children.size() == 2)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[0].children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[1], LITERAL, 1, 2, 3)
            NODE(read.cst->children[2], LITERAL, 0, 3, 4)
            NODE(read.cst->children[3], LITERAL, 0, 4, 5)

            // the text the macro kept is the one the expansion reads
            FAILS(parser.read("ab\ncd"))

            // a macro reads as an expansion only after a rule read it
            ParserTest late("grammar <- @verb\n@verb <- [a-z]+");
            FAILS(late.read("ab"))
        })

        qb_test("grammar <- @verb ' ' [a-z]+", {
            ParserTest parser("grammar <- verb '\\n' @verb ' ' [a-z]+\n@verb <- [a-z]+");

            const auto read = parser.read("post\npost card");
            READS(read, "post\npost card")
            qb_assert(read.cst->children.size() == 11)
            RULE_NODE(read.cst->children[0], "verb", 0, 0, 4)
            NODE(read.cst->children[1], LITERAL, 1, 4, 5)

            // the expansion reads the text the macro kept, a node per character of it
            NODE(read.cst->children[2], LITERAL, 0, 5, 6)
            NODE(read.cst->children[5], LITERAL, 0, 8, 9)

            // the terms after it are numbered after the terms the macro inlined
            NODE(read.cst->children[6], LITERAL, 6, 9, 10)
            NODE(read.cst->children[7], LITERAL, 7, 10, 11)
            NODE(read.cst->children[10], LITERAL, 7, 13, 14)

            FAILS(parser.read("post\ncard"))
        })

        qb_test("grammar <- @verb, with a rule after the expansion", {
            ParserTest parser("grammar <- verb '\\n' @verb rule\n@verb <- [0-9]+\nrule <- ' ' [a-z]+");

            const auto read = parser.read("12\n12 ab");
            READS(read, "12\n12 ab")
            qb_assert(read.cst->children.size() == 5)
            RULE_NODE(read.cst->children[0], "verb", 0, 0, 2)
            NODE(read.cst->children[1], LITERAL, 1, 2, 3)
            NODE(read.cst->children[2], LITERAL, 0, 3, 4)
            NODE(read.cst->children[3], LITERAL, 0, 4, 5)
            // an expansion stands for the terms the macro it read was written with
            RULE_NODE(read.cst->children[4], "rule", 4, 5, 8)

            FAILS(parser.read("12\n34 ab"))
        })

        // a parameter reads what it holds when the macro it is written in is read as a rule
        qb_test("grammar <- {'A'} [ -~] {'B'}", {
            ParserTest parser("@grammar <- {'A'} [ -~] {'B'}");

            const auto read = parser.read("AxB");
            READS(read, "AxB")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[2], GROUP, 2, 2, 3)
            qb_assert(read.cst->children[2].children.size() == 1)
            NODE(read.cst->children[2].children[0], LITERAL, 0, 2, 3)

            FAILS(parser.read("Ax"))
        })

        qb_test("grammar <- {'A'}", {
            ParserTest parser("grammar <- {'A'}");

            const auto read = parser.read("A");
            READS(read, "A")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("B"))
        })

        // the braces after an expansion hold one argument per term
        qb_test("grammar <- @op{[a-z] [a-z]}", {
            ParserTest parser(
                "grammar <- op '\\n' expr\n"
                "@op <- {'A'} [ -~] {'B'}\n"
                "expr <- @op{[a-z] [a-z]} [\\n]"
            );

            const auto read = parser.read("A+B\nq+i\n");
            READS(read, "A+B\nq+i\n")
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "op", 0, 0, 3)
            NODE(read.cst->children[0].children[0], GROUP, 0, 0, 1)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[0].children[2], GROUP, 2, 2, 3)
            NODE(read.cst->children[1], LITERAL, 1, 3, 4)

            RULE_NODE(read.cst->children[2], "expr", 2, 4, 8)
            qb_assert(read.cst->children[2].children.size() == 4)
            // the arguments are read where the parameters of the macro were
            NODE(read.cst->children[2].children[0], LITERAL, 0, 4, 5)
            NODE(read.cst->children[2].children[1], LITERAL, 1, 5, 6)
            NODE(read.cst->children[2].children[2], LITERAL, 2, 6, 7)
            NODE(read.cst->children[2].children[3], LITERAL, 3, 7, 8)

            FAILS(parser.read("A+B\nqi\n"))
        })

        // an argument name ends where the braces around the arguments do
        qb_test("grammar <- @op{verb verb}", {
            ParserTest parser(
                "grammar <- op '\\n' expr\n"
                "@op <- {'A'} [ -~] {'B'}\n"
                "verb <- [a-z]+\n"
                "expr <- @op{verb verb}"
            );

            const auto read = parser.read("A+B\nab+cd");
            READS(read, "A+B\nab+cd")
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "op", 0, 0, 3)
            NODE(read.cst->children[1], LITERAL, 1, 3, 4)

            RULE_NODE(read.cst->children[2], "expr", 2, 4, 9)
            qb_assert(read.cst->children[2].children.size() == 3)
            RULE_NODE(read.cst->children[2].children[0], "verb", 0, 4, 6)
            qb_assert(read.cst->children[2].children[0].children.size() == 2)
            NODE(read.cst->children[2].children[1], LITERAL, 1, 6, 7)
            RULE_NODE(read.cst->children[2].children[2], "verb", 2, 7, 9)

            FAILS(parser.read("A+B\nab-cd"))
        })

        // a group inside the braces is one argument, made of several terms
        qb_test("grammar <- @op{{[a-z] [0-9]} [x]}", {
            ParserTest parser(
                "grammar <- op '\\n' expr\n"
                "@op <- {'A'} [ -~] {'B'}\n"
                "expr <- @op{{[a-z] [0-9]} [x]}"
            );

            const auto read = parser.read("A+B\na1+x");
            READS(read, "A+B\na1+x")
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "op", 0, 0, 3)
            NODE(read.cst->children[1], LITERAL, 1, 3, 4)

            RULE_NODE(read.cst->children[2], "expr", 2, 4, 8)
            qb_assert(read.cst->children[2].children.size() == 3)
            NODE(read.cst->children[2].children[0], GROUP, 0, 4, 6)
            qb_assert(read.cst->children[2].children[0].children.size() == 2)
            NODE(read.cst->children[2].children[0].children[0], LITERAL, 0, 4, 5)
            NODE(read.cst->children[2].children[0].children[1], LITERAL, 1, 5, 6)
            NODE(read.cst->children[2].children[1], LITERAL, 1, 6, 7)
            NODE(read.cst->children[2].children[2], LITERAL, 2, 7, 8)

            FAILS(parser.read("A+B\nab+x"))
        })

    })

    qb_describe("Complex", {

        qb_test("grammar <- 'a' / [b] / ('c'/'d') / e", {
            ParserTest parser("grammar <- 'a' / [b] / ('c'/'d') / e\ne <- 'e'");

            const auto literal = parser.read("a");
            READS(literal, "a")
            qb_assert(literal.cst->children.size() == 1)
            NODE(literal.cst->children[0], LITERAL, 0, 0, 1)

            const auto charmap = parser.read("b");
            READS(charmap, "b")
            qb_assert(charmap.cst->children.size() == 1)
            NODE(charmap.cst->children[0], LITERAL, 2, 0, 1)

            const auto group = parser.read("d");
            READS(group, "d")
            qb_assert(group.cst->children.size() == 1)
            NODE(group.cst->children[0], GROUP, 4, 0, 1)
            qb_assert(group.cst->children[0].children.size() == 1)
            NODE(group.cst->children[0].children[0], LITERAL, 2, 0, 1)

            const auto rule = parser.read("e");
            READS(rule, "e")
            qb_assert(rule.cst->children.size() == 1)
            RULE_NODE(rule.cst->children[0], "e", 6, 0, 1)
            qb_assert(rule.cst->children[0].children.size() == 1)
            NODE(rule.cst->children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("z"))
        })

    })

    qb_describe("Modifier (Literal)", {

        qb_test("grammar <- 'a'?", {
            ParserTest parser("grammar <- 'a'?");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            // an optional term that does not match reads nothing
            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- 'a'? 'b' 'c'?", {
            ParserTest parser("grammar <- 'a'? 'b' 'c'?");

            const auto read = parser.read("b");
            READS(read, "b")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 1, 0, 1)

            FAILS(parser.read("a"))
        })

        qb_test("grammar <- 'a'*", {
            ParserTest parser("grammar <- 'a'*");

            const auto read = parser.read("aaa");
            READS(read, "aaa")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 0, 2, 3)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- 'a'* 'b' 'c'*", {
            ParserTest parser("grammar <- 'a'* 'b' 'c'*");

            const auto read = parser.read("aabcc");
            READS(read, "aabcc")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 1, 2, 3)
            NODE(read.cst->children[3], LITERAL, 2, 3, 4)
            NODE(read.cst->children[4], LITERAL, 2, 4, 5)

            FAILS(parser.read("aac"))
        })

        qb_test("grammar <- 'a'+", {
            ParserTest parser("grammar <- 'a'+");

            const auto read = parser.read("aa");
            READS(read, "aa")
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)

            // one or more reads at least one
            FAILS(parser.read(""))
        })

        qb_test("grammar <- 'a'+ 'b' 'c'+", {
            ParserTest parser("grammar <- 'a'+ 'b' 'c'+");

            const auto read = parser.read("aabcc");
            READS(read, "aabcc")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 1, 2, 3)
            NODE(read.cst->children[3], LITERAL, 2, 3, 4)
            NODE(read.cst->children[4], LITERAL, 2, 4, 5)

            FAILS(parser.read("aab"))
        })

        qb_test("grammar <- 'a'? 'b'* 'c'+", {
            ParserTest parser("grammar <- 'a'? 'b'* 'c'+");

            const auto read = parser.read("abcc");
            READS(read, "abcc")
            qb_assert(read.cst->children.size() == 4)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[2], LITERAL, 2, 2, 3)
            NODE(read.cst->children[3], LITERAL, 2, 3, 4)

            FAILS(parser.read("ab"))
        })

    })

    qb_describe("Modifier (CharMap)", {

        qb_test("grammar <- [abc]?", {
            ParserTest parser("grammar <- [abc]?");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("d"))
        })

        qb_test("grammar <- [a]? [b] [c]?", {
            ParserTest parser("grammar <- [a]? [b] [c]?");

            const auto read = parser.read("b");
            READS(read, "b")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 1, 0, 1)

            FAILS(parser.read("c"))
        })

        qb_test("grammar <- [abc]*", {
            ParserTest parser("grammar <- [abc]*");

            const auto read = parser.read("abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 0, 2, 3)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("d"))
        })

        qb_test("grammar <- [a]* [b] [c]*", {
            ParserTest parser("grammar <- [a]* [b] [c]*");

            const auto read = parser.read("aabcc");
            READS(read, "aabcc")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 1, 2, 3)
            NODE(read.cst->children[3], LITERAL, 2, 3, 4)
            NODE(read.cst->children[4], LITERAL, 2, 4, 5)

            FAILS(parser.read("aac"))
        })

        qb_test("grammar <- [abc]+", {
            ParserTest parser("grammar <- [abc]+");

            const auto read = parser.read("abc");
            READS(read, "abc")
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 0, 2, 3)

            FAILS(parser.read(""))
        })

        qb_test("grammar <- [a]+ [b] [c]+", {
            ParserTest parser("grammar <- [a]+ [b] [c]+");

            const auto read = parser.read("aabcc");
            READS(read, "aabcc")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 1, 2, 3)
            NODE(read.cst->children[3], LITERAL, 2, 3, 4)
            NODE(read.cst->children[4], LITERAL, 2, 4, 5)

            FAILS(parser.read("aab"))
        })

        qb_test("grammar <- [a]? [b]* [c]+", {
            ParserTest parser("grammar <- [a]? [b]* [c]+");

            const auto read = parser.read("abcc");
            READS(read, "abcc")
            qb_assert(read.cst->children.size() == 4)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[2], LITERAL, 2, 2, 3)
            NODE(read.cst->children[3], LITERAL, 2, 3, 4)

            FAILS(parser.read("ab"))
        })

    })

    qb_describe("Modifier (Identifier)", {

        qb_test("grammar <- a?", {
            ParserTest parser("grammar <- a?\n" RULES_123);

            const auto read = parser.read("1");
            READS(read, "1")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "a", 0, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("2"))
        })

        qb_test("grammar <- a? b c?", {
            ParserTest parser("grammar <- a? b c?\n" RULES_123);

            const auto read = parser.read("2");
            READS(read, "2")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "b", 1, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("1"))
        })

        qb_test("grammar <- a*", {
            ParserTest parser("grammar <- a*\n" RULES_123);

            const auto read = parser.read("11");
            READS(read, "11")
            qb_assert(read.cst->children.size() == 2)
            RULE_NODE(read.cst->children[0], "a", 0, 0, 1)
            RULE_NODE(read.cst->children[1], "a", 0, 1, 2)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("2"))
        })

        qb_test("grammar <- a* b c*", {
            ParserTest parser("grammar <- a* b c*\n" RULES_123);

            const auto read = parser.read("11233");
            READS(read, "11233")
            qb_assert(read.cst->children.size() == 5)
            RULE_NODE(read.cst->children[0], "a", 0, 0, 1)
            RULE_NODE(read.cst->children[1], "a", 0, 1, 2)
            RULE_NODE(read.cst->children[2], "b", 1, 2, 3)
            RULE_NODE(read.cst->children[3], "c", 2, 3, 4)
            RULE_NODE(read.cst->children[4], "c", 2, 4, 5)

            FAILS(parser.read("113"))
        })

        qb_test("grammar <- a+", {
            ParserTest parser("grammar <- a+\n" RULES_123);

            const auto read = parser.read("11");
            READS(read, "11")
            qb_assert(read.cst->children.size() == 2)
            RULE_NODE(read.cst->children[0], "a", 0, 0, 1)
            RULE_NODE(read.cst->children[1], "a", 0, 1, 2)

            FAILS(parser.read(""))
        })

        qb_test("grammar <- a+ b c+", {
            ParserTest parser("grammar <- a+ b c+\n" RULES_123);

            const auto read = parser.read("11233");
            READS(read, "11233")
            qb_assert(read.cst->children.size() == 5)
            RULE_NODE(read.cst->children[0], "a", 0, 0, 1)
            RULE_NODE(read.cst->children[1], "a", 0, 1, 2)
            RULE_NODE(read.cst->children[2], "b", 1, 2, 3)
            RULE_NODE(read.cst->children[3], "c", 2, 3, 4)
            RULE_NODE(read.cst->children[4], "c", 2, 4, 5)

            FAILS(parser.read("112"))
        })

        qb_test("grammar <- a? b* c+", {
            ParserTest parser("grammar <- a? b* c+\n" RULES_123);

            const auto read = parser.read("1233");
            READS(read, "1233")
            qb_assert(read.cst->children.size() == 4)
            RULE_NODE(read.cst->children[0], "a", 0, 0, 1)
            RULE_NODE(read.cst->children[1], "b", 1, 1, 2)
            RULE_NODE(read.cst->children[2], "c", 2, 2, 3)
            RULE_NODE(read.cst->children[3], "c", 2, 3, 4)

            FAILS(parser.read("12"))
        })

    })

    qb_describe("Modifier (Group)", {

        qb_test("grammar <- ('a')", {
            ParserTest parser("grammar <- ('a')");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- ('a')?", {
            ParserTest parser("grammar <- ('a')?");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("aa"))
        })

        qb_test("grammar <- ('a')? ('b') ('c')?", {
            ParserTest parser("grammar <- ('a')? ('b') ('c')?");

            const auto read = parser.read("b");
            READS(read, "b")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 1, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("c"))
        })

        qb_test("grammar <- ('a')*", {
            ParserTest parser("grammar <- ('a')*");

            const auto read = parser.read("aa");
            READS(read, "aa")
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            NODE(read.cst->children[1], GROUP, 0, 1, 2)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("b"))
        })

        qb_test("grammar <- ('a')* ('b') ('c')*", {
            ParserTest parser("grammar <- ('a')* ('b') ('c')*");

            const auto read = parser.read("aabcc");
            READS(read, "aabcc")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            NODE(read.cst->children[1], GROUP, 0, 1, 2)
            NODE(read.cst->children[2], GROUP, 1, 2, 3)
            NODE(read.cst->children[3], GROUP, 2, 3, 4)
            NODE(read.cst->children[4], GROUP, 2, 4, 5)

            FAILS(parser.read("aac"))
        })

        qb_test("grammar <- ('a')+", {
            ParserTest parser("grammar <- ('a')+");

            const auto read = parser.read("a");
            READS(read, "a")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)

            FAILS(parser.read(""))
        })

        qb_test("grammar <- ('a')+ ('b') ('c')+", {
            ParserTest parser("grammar <- ('a')+ ('b') ('c')+");

            const auto read = parser.read("aabcc");
            READS(read, "aabcc")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            NODE(read.cst->children[1], GROUP, 0, 1, 2)
            NODE(read.cst->children[2], GROUP, 1, 2, 3)
            NODE(read.cst->children[3], GROUP, 2, 3, 4)
            NODE(read.cst->children[4], GROUP, 2, 4, 5)

            FAILS(parser.read("aab"))
        })

    })

    qb_describe("Modifier (Group + Identifier)", {

        qb_test("grammar <- (a)", {
            ParserTest parser("grammar <- (a)\n" RULES_123);

            const auto read = parser.read("1");
            READS(read, "1")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            RULE_NODE(read.cst->children[0].children[0], "a", 0, 0, 1)
            qb_assert(read.cst->children[0].children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("2"))
        })

        qb_test("grammar <- (a)?", {
            ParserTest parser("grammar <- (a)?\n" RULES_123);

            const auto read = parser.read("1");
            READS(read, "1")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("12"))
        })

        qb_test("grammar <- (a)? (b) (c)?", {
            ParserTest parser("grammar <- (a)? (b) (c)?\n" RULES_123);

            const auto read = parser.read("2");
            READS(read, "2")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 1, 0, 1)
            qb_assert(read.cst->children[0].children.size() == 1)
            RULE_NODE(read.cst->children[0].children[0], "b", 0, 0, 1)

            FAILS(parser.read("3"))
        })

        qb_test("grammar <- (a)*", {
            ParserTest parser("grammar <- (a)*\n" RULES_123);

            const auto read = parser.read("11");
            READS(read, "11")
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            NODE(read.cst->children[1], GROUP, 0, 1, 2)

            const auto empty = parser.read("");
            READS(empty, "")
            qb_assert(empty.cst->children.size() == 0)

            FAILS(parser.read("2"))
        })

        qb_test("grammar <- (a)* (b) (c)*", {
            ParserTest parser("grammar <- (a)* (b) (c)*\n" RULES_123);

            const auto read = parser.read("11233");
            READS(read, "11233")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            NODE(read.cst->children[1], GROUP, 0, 1, 2)
            NODE(read.cst->children[2], GROUP, 1, 2, 3)
            NODE(read.cst->children[3], GROUP, 2, 3, 4)
            NODE(read.cst->children[4], GROUP, 2, 4, 5)

            FAILS(parser.read("113"))
        })

        qb_test("grammar <- (a)+", {
            ParserTest parser("grammar <- (a)+\n" RULES_123);

            const auto read = parser.read("1");
            READS(read, "1")
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)

            FAILS(parser.read(""))
        })

        qb_test("grammar <- (a)+ (b) (c)+", {
            ParserTest parser("grammar <- (a)+ (b) (c)+\n" RULES_123);

            const auto read = parser.read("11233");
            READS(read, "11233")
            qb_assert(read.cst->children.size() == 5)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            NODE(read.cst->children[1], GROUP, 0, 1, 2)
            NODE(read.cst->children[2], GROUP, 1, 2, 3)
            NODE(read.cst->children[3], GROUP, 2, 3, 4)
            NODE(read.cst->children[4], GROUP, 2, 4, 5)

            FAILS(parser.read("112"))
        })

    })

    qb_describe("Left recursion", {

        // a rule that reads itself before reading anything grows to its longest match
        qb_test("a rule that recurses to itself", {
            ParserTest parser("grammar <- grammar '+' 'n' / 'n'");

            const auto read = parser.read("n+n+n");
            READS(read, "n+n+n")
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "grammar", 0, 0, 3)
            NODE(read.cst->children[1], LITERAL, 1, 3, 4)
            NODE(read.cst->children[2], LITERAL, 2, 4, 5)

            // the recursion is the first term, so the sum reads as (? n) + n
            qb_assert(read.cst->children[0].children.size() == 3)
            RULE_NODE(read.cst->children[0].children[0], "grammar", 0, 0, 1)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[0].children[2], LITERAL, 2, 2, 3)
            qb_assert(read.cst->children[0].children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0].children[0], LITERAL, 4, 0, 1)

            FAILS(parser.read("n+"))
            FAILS(parser.read("n+n+"))
        })

        // the cycle goes through another rule: grammar reads x, which reads grammar
        qb_test("a rule that recurses through another", {
            ParserTest parser("grammar <- x\nx <- grammar '+' 'n' / 'n'");

            const auto read = parser.read("n+n+n");
            READS(read, "n+n+n")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "x", 0, 0, 5)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 3, 4)
            NODE(read.cst->children[0].children[2], LITERAL, 2, 4, 5)

            RULE_NODE(read.cst->children[0].children[0], "grammar", 0, 0, 3)
            RULE_NODE(read.cst->children[0].children[0].children[0], "x", 0, 0, 3)
            NODE(read.cst->children[0].children[0].children[0].children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[0].children[0].children[0].children[2], LITERAL, 2, 2, 3)

            // the bottom of the cycle is the alternative that does not recurse
            RULE_NODE(read.cst->children[0].children[0].children[0].children[0], "grammar", 0, 0, 1)
            RULE_NODE(read.cst->children[0].children[0].children[0].children[0].children[0], "x", 0, 0, 1)
            NODE(read.cst->children[0].children[0].children[0].children[0].children[0].children[0], LITERAL, 4, 0, 1)

            FAILS(parser.read("n+"))
        })

        // the cycle is written in one alternative only, so a text may stop before it
        qb_test("a cycle only the first alternative makes", {
            ParserTest parser("grammar <- grammar 'a' / 'b'");

            const auto read = parser.read("baa");
            READS(read, "baa")
            qb_assert(read.cst->children.size() == 2)
            RULE_NODE(read.cst->children[0], "grammar", 0, 0, 2)
            NODE(read.cst->children[1], LITERAL, 1, 2, 3)

            RULE_NODE(read.cst->children[0].children[0], "grammar", 0, 0, 1)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 1, 2)
            qb_assert(read.cst->children[0].children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0].children[0], LITERAL, 3, 0, 1)

            FAILS(parser.read("ab"))
        })

        // the cycle is written inside an optional term, which reads nothing when it does not match
        qb_test("a cycle only an optional term makes", {
            ParserTest parser("grammar <- grammar? 'a' / 'b'");

            const auto read = parser.read("aaaa");
            READS(read, "aaaa")
            qb_assert(read.cst->children.size() == 2)
            RULE_NODE(read.cst->children[0], "grammar", 0, 0, 3)
            NODE(read.cst->children[1], LITERAL, 1, 3, 4)

            RULE_NODE(read.cst->children[0].children[0], "grammar", 0, 0, 2)
            RULE_NODE(read.cst->children[0].children[0].children[0], "grammar", 0, 0, 1)
            NODE(read.cst->children[0].children[0].children[0].children[0], LITERAL, 1, 0, 1)

            FAILS(parser.read(""))
            FAILS(parser.read("aab"))
        })

        // two rules whose cycles run through each other
        qb_test("cycles that run through each other", {
            ParserTest parser("grammar <- e\ne <- f 'e' / 'e'\nf <- e 'f' / 'f'");

            const auto read = parser.read("efefe");
            READS(read, "efefe")
            qb_assert(read.cst->children.size() == 1)
            RULE_NODE(read.cst->children[0], "e", 0, 0, 5)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 4, 5)

            RULE_NODE(read.cst->children[0].children[0], "f", 0, 0, 4)
            NODE(read.cst->children[0].children[0].children[1], LITERAL, 1, 3, 4)
            RULE_NODE(read.cst->children[0].children[0].children[0], "e", 0, 0, 3)
            NODE(read.cst->children[0].children[0].children[0].children[1], LITERAL, 1, 2, 3)
            RULE_NODE(read.cst->children[0].children[0].children[0].children[0], "f", 0, 0, 2)
            RULE_NODE(read.cst->children[0].children[0].children[0].children[0].children[0], "e", 0, 0, 1)
            NODE(read.cst->children[0].children[0].children[0].children[0].children[0].children[0], LITERAL, 3, 0, 1)

            // a text of an odd length has no derivation here, and the cycle must not spin
            FAILS(parser.read("efef"))
        })

        // a cycle that never reads anything has no fixed point: it ends as a mismatch
        qb_test("a cycle that reads nothing ends", {
            ParserTest parser("grammar <- grammar");

            FAILS(parser.read("a"))
            FAILS(parser.read(""))
        })

        // A B C D reads as ((A B) C) D: the recursion holds what came before it
        qb_test("a sequence of terms associates to the left", {
            ParserTest parser("grammar <- grammar ' ' item / item\nitem <- [a-z]");

            const auto read = parser.read("a b c d");
            READS(read, "a b c d")
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "grammar", 0, 0, 5)
            NODE(read.cst->children[1], LITERAL, 1, 5, 6)
            RULE_NODE(read.cst->children[2], "item", 2, 6, 7)

            qb_assert(read.cst->children[0].children.size() == 3)
            RULE_NODE(read.cst->children[0].children[0], "grammar", 0, 0, 3)
            NODE(read.cst->children[0].children[1], LITERAL, 1, 3, 4)
            RULE_NODE(read.cst->children[0].children[2], "item", 2, 4, 5)
            NODE(read.cst->children[0].children[2].children[0], LITERAL, 0, 4, 5)

            qb_assert(read.cst->children[0].children[0].children.size() == 3)
            RULE_NODE(read.cst->children[0].children[0].children[0], "grammar", 0, 0, 1)
            NODE(read.cst->children[0].children[0].children[1], LITERAL, 1, 1, 2)
            RULE_NODE(read.cst->children[0].children[0].children[2], "item", 2, 2, 3)

            // the innermost node is the item the whole tree starts with
            qb_assert(read.cst->children[0].children[0].children[0].children.size() == 1)
            RULE_NODE(read.cst->children[0].children[0].children[0].children[0], "item", 4, 0, 1)
            NODE(read.cst->children[0].children[0].children[0].children[0].children[0], LITERAL, 0, 0, 1)

            FAILS(parser.read("a b c "))
        })

        // a rule that recurses on its last term nests to the right
        qb_test("a rule that recurses on the right associates to the right", {
            ParserTest parser("grammar <- item '^' grammar / item\nitem <- [a-z]");

            const auto read = parser.read("a^b^c");
            READS(read, "a^b^c")
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "item", 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            RULE_NODE(read.cst->children[2], "grammar", 2, 2, 5)
            NODE(read.cst->children[2].children[1], LITERAL, 1, 3, 4)
            RULE_NODE(read.cst->children[2].children[2], "grammar", 2, 4, 5)
            RULE_NODE(read.cst->children[2].children[2].children[0], "item", 4, 4, 5)

            FAILS(parser.read("a^b^"))
        })

        // the same rule on both sides of a term nests to the right, as PEG reads it
        qb_test("a rule that recurses on both sides nests to the right", {
            ParserTest parser("grammar <- grammar '^' grammar / item\nitem <- [a-z]");

            const auto read = parser.read("a^b^c");
            READS(read, "a^b^c")
            qb_assert(read.cst->children.size() == 3)
            RULE_NODE(read.cst->children[0], "grammar", 0, 0, 1)
            RULE_NODE(read.cst->children[0].children[0], "item", 4, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            RULE_NODE(read.cst->children[2], "grammar", 2, 2, 5)
            NODE(read.cst->children[2].children[1], LITERAL, 1, 3, 4)
            RULE_NODE(read.cst->children[2].children[2], "grammar", 2, 4, 5)
            RULE_NODE(read.cst->children[2].children[2].children[0], "item", 4, 4, 5)

            FAILS(parser.read("a^^b"))
        })

    })

    qb_describe("Error recovery", {

        // a required term the text does not have: the rule says so, and reading goes on
        qb_test("a term the text does not have", {
            ParserTest parser("grammar <- 'a' 'b'");

            const auto read = parser.read("ax");
            qb_assert(read.ok == false)
            NODE_ERRORS(*read.cst, 1)
            NODE_ERROR(*read.cst, 0, REQUIRED_TERM, "'b' is required")
            qb_assert(read.cst->child_has_error == true)

            // what the text does have is still in the tree, and what is left is an error node
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], SYNTAX_ERROR, 0, 1, 2)

            // the text nothing reads says why nothing read it
            NODE_ERRORS(read.cst->children[1], 3)
            NODE_ERROR(read.cst->children[1], 0, UNEXPECTED_TEXT, "Unexpected text, nothing in the grammar reads it here")
            NODE_ERROR(read.cst->children[1], 1, REQUIRED_TERM, "'a' is required")
            NODE_ERROR(read.cst->children[1], 2, REQUIRED_TERM, "'b' is required")

            // the errors of the tree are the ones the parse reports
            qb_assert(read.errors.size() == 4)
            qb_assert(read.errors[0].code == err::CST::REQUIRED_TERM)
        })

        // the text ends where a term was still to come: the rule stopped, it was not read
        qb_test("the text ends inside the rule", {
            ParserTest parser("grammar <- 'a' 'b'");

            const auto read = parser.read("a");
            qb_assert(read.ok == false)
            NODE_ERRORS(*read.cst, 2)
            NODE_ERROR(*read.cst, 0, REQUIRED_TERM, "'b' is required")
            NODE_ERROR(*read.cst, 1, PARSING_STOPPED, "Parsing stopped here, the grammar is incomplete")

            // nothing was left unread, so no error node holds text
            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
        })

        // nothing of the grammar reads the text at all
        qb_test("nothing of the grammar reads the text", {
            ParserTest parser("grammar <- 'a'");

            const auto read = parser.read("x");
            qb_assert(read.ok == false)
            NODE_ERRORS(*read.cst, 1)
            NODE_ERROR(*read.cst, 0, PARSING_FAILED, "Parsing failed")

            qb_assert(read.cst->children.size() == 1)
            NODE(read.cst->children[0], SYNTAX_ERROR, 0, 0, 1)
            NODE_ERRORS(read.cst->children[0], 2)
            NODE_ERROR(read.cst->children[0], 0, UNEXPECTED_TEXT, "Unexpected text, nothing in the grammar reads it here")
            NODE_ERROR(read.cst->children[0], 1, REQUIRED_TERM, "'a' is required")
        })

        // the tree covers the whole text: an error does not end the reading
        qb_test("the parse goes on after an error", {
            ParserTest parser("grammar <- 'a'");

            const auto read = parser.read("aXa");
            qb_assert(read.ok == false)
            qb_assert(read.cst->start == 0)
            qb_assert(read.cst->end == 3)
            qb_assert(read.cst->children.size() == 3)
            NODE(read.cst->children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], SYNTAX_ERROR, 0, 1, 2)
            NODE(read.cst->children[2], LITERAL, 0, 2, 3)
            NODE_ERROR(read.cst->children[1], 0, UNEXPECTED_TEXT, "Unexpected text, nothing in the grammar reads it here")
        })

        // the error is held by the node of the rule that required the term, not by its parents
        qb_test("the innermost rule holds the error", {
            ParserTest parser("grammar <- item ':' item\nitem <- [a-z]+");

            const auto read = parser.read("ab:1");
            qb_assert(read.ok == false)
            NODE_ERRORS(*read.cst, 0)
            qb_assert(read.cst->child_has_error == true)
            qb_assert(read.cst->children.size() == 4)
            RULE_NODE(read.cst->children[0], "item", 0, 0, 2)

            // the second item could not be read, and says which characters it needed
            RULE_NODE(read.cst->children[2], "item", 2, 3, 3)
            NODE_ERRORS(read.cst->children[2], 1)
            NODE_ERROR(read.cst->children[2], 0, REQUIRED_TERM, "[a-z] is required")
            qb_assert(read.cst->children[2].child_has_error == false)

            NODE(read.cst->children[3], SYNTAX_ERROR, 0, 3, 4)
        })

        // a group holds the errors of its own terms
        qb_test("a group holds the error of its terms", {
            ParserTest parser("grammar <- ('a' 'b')");

            const auto read = parser.read("ax");
            qb_assert(read.ok == false)
            qb_assert(read.cst->children.size() == 2)
            NODE(read.cst->children[0], GROUP, 0, 0, 1)
            NODE_ERRORS(read.cst->children[0], 1)
            NODE_ERROR(read.cst->children[0], 0, REQUIRED_TERM, "'b' is required")
            qb_assert(read.cst->children[0].children.size() == 1)
            NODE(read.cst->children[0].children[0], LITERAL, 0, 0, 1)
            NODE(read.cst->children[1], SYNTAX_ERROR, 0, 1, 2)
        })

        // a run of text nothing reads is one node, and the reading goes on after it
        qb_test("a run of text nothing reads is one error", {
            ParserTest parser("grammar <- line+\nline <- 'x' '\\n'");

            const auto read = parser.read("x\nxy\nx\n");
            qb_assert(read.ok == false)
            qb_assert(read.cst->children.size() == 5)
            RULE_NODE(read.cst->children[0], "line", 0, 0, 2)
            NODE(read.cst->children[1], SYNTAX_ERROR, 0, 2, 4)
            NODE_ERRORS(read.cst->children[1], 1)
            NODE_ERROR(read.cst->children[1], 0, UNEXPECTED_TEXT, "Unexpected text, nothing in the grammar reads it here")

            // the line that starts after the bad text is read, and so is the last one
            RULE_NODE(read.cst->children[2], "line", 0, 4, 5)
            RULE_NODE(read.cst->children[3], "line", 0, 5, 7)
            RULE_NODE(read.cst->children[4], "line", 0, 7, 7)
            NODE_ERROR(read.cst->children[4], 2, PARSING_STOPPED, "Parsing stopped here, the line is incomplete")
        })

        // a left recursive rule still grows with the errors of what it could not read
        qb_test("left recursion keeps the errors of what it could not read", {
            ParserTest parser("grammar <- grammar '+' 'n' / 'n'");

            const auto read = parser.read("n+n+x");
            qb_assert(read.ok == false)
            qb_assert(read.cst->end == 5)
            qb_assert(read.cst->children.size() == 4)
            RULE_NODE(read.cst->children[0], "grammar", 0, 0, 1)
            NODE(read.cst->children[1], LITERAL, 1, 1, 2)
            NODE(read.cst->children[2], LITERAL, 2, 2, 3)

            // the text the rule could not read holds why it could not
            NODE(read.cst->children[3], SYNTAX_ERROR, 0, 3, 5)
            NODE_ERRORS(read.cst->children[3], 4)
            NODE_ERROR(read.cst->children[3], 0, UNEXPECTED_TEXT, "Unexpected text, nothing in the grammar reads it here")
            NODE_ERROR(read.cst->children[3], 1, REQUIRED_TERM, "grammar is required")
            NODE_ERROR(read.cst->children[3], 2, REQUIRED_TERM, "'n' is required")
            NODE_ERROR(read.cst->children[3], 3, REQUIRED_TERM, "'+' is required")
        })

    })

})
