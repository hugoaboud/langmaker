#pragma once

#include "schema.h"

#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "peg.h"

/*
    Syntax : Compiler

    Compiles the ast of a PEG into the tables a parser reads: every term of every rule and
    of every group takes a place in one list, so a rule and a group are a range of it. The
    terms of a rule are kept together, and the terms of the groups inside it follow them,
    which is the order the parser reads them in.

    The ast is the one the generated parser of the notation holds: a `Definition` for each
    rule of the grammar, and a `Term` for each term of them, whose content is one of a
    literal, a charmap, a macro call, or a rule written by name.
*/

namespace langmaker::syntax {

    /** A term as the ast writes it: the term, the text and the ranges it points at. */
    struct Written {
        Term term = {};
        std::string text = {};
        std::vector<Range> ranges = {};
        std::vector<Written> inner = {};
    };

    /**
        The tables a grammar is compiled into, and what they point at: they live as long as
        the compiler does, so the grammar of them is a view, and is not copied.
    */
    struct Compiler {

        std::deque<std::string> texts = {};
        std::deque<Range> ranges = {};
        std::vector<Term> terms = {};
        std::vector<Rule> rules = {};

        const char* hold(const std::string& text) {
            texts.push_back(text);
            return texts.back().c_str();
        }

        /** The predicate a term is read with, as the ast names the branch of it. */
        static Term::Predicate predicate_of(const peg::Term::Predicate predicate) {
            switch (predicate) {
                case peg::Term::Predicate::AND: return Term::AND;
                case peg::Term::Predicate::NOT: return Term::NOT;
                case peg::Term::Predicate::NONE: break;
            }
            return Term::NONE;
        }

        /** The modifier a term is read with, as the ast names the branch of it. */
        static Term::Modifier modifier_of(const peg::Term::Modifier modifier) {
            switch (modifier) {
                case peg::Term::Modifier::OPTIONAL: return Term::OPTIONAL;
                case peg::Term::Modifier::ZERO_OR_N: return Term::ZERO_OR_N;
                case peg::Term::Modifier::ONE_OR_N: return Term::ONE_OR_N;
                case peg::Term::Modifier::NONE: break;
            }
            return Term::ONCE;
        }

        /** The bytes a literal or a charmap reads: the quotes or the brackets around it are
            not part of it, and an escape stands for the byte it names. */
        static std::string delimited(const std::string& text) {
            if (text.size() < 2) return text;

            const char first = text.front();
            const char last = text.back();
            const bool quoted = (first == '\'' && last == '\'') || (first == '"' && last == '"');
            const bool bracketed = first == '[' && last == ']';
            if (!quoted && !bracketed) return text;

            std::string out = {};
            for (size_t at = 1; at + 1 < text.size(); at++) {
                if (text[at] != '\\') { out += text[at]; continue; }

                // an escape stands for the byte it names, and not for the two characters
                at++;
                if (at + 1 > text.size()) break;
                switch (text[at]) {
                    case 'n': out += '\n'; break;
                    case 't': out += '\t'; break;
                    case 'r': out += '\r'; break;
                    case '0': out += '\0'; break;
                    default: out += text[at]; break;
                }
            }
            return out;
        }

        /** The ranges of a charmap: a range is written between the two characters it holds. */
        static std::vector<Range> ranges_of(const std::string& text) {
            std::vector<Range> out = {};
            for (size_t at = 0; at < text.size(); at++) {
                if (at + 2 < text.size() && text[at + 1] == '-') {
                    out.push_back({ (uint8_t) text[at], (uint8_t) text[at + 2] });
                    at += 2;
                    continue;
                }
                out.push_back({ (uint8_t) text[at], (uint8_t) text[at] });
            }
            return out;
        }

        /** The choice which stands between two alternatives, as the parser reads one end. */
        Written choice() const {
            Written out;
            out.term.kind = Term::CHOICE;
            return out;
        }

        /** The terms of the alternatives a node of the ast holds, with the choices between
            them: a rule and a group are read as the alternatives they are written in. */
        void written_in(const std::vector<peg::Alternative*>& alternatives, const std::string& input, std::vector<Written>& out) {
            bool first = true;
            for (const peg::Alternative* one : alternatives) {
                if (one == nullptr) continue;
                if (!first) out.push_back(choice());
                first = false;

                for (const peg::Term* term : one->terms) {
                    if (term != nullptr) out.push_back(written(*term, input));
                }
            }
        }

        /** What a term of the ast reads, and what it holds, as a term of the tables. */
        Written written(const peg::Term& node, const std::string& input) {
            Written out;
            out.term.predicate = predicate_of(node.predicate);
            out.term.modifier = modifier_of(node.modifier);

            switch (node.kind) {
                // a group holds the terms written inside it, and reads nothing of its own
                case peg::Term::Kind::GROUP: {
                    out.term.kind = Term::GROUP;
                    this->written_in(node.alternatives, input, out.inner);
                    return out;
                }
                case peg::Term::Kind::LITERAL: {
                    const auto* literal = dynamic_cast<const peg::Literal*>(node.content);
                    out.term.kind = Term::LITERAL;
                    out.text = literal == nullptr ? "" : delimited(literal->value.text(input));
                    return out;
                }
                case peg::Term::Kind::CHARMAP: {
                    const auto* charmap = dynamic_cast<const peg::Charmap*>(node.content);
                    out.term.kind = Term::CHARMAP;
                    out.ranges = charmap == nullptr ? std::vector<Range>() : ranges_of(delimited(charmap->value.text(input)));
                    return out;
                }
                case peg::Term::Kind::MACRO:
                case peg::Term::Kind::RULE:
                    break;
            }

            if (const auto* macro = dynamic_cast<const peg::Macro*>(node.content)) {
                // a macro call passes one argument for each parameter of the macro
                out.term.kind = Term::MACRO;
                out.text = macro->name.text(input);
                for (const peg::Argument* one : node.arguments) {
                    Written argument;
                    argument.term.kind = Term::GROUP;
                    if (one == nullptr) { out.inner.push_back(argument); continue; }
                    this->written_in(one->alternatives, input, argument.inner);
                    out.inner.push_back(argument);
                }
                return out;
            }

            // what is left reads the rule it is written by name
            const auto* rule = dynamic_cast<const peg::Rule*>(node.content);
            out.term.kind = Term::RULE;
            out.text = rule == nullptr ? "" : rule->name.text(input);
            return out;
        }

        /** Writes a term, and says what place it took in the list of them. */
        uint32_t write(const Written& node) {
            const uint32_t at = (uint32_t) terms.size();
            terms.push_back(node.term);

            if (!node.text.empty()) terms[at].text = hold(node.text);

            if (!node.ranges.empty()) {
                const uint32_t from = (uint32_t) ranges.size();
                for (const auto& it : node.ranges) ranges.push_back(it);
                terms[at].ranges = &ranges[from];
                terms[at].range_count = (uint32_t) node.ranges.size();
            }
            return at;
        }

        /** Writes the terms a term holds below the list of the rule they are written in. */
        void inner(const uint32_t at, const Written& node) {
            if (node.inner.empty()) return;

            const uint32_t from = (uint32_t) terms.size();
            std::vector<std::pair<uint32_t, const Written*>> held = {};
            for (const auto& it : node.inner) held.emplace_back(write(it), &it);

            terms[at].from = from;
            terms[at].to = (uint32_t) terms.size();

            for (const auto& [child, it] : held) inner(child, *it);
        }

        /** The tables of the rules the ast of a peg holds. */
        Grammar compile(const peg::Grammar& grammar, const std::string& input) {
            for (const peg::Definition* one : grammar.rules) {
                if (one == nullptr) continue;

                const std::string name = one->name.text(input);
                if (name.empty()) continue;

                // the terms of a rule are kept together, as the range a parser reads it by
                const uint32_t from = (uint32_t) terms.size();

                std::vector<Written> written_terms = {};
                this->written_in(one->alternatives, input, written_terms);

                std::vector<std::pair<uint32_t, const Written*>> placed = {};
                for (const auto& it : written_terms) placed.emplace_back(write(it), &it);
                rules.push_back({
                    .name = hold(name),
                    .from = from,
                    .to = (uint32_t) terms.size(),
                    .is_macro = one->is_macro.value.boolean
                });

                for (const auto& [at, it] : placed) inner(at, *it);
            }

            return {
                .terms = terms.data(),
                .rules = rules.data(),
                .rule_count = (uint32_t) rules.size()
            };
        }
    };

    /** A grammar compiled, and the tables it is read by: the grammar says where they are,
        so it is not copied nor moved, and lives as long as they do. */
    struct Compiled {

        std::unique_ptr<Compiler> compiler = nullptr;
        Grammar grammar = {};
        bool ok = false;

        Compiled() = default;

        Compiled(std::unique_ptr<Compiler> compiler, const Grammar& grammar)
            : compiler(std::move(compiler)), grammar(grammar), ok(grammar.rule_count > 0) {}

        Compiled(const Compiled&) = delete;
        Compiled& operator=(const Compiled&) = delete;

        operator const Grammar&() const { return this->grammar; }
    };

    /** Compiles the ast of a peg into the tables a parser reads it by. */
    inline Compiled compile(const peg::Grammar& grammar, std::string input) {
        std::unique_ptr<Compiler> compiler(new Compiler());
        const Grammar tables = compiler->compile(grammar, std::move(input));
        return Compiled(std::move(compiler), tables);
    }
}
