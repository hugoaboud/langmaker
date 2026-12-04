#pragma once

#include "schema.h"

#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "peg.h"


/*
    Syntax : Compiler
    
    Compile a PEG into a syntax table
*/

namespace langmaker::syntax {

    /**
        Compiles a grammar into the tables a parser reads: every term of every rule
        and of every group takes a place in one list, so a rule and a group are a
        range of it.
    */
    struct Compiler {

        std::vector<Term> terms = {};
        std::vector<Rule> rules = {};

        /** The ranges of the charmaps, and where each charmap starts in them. */
        std::vector<Range> ranges = {};

        /** The text of the terms, kept where a growing list cannot move it. */
        std::deque<std::string> texts = {};

        /** Where the ranges of each term start, until the list of them is complete. */
        std::vector<uint32_t> range_from = {};

        const char* hold(const std::string& text) {
            texts.push_back(text);
            return texts.back().c_str();
        }

        /** Reserves a place for every term of a list, and fills them. */
        uint32_t hold(const std::vector<peg::Term>& list) {
            const uint32_t from = (uint32_t) terms.size();
            terms.resize(from + list.size());
            range_from.resize(from + list.size());
            for (size_t i = 0; i < list.size(); i++) write(list[i], from + (uint32_t) i);
            return from;
        }

        /**
            Writes a term of the list, holding the terms inside it first: holding them
            may move the list, so the term is a place in it, not a reference to one.
        */
        void write(const peg::Term& term, const uint32_t at) {
            Term out;
            out.predicate = held(term.predicate);
            out.modifier = held(term.modifier);

            switch (term.type) {
                case peg::Term::LITERAL:
                    out.kind = Term::LITERAL;
                    out.text = hold(term.content.str);
                    break;
                case peg::Term::CHARMAP:
                    out.kind = Term::CHARMAP;
                    out.range_count = (uint32_t) term.content.charmap.size();
                    range_from[at] = (uint32_t) ranges.size();
                    for (const auto& range : term.content.charmap) {
                        ranges.push_back({ .from = range.first, .to = range.second });
                    }
                    break;
                case peg::Term::IDENTIFIER:
                    out.kind = Term::RULE;
                    out.text = hold(term.content.str);
                    break;
                case peg::Term::GROUP:
                    out.kind = Term::GROUP;
                    out.from = hold(term.content.children);
                    out.to = (uint32_t) (out.from + term.content.children.size());
                    break;
                case peg::Term::GROUP_MACRO:
                    out.kind = Term::PARAMETER;
                    out.from = hold(term.content.children);
                    out.to = (uint32_t) (out.from + term.content.children.size());
                    break;
                case peg::Term::CHOICE:
                    out.kind = Term::CHOICE;
                    break;
                case peg::Term::MACRO:
                    out.kind = Term::MACRO;
                    out.text = hold(term.content.macro.first);
                    out.from = hold(term.content.macro.second);
                    out.to = (uint32_t) (out.from + term.content.macro.second.size());
                    break;
            }

            terms[at] = out;
        }

        static Term::Predicate held(const peg::Term::Predicate predicate) {
            switch (predicate) {
                case peg::Term::Predicate::AND: return Term::AND;
                case peg::Term::Predicate::NOT: return Term::NOT;
                case peg::Term::Predicate::NONE: return Term::NONE;
            }
            return Term::NONE;
        }

        static Term::Modifier held(const peg::Term::Modifier modifier) {
            switch (modifier) {
                case peg::Term::Modifier::OPTIONAL: return Term::OPTIONAL;
                case peg::Term::Modifier::ZERO_OR_N: return Term::ZERO_OR_N;
                case peg::Term::Modifier::ONE_OR_N: return Term::ONE_OR_N;
                case peg::Term::Modifier::NONE: return Term::ONCE;
            }
            return Term::ONCE;
        }

        /** Compiles every rule of a grammar, and the terms of every group of them. */
        Grammar compile(const peg::Grammar& grammar) {
            texts.push_back("");

            for (const auto& [name, rule] : grammar) {
                const uint32_t from = hold(rule.terms);
                rules.push_back({
                    .name = hold(name),
                    .from = from,
                    .to = (uint32_t) (from + rule.terms.size()),
                    .is_macro = rule.is_macro
                });
            }

            // a charmap knows where its ranges are now that no range is added again
            for (size_t at = 0; at < terms.size(); at++) {
                if (terms[at].kind == Term::CHARMAP) terms[at].ranges = ranges.data() + range_from[at];
            }

            return {
                .terms = terms.data(),
                .rules = rules.data(),
                .rule_count = (uint32_t) rules.size()
            };
        }
    };

    /**
        A grammar compiled, and the tables it is read by: the grammar says where they
        are, so it is not copied nor moved, and lives as long as they do.
    */
    struct Compiled {

        Compiler compiler;
        Grammar grammar = {};

        Compiled(const peg::Grammar& read) {
            this->grammar = compiler.compile(read);
        }

        Compiled(const Compiled&) = delete;
        Compiled& operator=(const Compiled&) = delete;

        operator const Grammar&() const { return this->grammar; }
    };

    /** Compiles a grammar into the tables a parser reads it by. */
    inline Compiled compile(const peg::Grammar& grammar) {
        return Compiled(grammar);
    }

}
