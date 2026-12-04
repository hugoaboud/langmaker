#include "syntax/parser.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace syntax {

    namespace {

        /** What a rule or a term read: the text of it, the nodes of it, and what it could
            not find. A reading with errors is one the text did not give as it should. */
        struct Match {
            bool ok = false;
            size_t len = 0;

            /** How many terms of the rule the reading stands for: a macro inlines its own. */
            size_t terms = 1;

            /* The errors a reading raises are held by the node of the rule, of the group or
               of the text it failed to read, and never by the terms that hold that node. */
            std::vector<err::CST::Error> errors = {};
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

            /** The phase the match was read in: a match with errors is not worth reading
                again for the other one, but a clean match is. */
            bool recovery = false;
        };

        struct Parser {

            const std::string& input;
            const size_t len;

            /** The phase: whether a term the text does not have is read around, as an error. */
            bool recovering = false;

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
                // a match with errors is only worth reusing in the phase it was read in
                const bool clean = entry.match.ok && entry.match.errors.empty();
                if (!entry.cached || entry.cycle_depth < depth[pos] || (!clean && entry.recovery != recovering)) {
                    if (entry.in_rec_path) {
                        // the rule is already being read here: it stands for its own fixed point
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
                        entry.recovery = recovering;

                        // a rule the text ends inside of stopped there, it was not read
                        if (entry.match.errors.size() > 0 && pos + entry.match.len >= len) {
                            entry.match.errors.push_back({ .code = err::CST::PARSING_STOPPED, .refs = { rules[rule]->name } });
                        }
                        // a rule written `@name` keeps what it read, for the expansions of it
                        if (entry.match.ok && rules[rule]->is_macro) add_macro(*rules[rule], entry.match);
                    }
                    entry.cycle_depth = depth[pos];
                }
                return entry.match;
            }

            /** The text read again with recovery, from where it was read to the end: what
                nothing reads is kept as the error it is, and reading goes on after it. */
            Match recover() {
                recovering = true;

                Match out;
                out.ok = true;
                size_t pos = 0;
                bool read = false;
                bool segment = false;

                while (pos < len) {
                    const Match match = this->match("grammar", pos);

                    if (match.len > 0 && !segment) {
                        pos += match.len;
                        out.len = pos;
                        out.nodes.insert(out.nodes.end(), match.nodes.begin(), match.nodes.end());
                        // the errors of the start rule itself have no node of their own
                        for (const auto& error : match.errors) add_error(out.errors, error);
                        read = true;
                        segment = true;
                        continue;
                    }

                    // a run of text nothing reads is one node, holding why nothing read it
                    if (out.nodes.size() > 0 && out.nodes.back().kind == CST::Node::SYNTAX_ERROR && out.nodes.back().end == pos) {
                        out.nodes.back().end = pos + 1;
                    }
                    else {
                        out.nodes.push_back(__SYNTAX_ERROR_NODE(0, pos, pos + 1));
                        add_error(out.nodes.back().errors, { .code = err::CST::UNEXPECTED_TEXT, .refs = { "grammar" } });
                    }
                    for (const auto& error : match.errors) add_error(out.nodes.back().errors, error);
                    pos++;
                    out.len = pos;
                    segment = false;
                }

                if (!read) add_error(out.errors, { .code = err::CST::PARSING_FAILED });
                return out;
            }

            // Grammar

            /** The terms of a rule as the alternatives it is written in: the first one
                that matches wins, and the one that read the most says what was missing. */
            Match match_alternatives(const std::vector<PEG::Term>& terms, const size_t pos) {
                Match best;
                size_t best_from = 0;
                size_t best_to = 0;
                size_t from = 0;
                bool any = false;

                for (size_t i = 0; i <= terms.size(); i++) {
                    if (i < terms.size() && terms[i].type != PEG::Term::CHOICE) continue;
                    Match match = match_sequence(terms, pos, from, i, false);
                    if (match.ok) return match;
                    if (!any || match.len > best.len) {
                        best = std::move(match);
                        best_from = from;
                        best_to = i;
                        any = true;
                    }
                    from = i + 1;
                }

                // no alternative matches: the terms of the one that got the furthest are read
                // again around what they could not find, so the CST holds what the text has
                if (!recovering) return best;
                return match_sequence(terms, pos, best_from, best_to, true);
            }

            /** The terms of one alternative, read in order: all of them, or nothing. With
                recovery, a term the text does not have is an error the terms after it read
                around, and the alternative is what it could read. */
            Match match_sequence(const std::vector<PEG::Term>& terms, const size_t pos, const size_t from, const size_t to, const bool recover) {
                Match out;
                out.ok = true;
                size_t at = pos;
                size_t index = from;

                for (size_t i = from; i < to; i++) {
                    const Match one = match_term(terms[i], index, at);
                    if (!one.ok) {
                        if (!recover) return { .ok = false, .len = at - pos, .errors = one.errors };
                        // what the term required, and why: the rule below it, or the term itself
                        for (const auto& error : one.errors) add_error(out.errors, error);
                        if (one.errors.size() == 0) {
                            add_error(out.errors, { .code = err::CST::REQUIRED_TERM, .refs = { describe(terms[i]) } });
                        }
                        // the terms after it are still numbered where the rule writes them
                        index += one.terms;
                        continue;
                    }
                    at += one.len;
                    index += one.terms;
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

                /** The reading that did not match: why it did not is the error of the term. */
                Match failed;

                while (true) {
                    Match one = match_once(term, index, at);
                    if (!one.ok) {
                        failed = std::move(one);
                        break;
                    }
                    out.terms = one.terms;
                    out.len += one.len;
                    out.nodes.insert(out.nodes.end(), one.nodes.begin(), one.nodes.end());
                    at += one.len;
                    count++;
                    // a term that read nothing ends a repetition: it would read nothing again
                    if (!__SYNTAX_MANY(term.modifier) || one.len == 0) break;
                }

                if (__SYNTAX_NEEDED(term.modifier) && count == 0) return failed;
                return out;
            }

            /** One reading of a term: what it takes of the text from `pos`, the node it
                leaves there, and why it could not when it could not. */
            Match match_once(const PEG::Term& term, const size_t index, const size_t pos) {
                size_t it = pos;
                size_t terms = 1;
                std::vector<CST::Node> nodes;
                std::vector<err::CST::Error> errors;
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
                        if (!matched) {
                            errors = std::move(read.errors);
                            break;
                        }
                        nodes.push_back(__SYNTAX_RULE_NODE(term.content.str, index, pos, pos + read.len));
                        nodes.back().children = std::move(read.nodes);
                        // the rule says why what it read is not what it should be
                        nodes.back().errors = std::move(read.errors);
                        it += read.len;
                        break;
                    }
                    case PEG::Term::GROUP: {
                        Match read = match_alternatives(term.content.children, pos);
                        matched = read.ok;
                        if (!matched) {
                            errors = std::move(read.errors);
                            break;
                        }
                        nodes.push_back(__SYNTAX_GROUP_NODE(index, pos, pos + read.len));
                        nodes.back().children = std::move(read.nodes);
                        nodes.back().errors = std::move(read.errors);
                        if (nodes.back().errors.size() > 0 && pos + read.len >= len) {
                            add_error(nodes.back().errors, { .code = err::CST::PARSING_STOPPED, .refs = { "group" } });
                        }
                        it += read.len;
                        break;
                    }
                    case PEG::Term::MACRO: {
                        // an expansion reads the text a macro of that name kept
                        Match read = expand(term.content.macro.first, term.content.macro.second, pos);
                        matched = read.ok;
                        if (!matched) {
                            errors = std::move(read.errors);
                            break;
                        }
                        terms = read.terms;
                        for (auto& node : read.nodes) nodes.push_back(std::move(node));
                        it += read.len;
                        break;
                    }
                    case PEG::Term::GROUP_MACRO: {
                        // out of an expansion, a parameter reads what it holds, as a group does
                        Match read = match_alternatives(term.content.children, pos);
                        matched = read.ok;
                        if (!matched) {
                            errors = std::move(read.errors);
                            break;
                        }
                        nodes.push_back(__SYNTAX_GROUP_NODE(index, pos, pos + read.len));
                        nodes.back().children = std::move(read.nodes);
                        nodes.back().errors = std::move(read.errors);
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

                if (!matched) return { .ok = false, .terms = terms, .errors = std::move(errors) };
                return { .ok = true, .len = it - pos, .terms = terms, .errors = std::move(errors), .nodes = std::move(nodes) };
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

            // Errors

            /** Adds an error to a node or to a reading, unless that very error is already there. */
            static void add_error(std::vector<err::CST::Error>& errors, const err::CST::Error& error) {
                for (const auto& one : errors) {
                    if (one.code == error.code && one.refs == error.refs) return;
                }
                errors.push_back(error);
            }

            /** What a term reads, as the notation writes it, for the error that names it. */
            static std::string describe(const PEG::Term& term) {
                switch (term.type) {
                    case PEG::Term::LITERAL: return "'" + term.content.str + "'";
                    case PEG::Term::CHARMAP: return charmap_text(term.content.charmap);
                    case PEG::Term::IDENTIFIER: return term.content.str;
                    case PEG::Term::GROUP: return "a group";
                    case PEG::Term::GROUP_MACRO: return "a parameter";
                    case PEG::Term::MACRO: return "@" + term.content.macro.first;
                    case PEG::Term::CHOICE: return "a choice";
                }
                return "a term";
            }

            /** The text of a charmap, as the notation writes it. */
            static std::string charmap_text(const PEG::charmap_t& charmap) {
                std::string text = "[";
                for (const auto& range : charmap) {
                    text += escaped(range.first);
                    if (range.second != range.first) {
                        text += '-';
                        text += escaped(range.second);
                    }
                }
                return text + "]";
            }

            static std::string escaped(const uint8_t ch) {
                switch (ch) {
                    case '\n': return "\\n";
                    case '\t': return "\\t";
                    case '\r': return "\\r";
                    case '\\': return "\\\\";
                }
                if (ch < 0x20 || ch >= 0x7F) {
                    const char digits[] = "0123456789abcdef";
                    return { '\\', 'x', digits[ch >> 4], digits[ch & 0x0F] };
                }
                return { (char) ch };
            }

            /** A node says the nodes below it hold errors, so a parent knows without looking. */
            static void mark_children_errors(CST::Node& node) {
                for (auto& child : node.children) mark_children_errors(child);
                for (const auto& child : node.children) {
                    if (child.errors.size() > 0 || child.child_has_error) node.child_has_error = true;
                }
            }
        };
    }

    const res_t parse(const PEG::Grammar& grammar, std::string input, Context context) {
        Parser parser(grammar, input, std::move(context));

        // the text as the grammar reads it, and the same again keeping what it cannot read
        Match match = parser.match("grammar", 0);
        if (!match.ok || match.len < input.size()) match = parser.recover();

        // the text the start rule read, and the nodes of the terms it read it with
        CST::Node* cst = new CST::Node(__SYNTAX_NODE(GRAMMAR, "grammar", 0, 0, match.len));
        cst->children = std::move(match.nodes);
        cst->errors = std::move(match.errors);
        Parser::mark_children_errors(*cst);
        CST::link_parents(*cst);

        std::vector<err::CST::Error> errors = {};
        cst->collect_errors(errors);

        return {
            .ok = errors.empty(),
            .cst = cst,
            .errors = std::move(errors)
        };
    }

}
