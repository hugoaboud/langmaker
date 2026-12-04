#include "syntax/parser.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace syntax {

    namespace {

        /** What a rule or a term read: the text of it, and the nodes of it. */
        struct Match {
            bool ok = false;
            size_t len = 0;
            std::vector<CST::Node> nodes = {};
        };

        /** What the parser keeps of a rule at a position: the match of it, and how far the
            left recursion of it has grown. */
        struct Memo {
            Match match = {};

            /** Whether the rule was matched here at all, as a mismatch is a match to keep. */
            bool cached = false;
            bool in_rec_path = false;
            bool in_left_rec_cycle = false;
            uint32_t cycle_depth = 0;
        };

        struct Parser {

            const std::string& input;
            const size_t len;

            /** The rules, at the index the memo of a rule is kept by. */
            std::vector<const PEG::Rule*> rules = {};
            std::unordered_map<std::string, size_t> index = {};
            std::vector<std::vector<Memo>> memo = {};

            /** The version of the memo of a position: growing a left recursion bumps it. */
            std::vector<uint32_t> depth = {};

            Parser(const PEG::Grammar& grammar, const std::string& input):
                input(input),
                len(input.size()) {
                depth.resize(len + 1);
                for (const auto& [name, rule] : grammar) {
                    index.emplace(name, rules.size());
                    rules.push_back(&rule);
                    memo.emplace_back(len + 1);
                }
            }

            /** A rule read at a position: cached, and grown to its longest match while it
                recurses to itself. Squirrel, section 3. */
            Match match(const std::string& name, const size_t pos) {
                const auto found = index.find(name);
                if (found == index.end()) return Match{};
                const size_t rule = found->second;

                Memo& entry = memo[rule][pos];
                if (!entry.cached || entry.cycle_depth < depth[pos]) {
                    if (entry.in_rec_path) {
                        // the rule is already being read here: it stands for its fixed point
                        if (!entry.cached) {
                            entry.in_left_rec_cycle = true;
                            entry.cached = true;
                        }
                    }
                    else {
                        entry.in_rec_path = true;
                        while (true) {
                            Match next = match_alternatives(rules[rule]->terms, pos);
                            if (entry.cached && __SYNTAX_TAKEN(next) <= __SYNTAX_TAKEN(entry.match)) break;
                            entry.match = std::move(next);
                            entry.cached = true;
                            if (!entry.in_left_rec_cycle) break;
                            entry.cycle_depth = ++depth[pos];
                        }
                        entry.in_rec_path = false;
                    }
                    entry.cycle_depth = depth[pos];
                }
                return entry.match;
            }

            // Grammar

            /** The terms of a rule as the alternatives it is written in: the first one
                that matches wins. */
            Match match_alternatives(const std::vector<PEG::Term>& terms, const size_t pos) {
                size_t from = 0;
                for (size_t i = 0; i <= terms.size(); i++) {
                    if (i < terms.size() && terms[i].type != PEG::Term::CHOICE) continue;
                    const Match match = match_sequence(terms, pos, from, i);
                    if (match.ok) return match;
                    from = i + 1;
                }
                return Match{};
            }

            /** The terms of one alternative, read in order: all of them, or nothing. */
            Match match_sequence(const std::vector<PEG::Term>& terms, const size_t pos, const size_t from, const size_t to) {
                Match out;
                out.ok = true;
                for (size_t i = from; i < to; i++) {
                    const Match one = match_term(terms[i], i, pos + out.len);
                    if (!one.ok) return Match{};
                    out.len += one.len;
                    out.nodes.insert(out.nodes.end(), one.nodes.begin(), one.nodes.end());
                }
                return out;
            }

            /** A term read as often as its modifier says, and not a reading less. */
            Match match_term(const PEG::Term& term, const size_t index, const size_t pos) {
                Match out;
                out.ok = true;
                size_t at = pos;
                unsigned count = 0;

                while (true) {
                    const Match one = match_once(term, index, at);
                    if (!one.ok) break;
                    out.len += one.len;
                    out.nodes.insert(out.nodes.end(), one.nodes.begin(), one.nodes.end());
                    at += one.len;
                    count++;
                    // a term that read nothing ends a repetition: it would read nothing again
                    if (!__SYNTAX_MANY(term.modifier) || one.len == 0) break;
                }

                if (__SYNTAX_NEEDED(term.modifier) && count == 0) return Match{};
                return out;
            }

            /** One reading of a term: what it takes of the text from `pos`, and the node
                it leaves there. */
            Match match_once(const PEG::Term& term, const size_t index, const size_t pos) {
                size_t it = pos;
                std::vector<CST::Node> nodes;
                bool matched = true;

                switch (term.type) {
                    case PEG::Term::LITERAL: {
                        matched = __SYNTAX_LITERAL(term.content.str);
                        if (!matched) break;
                        nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + term.content.str.size()));
                        it += term.content.str.size();
                        break;
                    }
                    case PEG::Term::CHARMAP: {
                        matched = __SYNTAX_CHARMAP(term.content.charmap);
                        if (!matched) break;
                        nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + 1));
                        it++;
                        break;
                    }
                    case PEG::Term::IDENTIFIER: {
                        Match read = match(term.content.str, pos);
                        matched = read.ok;
                        if (!matched) break;
                        nodes.push_back(__SYNTAX_RULE_NODE(term.content.str, index, pos, pos + read.len));
                        nodes.back().children = std::move(read.nodes);
                        it += read.len;
                        break;
                    }
                    case PEG::Term::GROUP: {
                        Match read = match_alternatives(term.content.children, pos);
                        matched = read.ok;
                        if (!matched) break;
                        nodes.push_back(__SYNTAX_GROUP_NODE(index, pos, pos + read.len));
                        nodes.back().children = std::move(read.nodes);
                        it += read.len;
                        break;
                    }
                    // a choice is where an alternative ends, and a macro is not read yet
                    case PEG::Term::CHOICE:
                    case PEG::Term::MACRO:
                    case PEG::Term::GROUP_MACRO: {
                        matched = false;
                        break;
                    }
                }

                __SYNTAX_PREDICATE(term.predicate)

                if (!matched) return Match{};
                return { .ok = true, .len = it - pos, .nodes = std::move(nodes) };
            }
        };
    }

    const res_t parse(const PEG::Grammar& grammar, std::string input) {
        Parser parser(grammar, input);
        Match match = parser.match("grammar", 0);

        std::vector<err::CST::Error> errors = {};
        if (!match.ok) errors.push_back({ err::CST::PARSING_FAILED });
        else if (match.len < input.size()) errors.push_back({ err::CST::UNEXPECTED_TEXT, { "grammar" } });

        // the text the start rule read, and the nodes of the terms it read it with
        CST::Node* cst = new CST::Node(__SYNTAX_NODE(GRAMMAR, "grammar", 0, 0, match.len));
        cst->children = std::move(match.nodes);
        CST::link_parents(*cst);

        return {
            .ok = errors.empty(),
            .cst = cst,
            .errors = std::move(errors)
        };
    }

}
