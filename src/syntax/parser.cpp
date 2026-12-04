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

            /** How many terms of the rule the reading stands for: a macro inlines its own. */
            size_t terms = 1;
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

            /** The macros the rules declare as they are read, by the rule that declared them. */
            Context context;

            /** The rules, at the index the memo of a rule is kept by. */
            std::vector<const PEG::Rule*> rules = {};
            std::unordered_map<std::string, size_t> index = {};
            std::vector<std::vector<Memo>> memo = {};

            /** The version of the memo of a position: growing a left recursion bumps it. */
            std::vector<uint32_t> depth = {};

            Parser(const PEG::Grammar& grammar, const std::string& input, Context context):
                input(input),
                len(input.size()),
                context(std::move(context)) {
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
                        // a rule written `@name` keeps what it read, for the expansions of it
                        if (entry.match.ok && rules[rule]->is_macro) add_macro(*rules[rule], entry.match);
                    }
                    entry.cycle_depth = depth[pos];
                }
                return entry.match;
            }

            // Macros

            /** Keeps the text a macro rule read, split where the parameters of it are. */
            void add_macro(const PEG::Rule& rule, const Match& match) {
                Macro macro;
                add_steps(macro, rule.terms, match.nodes);
                context.macros[rule.name].push_back(std::move(macro));
            }

            void add_steps(Macro& macro, const std::vector<PEG::Term>& terms, const std::vector<CST::Node>& nodes) {
                for (const auto& node : nodes) {
                    // a node an expansion of another macro left stands for the terms it read
                    const PEG::Term* term = node.term < terms.size() ? &terms[node.term] : nullptr;

                    // a parameter is where an expansion passes text of its own
                    if (term != nullptr && term->type == PEG::Term::GROUP_MACRO) {
                        macro.push_back({ .kind = MacroStep::PARAMETER, .term = node.term });
                        continue;
                    }
                    // a node that holds a parameter is split, so the text around it is kept
                    if (term != nullptr && term->type == PEG::Term::GROUP && holds_parameter(term->content.children)) {
                        add_steps(macro, term->content.children, node.children);
                        continue;
                    }
                    // a node that read nothing adds no text
                    if (node.end <= node.start) continue;
                    macro.push_back({
                        .kind = MacroStep::TEXT,
                        .node_kind = node.kind,
                        .term = node.term,
                        .rule = node.rule,
                        .text = input.substr(node.start, node.end - node.start)
                    });
                }
            }

            /** Whether the terms of a rule or of a group write a parameter. */
            static bool holds_parameter(const std::vector<PEG::Term>& terms) {
                for (const auto& term : terms) {
                    if (term.type == PEG::Term::GROUP_MACRO) return true;
                    if (term.type == PEG::Term::GROUP && holds_parameter(term.content.children)) return true;
                }
                return false;
            }

            /** A macro name expanded: the text it kept, read again with the arguments passed. */
            Match expand(const std::string& name, const std::vector<PEG::Term>& args, const size_t pos) {
                const auto found = context.macros.find(name);
                if (found == context.macros.end()) return Match{};

                // any of the macros that name kept may be the text this expansion was written for
                for (const auto& macro : found->second) {
                    const Match match = replay(macro, args, pos);
                    if (match.ok) return match;
                }
                return Match{};
            }

            /** The text of a macro, read again: what it kept as it is, and its parameters
                with the arguments the expansion passes, in the order they come. */
            Match replay(const Macro& macro, const std::vector<PEG::Term>& args, const size_t pos) {
                size_t at = pos;
                size_t arg = 0;

                Match out;
                out.ok = true;
                // an expansion stands for the terms the macro it read was written with
                out.terms = macro.size();

                for (const auto& step : macro) {
                    if (step.kind == MacroStep::PARAMETER) {
                        if (arg >= args.size()) return Match{};
                        Match read = match_term(args[arg], arg, at);
                        if (!read.ok) return Match{};
                        // the terms of an argument are read where the parameter of the macro was
                        for (auto& node : read.nodes) {
                            node.term = step.term;
                            out.nodes.push_back(std::move(node));
                        }
                        at += read.len;
                        arg++;
                        continue;
                    }
                    const size_t size = step.text.size();
                    if (at + size > len || input.compare(at, size, step.text) != 0) return Match{};
                    out.nodes.push_back(__SYNTAX_STEP_NODE(step, at, at + size));
                    at += size;
                }

                // an expansion passes one argument per parameter of the macro
                if (arg != args.size()) return Match{};
                out.len = at - pos;
                return out;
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
                size_t at = pos;
                size_t index = from;

                for (size_t i = from; i < to; i++) {
                    const Match one = match_term(terms[i], index, at);
                    if (!one.ok) return Match{};
                    out.len += one.len;
                    out.nodes.insert(out.nodes.end(), one.nodes.begin(), one.nodes.end());
                    at += one.len;
                    index += one.terms;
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
                    out.terms = one.terms;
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
                size_t terms = 1;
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
                    case PEG::Term::MACRO: {
                        // an expansion reads the text a macro of that name kept
                        Match read = expand(term.content.macro.first, term.content.macro.second, pos);
                        matched = read.ok;
                        if (!matched) break;
                        terms = read.terms;
                        for (auto& node : read.nodes) nodes.push_back(std::move(node));
                        it += read.len;
                        break;
                    }
                    case PEG::Term::GROUP_MACRO: {
                        // out of an expansion, a parameter reads what it holds, as a group does
                        Match read = match_alternatives(term.content.children, pos);
                        matched = read.ok;
                        if (!matched) break;
                        nodes.push_back(__SYNTAX_GROUP_NODE(index, pos, pos + read.len));
                        nodes.back().children = std::move(read.nodes);
                        it += read.len;
                        break;
                    }
                    // a choice is where an alternative ends
                    case PEG::Term::CHOICE: {
                        matched = false;
                        break;
                    }
                }

                __SYNTAX_PREDICATE(term.predicate)

                if (!matched) return Match{};
                return { .ok = true, .len = it - pos, .terms = terms, .nodes = std::move(nodes) };
            }
        };
    }

    const res_t parse(const PEG::Grammar& grammar, std::string input, Context context) {
        Parser parser(grammar, input, std::move(context));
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
