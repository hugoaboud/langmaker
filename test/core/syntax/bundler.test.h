#pragma once
#include "test.h"

#include "core/syntax/bundler.h"
#include "core/syntax/schema.h"

#include <deque>
#include <string>
#include <utility>
#include <vector>

using namespace langmaker;

/*
    The bundler writes the tables of a syntax schema as the code of a parser, so every test
    here builds a schema by hand, writes it, and reads the code which was written: no peg is
    read anywhere, as the bundler reads the tables a compiler made, not a grammar.
*/

namespace syntax_bundler_test {

    /** The tables of a schema, built a term and a rule at a time. */
    struct Schema {

        /** The text of the terms, kept where a growing list cannot move it. */
        std::deque<std::string> texts = {};

        /** The ranges of the charmaps, kept where a growing list cannot move them. */
        std::deque<syntax::Range> ranges = {};

        std::vector<syntax::Term> terms = {};
        std::vector<syntax::Rule> rules = {};

        const char* hold(const std::string& text) {
            this->texts.push_back(text);
            return this->texts.back().c_str();
        }

        /** Writes a term of the list, and says what place it took in it. */
        uint32_t term(const syntax::Term::Kind kind, const std::string& text = "") {
            syntax::Term out = {};
            out.kind = kind;
            if (text.empty() == false) out.text = this->hold(text);

            const uint32_t at = (uint32_t) this->terms.size();
            this->terms.push_back(out);
            return at;
        }

        /** Writes a term which reads a charmap, one range for each pair of characters. */
        uint32_t charmap(const std::vector<std::pair<char, char>>& list) {
            const uint32_t from = (uint32_t) this->ranges.size();
            for (const auto& one : list) this->ranges.push_back({ (uint8_t) one.first, (uint8_t) one.second });

            const uint32_t at = this->term(syntax::Term::CHARMAP);
            this->terms[at].ranges = &this->ranges[from];
            this->terms[at].range_count = (uint32_t) list.size();
            return at;
        }

        /** Writes a term which holds the terms of a range of the list, written after it. */
        uint32_t holding(const syntax::Term::Kind kind, const uint32_t from, const uint32_t to) {
            const uint32_t at = this->term(kind);
            this->terms[at].from = from;
            this->terms[at].to = to;
            return at;
        }

        /** The term at a place of the list, to say what it reads with. */
        syntax::Term& at(const uint32_t place) {
            return this->terms[place];
        }

        void rule(const std::string& name, const uint32_t from, const uint32_t to, const bool is_macro = false,
                  const bool is_stack = false, const bool root_permanent = false,
                  const bool terminal = false) {
            this->rules.push_back({
                .name = this->hold(name),
                .from = from,
                .to = to,
                .is_macro = is_macro,
                .is_stack = is_stack,
                .root_permanent = root_permanent,
                .terminal = terminal
            });
        }

        /** The tables, as the view a bundler reads: they live as long as the schema does. */
        syntax::Grammar grammar() const {
            return {
                .terms = this->terms.data(),
                .rules = this->rules.data(),
                .rule_count = (uint32_t) this->rules.size()
            };
        }
    };

    /** Whether the code which was written holds a text. */
    bool holds(const std::string& code, const std::string& text) {
        return code.find(text) != std::string::npos;
    }

    /** The code of the parser a schema was written as, or nothing when it was refused. */
    std::string written(const Schema& schema, const char* name = "test") {
        const syntax::bundler::res_t parser = syntax::write_syntax_parser(name, schema.grammar());
        if (!parser.ok) return "";
        return parser.parser;
    }
}

using namespace syntax_bundler_test;

qb_suite(syntax_bundler, "syntax > bundler", {

    qb_describe("The code of a parser", {

        qb_test("the code is the one of a header, in a namespace of its own", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(code.empty() == false)
            qb_assert(holds(code, "// The parser of a grammar, write by langmaker: do not edit."))
            qb_assert(holds(code, "#include \"langmaker.h\""))
            qb_assert(holds(code, "using namespace langmaker;"))
            qb_assert(holds(code, "namespace test {"))
        })

        qb_test("the parser reads a document from the tables it holds", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, "inline const syntax::Grammar& grammar() { return GRAMMAR; }"))
            qb_assert(holds(code, "inline const syntax::res_t parse(std::string input, syntax::Context context = {}) {"))
            qb_assert(holds(code, "return syntax::parse(GRAMMAR, std::move(input), std::move(context));"))
        })
    })

    qb_describe("Terms", {

        qb_test("a literal is written with the text it reads", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "abc");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, ".kind = syntax::Term::LITERAL"))
            qb_assert(holds(code, ".text = \"abc\""))
        })

        qb_test("a term which reads a stack is written as one", {
            Schema schema;
            schema.term(syntax::Term::STACK, "stack");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, ".kind = syntax::Term::STACK"))
            qb_assert(holds(code, ".text = \"stack\""))
        })

        qb_test("a text is written as the string of the language", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a\"b\\c\nd\te\rf");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, ".text = \"a\\\"b\\\\c\\nd\\te\\rf\""))
        })

        qb_test("the ranges of a charmap are written before the terms", {
            Schema schema;
            schema.charmap({ { 'a', 'z' }, { '0', '9' } });
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, "const syntax::Range GRAMMAR_RANGES[] = {"))
            qb_assert(holds(code, "{ .from = 97, .to = 122 },"))
            qb_assert(holds(code, "{ .from = 48, .to = 57 },"))
            qb_assert(holds(code, ".ranges = GRAMMAR_RANGES + 0, .range_count = 2,"))
        })

        qb_test("each charmap points at the ranges it wrote", {
            Schema schema;
            schema.charmap({ { 'a', 'z' } });
            schema.charmap({ { '0', '9' }, { '_', '_' } });
            schema.rule("grammar", 0, 2);

            const std::string code = written(schema);
            qb_assert(holds(code, ".ranges = GRAMMAR_RANGES + 0, .range_count = 1,"))
            qb_assert(holds(code, ".ranges = GRAMMAR_RANGES + 1, .range_count = 2,"))
        })

        qb_test("a term which reads no charmap reads no range", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, ".ranges = nullptr, .range_count = 0,"))
            // the table is written even when no charmap is, so the code compiles
            qb_assert(holds(code, "{ .from = 0, .to = 0 },"))
        })

        qb_test("a rule written by name keeps the name of it", {
            Schema schema;
            schema.term(syntax::Term::RULE, "digit");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, ".kind = syntax::Term::RULE"))
            qb_assert(holds(code, ".text = \"digit\""))
        })

        qb_test("a group holds the place of the terms written after it", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.holding(syntax::Term::GROUP, 2, 4);
            schema.term(syntax::Term::LITERAL, "b");
            schema.term(syntax::Term::LITERAL, "c");
            schema.rule("grammar", 0, 4);

            const std::string code = written(schema);
            qb_assert(holds(code, ".kind = syntax::Term::GROUP"))
            qb_assert(holds(code, ".from = 2, .to = 4 }"))
        })

        qb_test("a macro and the parameters of it", {
            Schema schema;
            schema.holding(syntax::Term::MACRO, 1, 2);
            schema.holding(syntax::Term::PARAMETER, 2, 3);
            schema.term(syntax::Term::LITERAL, "x");
            schema.rule("grammar", 0, 3);

            const std::string code = written(schema);
            qb_assert(holds(code, ".kind = syntax::Term::MACRO"))
            qb_assert(holds(code, ".kind = syntax::Term::PARAMETER"))
        })

        qb_test("a choice between the terms of a group", {
            Schema schema;
            schema.term(syntax::Term::CHOICE);
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, ".kind = syntax::Term::CHOICE"))
        })
    })

    qb_describe("Predicates and modifiers", {

        qb_test("the predicate a term is read with", {
            Schema schema;
            schema.at(schema.term(syntax::Term::LITERAL, "a")).predicate = syntax::Term::AND;
            schema.at(schema.term(syntax::Term::LITERAL, "b")).predicate = syntax::Term::NOT;
            schema.rule("grammar", 0, 2);

            const std::string code = written(schema);
            qb_assert(holds(code, ".predicate = syntax::Term::AND"))
            qb_assert(holds(code, ".predicate = syntax::Term::NOT"))
        })

        qb_test("the modifier a term is read with", {
            Schema schema;
            schema.at(schema.term(syntax::Term::LITERAL, "a")).modifier = syntax::Term::OPTIONAL;
            schema.at(schema.term(syntax::Term::LITERAL, "b")).modifier = syntax::Term::ZERO_OR_N;
            schema.at(schema.term(syntax::Term::LITERAL, "c")).modifier = syntax::Term::ONE_OR_N;
            schema.rule("grammar", 0, 3);

            const std::string code = written(schema);
            qb_assert(holds(code, ".modifier = syntax::Term::OPTIONAL"))
            qb_assert(holds(code, ".modifier = syntax::Term::ZERO_OR_N"))
            qb_assert(holds(code, ".modifier = syntax::Term::ONE_OR_N"))
        })

        qb_test("a term read once, with no predicate", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, ".predicate = syntax::Term::NONE"))
            qb_assert(holds(code, ".modifier = syntax::Term::ONCE"))
        })
    })

    qb_describe("Rules", {

        qb_test("every rule of the schema is written", {
            Schema schema;
            schema.term(syntax::Term::RULE, "digit");
            schema.rule("grammar", 0, 1);
            schema.term(syntax::Term::LITERAL, "0");
            schema.rule("digit", 1, 2);

            const std::string code = written(schema);
            qb_assert(holds(code, "const syntax::Rule GRAMMAR_RULES[] = {"))
            qb_assert(holds(code, "{ .name = \"grammar\", .from = 0, .to = 1, .is_macro = false, .is_stack = false, .root_permanent = false, .terminal = false },"))
            qb_assert(holds(code, "{ .name = \"digit\", .from = 1, .to = 2, .is_macro = false, .is_stack = false, .root_permanent = false, .terminal = false },"))
            qb_assert(holds(code, ".rule_count = 2u,"))
        })

        qb_test("a rule declared as a macro is written as one", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);
            schema.term(syntax::Term::LITERAL, "b");
            schema.rule("@verb", 1, 2, true);

            const std::string code = written(schema);
            qb_assert(holds(code, "{ .name = \"@verb\", .from = 1, .to = 2, .is_macro = true, .is_stack = false, .root_permanent = false, .terminal = false },"))
        })

        qb_test("a rule written #name is written as one, and reads no node below it", {
            Schema schema;
            schema.term(syntax::Term::RULE, "digit");
            schema.rule("grammar", 0, 1);
            schema.charmap({ { '0', '9' } });
            schema.rule("digit", 1, 2, false, false, false, true);

            const std::string code = written(schema);
            qb_assert(holds(code, "{ .name = \"digit\", .from = 1, .to = 2, .is_macro = false, .is_stack = false, .root_permanent = false, .terminal = true },"))
            // the code of a rule which reads no node below it reads no node of the terms of it
            qb_assert(holds(code, "bool alts_1_2(syntax::Parser& p, size_t& it, uint32_t& index) {"))
            qb_assert(holds(code, "const syntax::Parser::NoCollect no_collect(p);"))
        })

        qb_test("a rule declared as a stack is written as one", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);
            schema.term(syntax::Term::LITERAL, "b");
            schema.rule("stack", 1, 2, false, true, true);

            const std::string code = written(schema);
            qb_assert(holds(code, "{ .name = \"stack\", .from = 1, .to = 2, .is_macro = false, .is_stack = true, .root_permanent = true, .terminal = false },"))
        })

        qb_test("the grammar table reads the tables which were written", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema);
            qb_assert(holds(code, "const syntax::Grammar GRAMMAR = {"))
            qb_assert(holds(code, ".terms = GRAMMAR_TERMS,"))
            qb_assert(holds(code, ".rules = GRAMMAR_RULES,"))
            qb_assert(holds(code, ".rule_count = 1u,"))
        })

        qb_test("the name of the schema names the namespace of the parser", {
            Schema schema;
            schema.term(syntax::Term::LITERAL, "a");
            schema.rule("grammar", 0, 1);

            const std::string code = written(schema, "peg");
            qb_assert(holds(code, "namespace peg {"))
        })
    })
})
