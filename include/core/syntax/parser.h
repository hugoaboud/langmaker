#pragma once

#include "schema.h"

#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

/*
    Syntax : Squirrel parser
    https://arxiv.org/html/2601.05012v1
*/

// [cond] Cursor matches TEXT
#define __SYNTAX_LITERAL(TEXT) \
    (len - it >= __SYNTAX_SIZE(TEXT) && input.compare(it, __SYNTAX_SIZE(TEXT), TEXT) == 0)
    
// [cond] Cursor matches character in charmap (ranges)
#define __SYNTAX_CHARMAP(RANGES, COUNT) \
    (it < len && __SYNTAX_HELD(RANGES, COUNT, (uint8_t) input[it]))

// [cond] Modifier is * or +
#define __SYNTAX_MANY(MODIFIER) \
    (MODIFIER == Term::ZERO_OR_N || MODIFIER == Term::ONE_OR_N)

// [cond] Modifier is 1 or +
#define __SYNTAX_NEEDED(MODIFIER) \
    (MODIFIER == Term::ONCE || MODIFIER == Term::ONE_OR_N)

// [val] A CST Node
#define __SYNTAX_NODE(KIND, RULE, TERM, START, END) \
    CST::Node { \
        .kind = CST::Node::Kind::KIND, \
        .rule = RULE, \
        .term = (uint8_t) (TERM), \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
    }

// [val] Length of TEXT
#define __SYNTAX_SIZE(TEXT) std::char_traits<char>::length(TEXT)

// [val] Char matches character in charmap (ranges)
#define __SYNTAX_HELD(RANGES, COUNT, CH) \
    [&] { \
        for (uint32_t __range = 0; __range < COUNT; __range++) { \
            if (CH >= RANGES[__range].from && CH <= RANGES[__range].to) return true; \
        } \
        return false; \
    }()

// [val] Length of MATCH or -1
#define __SYNTAX_TAKEN(MATCH) ((MATCH).ok ? (int32_t) (MATCH).len : -1)

// [val] CST Nodes
#define __SYNTAX_TEXT_NODE(TERM, START, END) __SYNTAX_NODE(LITERAL, "", TERM, START, END)
#define __SYNTAX_GROUP_NODE(TERM, START, END) __SYNTAX_NODE(GROUP, "", TERM, START, END)
#define __SYNTAX_RULE_NODE(NAME, TERM, START, END) __SYNTAX_NODE(RULE, NAME, TERM, START, END)
#define __SYNTAX_ERROR_NODE(TERM, START, END) __SYNTAX_NODE(SYNTAX_ERROR, "", TERM, START, END)
#define __SYNTAX_STEP_NODE(STEP, START, END) \
    CST::Node { \
        .kind = (STEP).node_kind, \
        .rule = (STEP).rule, \
        .term = (STEP).term, \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
    }

// [frag] Parse predicate
#define __SYNTAX_PREDICATE(PREDICATE) \
    switch (PREDICATE) { \
        case Term::NONE: break; \
        case Term::AND: nodes.clear(); it = pos; break; \
        case Term::NOT: matched = !matched; nodes.clear(); it = pos; break; \
    }

namespace langmaker::syntax {

    /** Squirrel Match: ... */
    struct Match {
        bool ok = false;
        size_t len = 0;
        size_t terms = 1;
        std::vector<err::CST::Error> errors = {};
        std::vector<CST::Node> nodes = {};
    };

    /** Squirrel Memo: ... */
    struct Memo {
        Match match = {};
        bool cached = false;
        bool in_rec_path = false;
        bool in_left_rec_cycle = false;
        uint32_t cycle_depth = 0;
        uint32_t stack_version = 0;
        uint32_t nesting = 0;
        bool recovery = false;
    };

    /** Squirrel Parser */
    struct Parser {

        Context context;

        const Grammar& grammar;
        const std::string& input;
        const size_t len;

        bool recovering = false;

        std::unordered_map<std::string, size_t> index = {};
        std::vector<std::vector<Memo>> memo = {};
        std::vector<uint32_t> depth = {};

        /** One value a stack read: what the term read, and the depth its rule was at. */
        struct Capture {
            std::string text = {};
            uint32_t depth = 0;
        };

        /* The values each stack read, innermost last, the depth of the rule being read, and
           how often a stack changed: a read made before a change is not reused after it. */
        std::unordered_map<std::string, std::vector<Capture>> stacks = {};
        uint32_t nesting = 0;
        uint32_t stack_version = 0;

        /* Whether a rule reads a stack: what such a rule reads depends on the values of the
           stack, and on the depth it is read at, so a memo of it holds for one depth. */
        bool reads_stacks = false;

        Parser(const Grammar& grammar, const std::string& input, Context context):
            grammar(grammar),
            input(input),
            len(input.size()),
            context(std::move(context)) {
            depth.resize(len + 1);
            for (uint32_t at = 0; at < grammar.rule_count; at++) {
                index.emplace(grammar.rules[at].name, at);
                memo.emplace_back(len + 1);
                if (grammar.rules[at].is_stack) this->reads_stacks = true;
            }
        }

        const Rule& rule(const size_t at) const {
            return this->grammar.rules[at];
        }

        const Term& term(const size_t at) const {
            return this->grammar.terms[at];
        }

        Match match(const std::string& name, const size_t pos) {
            const auto found = index.find(name);
            if (found == index.end()) return Match{};
            const size_t at = found->second;

            // a stack keeps a value for each depth it read at, so a rule knows its own
            const uint32_t outer = this->nesting++;

            Memo& entry = memo[at][pos];
            // a match with errors is only worth reusing in the phase it was read in, and one
            // which read a stack only where the stack and the depth it read at are the same
            const bool clean = entry.match.ok && entry.match.errors.empty();
            const bool same_stack = !reads_stacks || (entry.stack_version == stack_version && entry.nesting == nesting);
            if (!entry.cached || entry.cycle_depth < depth[pos] || !same_stack || (!clean && entry.recovery != recovering)) {
                if (entry.in_rec_path) {
                    // the rule is already being read here: it stands for its own fixed point
                    if (!entry.cached) {
                        entry.in_left_rec_cycle = true;
                        entry.cached = true;
                        entry.stack_version = stack_version;
                        entry.nesting = nesting;
                    }
                }
                else {
                    entry.in_rec_path = true;
                    while (true) {
                        Match next = match_alternatives(this->rule(at).from, this->rule(at).to, pos, this->rule(at).from);
                        // the values the rule read of a stack are dropped where it ends
                        this->unnest(this->nesting, !next.ok);
                        if (entry.cached && __SYNTAX_TAKEN(next) <= __SYNTAX_TAKEN(entry.match)) break;
                        entry.match = std::move(next);
                        entry.cached = true;
                        entry.stack_version = stack_version;
                        entry.nesting = nesting;
                        if (!entry.in_left_rec_cycle) break;
                        entry.cycle_depth = ++depth[pos];
                    }
                    entry.in_rec_path = false;
                    entry.recovery = recovering;

                    // a rule the text ends inside of stopped there, it was not read
                    if (entry.match.errors.size() > 0 && pos + entry.match.len >= len) {
                        entry.match.errors.push_back({ .code = err::CST::PARSING_STOPPED, .refs = { this->rule(at).name } });
                    }
                    // a rule written `@name` keeps what it read, for the expansions of it
                    if (entry.match.ok && this->rule(at).is_macro) add_macro(this->rule(at), entry.match);
                }
                entry.cycle_depth = depth[pos];
            }

            this->nesting = outer;
            return entry.match;
        }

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

        Match match_alternatives(const size_t from, const size_t to, const size_t pos, const size_t base) {
            Match best;
            size_t best_from = from;
            size_t best_to = to;
            size_t start = from;
            bool any = false;

            for (size_t at = from; at <= to; at++) {
                if (at < to && this->term(at).kind != Term::CHOICE) continue;
                Match match = match_sequence(start, at, pos, base, false);
                if (match.ok) return match;
                if (!any || match.len > best.len) {
                    best = std::move(match);
                    best_from = start;
                    best_to = at;
                    any = true;
                }
                start = at + 1;
            }

            // no alternative matches: the terms of the one that got the furthest are read
            // again around what they could not find, so the CST holds what the text has
            if (!recovering) return best;
            return match_sequence(best_from, best_to, pos, base, true);
        }

        Match match_sequence(const size_t from, const size_t to, const size_t pos, const size_t base, const bool recover) {
            Match out;
            out.ok = true;
            size_t at = pos;
            size_t index = from - base;

            for (size_t i = from; i < to; i++) {
                const Match one = match_term(i, index, at);
                if (!one.ok) {
                    if (!recover) return { .ok = false, .len = at - pos, .errors = one.errors };
                    // what the term required, and why: the rule below it, or the term itself
                    for (const auto& error : one.errors) add_error(out.errors, error);
                    if (one.errors.size() == 0) {
                        add_error(out.errors, { .code = err::CST::REQUIRED_TERM, .refs = { Parser::describe(this->term(i)) } });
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

        Match match_term(const size_t at, const size_t index, const size_t pos) {
            Match out;
            out.ok = true;
            size_t it = pos;
            unsigned count = 0;

            /** The reading that did not match: why it did not is the error of the term. */
            Match failed;

            while (true) {
                Match one = match_once(this->term(at), index, it);
                if (!one.ok) {
                    failed = std::move(one);
                    break;
                }
                out.terms = one.terms;
                out.len += one.len;
                out.nodes.insert(out.nodes.end(), one.nodes.begin(), one.nodes.end());
                it += one.len;
                count++;
                // a term that read nothing ends a repetition: it would read nothing again
                if (!__SYNTAX_MANY(this->term(at).modifier) || one.len == 0) break;
            }

            if (__SYNTAX_NEEDED(this->term(at).modifier) && count == 0) return failed;
            return out;
        }

        Match match_once(const Term& term, const size_t index, const size_t pos) {
            size_t it = pos;
            size_t terms = 1;
            std::vector<CST::Node> nodes;
            std::vector<err::CST::Error> errors;
            bool matched = true;

            switch (term.kind) {
                case Term::LITERAL: {
                    matched = __SYNTAX_LITERAL(term.text);
                    if (!matched) break;
                    nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + __SYNTAX_SIZE(term.text)));
                    it += __SYNTAX_SIZE(term.text);
                    break;
                }
                case Term::CHARMAP: {
                    matched = __SYNTAX_CHARMAP(term.ranges, term.range_count);
                    if (!matched) break;
                    nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + 1));
                    it++;
                    break;
                }
                case Term::RULE: {
                    Match read = match(term.text, pos);
                    matched = read.ok;
                    if (!matched) {
                        errors = std::move(read.errors);
                        break;
                    }
                    nodes.push_back(__SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len));
                    nodes.back().children = std::move(read.nodes);
                    // the rule says why what it read is not what it should be
                    nodes.back().errors = std::move(read.errors);
                    it += read.len;
                    break;
                }
                case Term::GROUP: {
                    Match read = match_alternatives(term.from, term.to, pos, term.from);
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
                case Term::MACRO: {
                    // an expansion reads the text a macro of that name kept
                    Match read = expand(term.text, term.from, term.to, pos);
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
                case Term::END: {
                    // the end of the text reads nothing, and it is where the text ends
                    matched = it >= len;
                    break;
                }
                case Term::STACK: {
                    // a stack reads the terms of it the first time, and the value it read
                    // before it, on the side of the terms which grow it, every time after
                    Match read = this->stacked_term(term, pos);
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
                case Term::PARAMETER: {
                    // out of an expansion, a parameter reads what it holds, as a group does
                    Match read = match_alternatives(term.from, term.to, pos, term.from);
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
                case Term::CHOICE: {
                    matched = false;
                    break;
                }
            }

            __SYNTAX_PREDICATE(term.predicate)

            if (!matched) return { .ok = false, .terms = terms, .errors = std::move(errors) };
            return { .ok = true, .len = it - pos, .terms = terms, .errors = std::move(errors), .nodes = std::move(nodes) };
        }

        // Stacks

        /** The text a stack term reads here, and the value it keeps of it. */
        Match stacked_term(const Term& term, const size_t pos) {
            const auto at = this->index.find(term.text);
            if (at == this->index.end()) return Match{};
            const Rule& rule = this->rule(at->second);
            if (!rule.is_stack) return Match{};

            // a stack whose first value stays is read again as the literal it is, at the
            // depth it was read at: the expander terms of it are not read a second time
            if (rule.root_permanent) {
                const auto held = this->stacks.find(term.text);
                if (held != this->stacks.end()) {
                    for (auto one = held->second.rbegin(); one != held->second.rend(); one++) {
                        if (one->depth != this->nesting) continue;
                        return this->as_literal(one->text, pos);
                    }
                }
            }

            // the sign of a stack rule splits it in two: the terms of the stack, and the
            // expander terms which grow the value read before it
            size_t mark = rule.to;
            for (size_t i = rule.from; i < rule.to; i++) {
                const Term& one = this->term(i);
                if (one.kind != Term::LITERAL) continue;
                const std::string text = one.text;
                if (text == "<<" || text == ">>") { mark = i; break; }
            }

            const bool split = mark != rule.to;
            const bool expander_first = split && std::string(this->term(mark).text) == "<<";
            const size_t stack_from = !split ? rule.from : expander_first ? mark + 1 : rule.from;
            const size_t stack_to = !split ? rule.to : expander_first ? rule.to : mark;
            const size_t grow_from = !split ? rule.from : expander_first ? rule.from : mark + 1;
            const size_t grow_to = !split ? rule.to : expander_first ? mark : rule.to;

            const auto held = this->stacks.find(term.text);
            const bool first = held == this->stacks.end() || held->second.empty();

            // the first value of a stack reads the terms of it, and the others read the
            // value read before them, on the side of the terms which grow it
            Match out = first
                ? this->match_sequence(stack_from, stack_to, pos, rule.from, false)
                : this->grown(held->second.back().text, expander_first, grow_from, grow_to, rule.from, pos);
            if (!out.ok) return out;

            const std::string text = this->input.substr(pos, out.len);
            this->stacks[term.text].push_back({ .text = text, .depth = this->nesting });
            this->stack_version++;

            return out;
        }

        /** The value a stack read before, as the literal it is, with the terms which grow it. */
        Match grown(const std::string& before, const bool expander_first, const size_t from, const size_t to, const size_t base, const size_t pos) {
            Match out;
            out.ok = true;

            size_t it = pos;
            size_t terms = 0;
            std::vector<CST::Node> nodes = {};

            for (int side = 0; side < 2; side++) {
                // the terms of the grow, then the value, or the value and then the terms
                const bool value = expander_first ? side == 1 : side == 0;
                if (!value) {
                    Match read = this->match_sequence(from, to, it, base, false);
                    if (!read.ok) return Match{};
                    terms += read.terms;
                    nodes.insert(nodes.end(), read.nodes.begin(), read.nodes.end());
                    it += read.len;
                    continue;
                }
                Match read = this->as_literal(before, it);
                if (!read.ok) return Match{};
                nodes.push_back(std::move(read.nodes.back()));
                it += read.len;
                terms++;
            }

            out.len = it - pos;
            out.terms = terms;
            out.nodes = std::move(nodes);
            return out;
        }

        /** A text a stack read before, read again as the literal it is. */
        Match as_literal(const std::string& text, const size_t pos) {
            Match out;
            if (pos + text.size() > this->len || this->input.compare(pos, text.size(), text) != 0) return out;
            out.ok = true;
            out.len = text.size();
            out.nodes.push_back(__SYNTAX_TEXT_NODE(0, pos, pos + text.size()));
            return out;
        }

        /** Drops the values a stack read inside the rule being read at `depth`: a stack
            whose first value stays keeps the ones of every depth below the one it was first
            read at, and a rule which read nothing drops all it read. */
        void unnest(const uint32_t depth, const bool failed) {
            if (this->stacks.empty()) return;
            for (auto& held : this->stacks) {
                std::vector<Capture>& captures = held.second;
                const auto found = this->index.find(held.first);
                const bool permanent = !failed && found != this->index.end() && this->rule(found->second).root_permanent;
                while (!captures.empty() && captures.back().depth >= depth) {
                    // a stack whose first value stays holds it, and the ones read below it
                    if (permanent && captures.front().depth < depth) break;
                    captures.pop_back();
                    this->stack_version++;
                }
            }
        }

        // Macros

        void add_macro(const Rule& rule, const Match& match) {
            Macro macro;
            add_steps(macro, rule.from, rule.to, match.nodes);
            context.macros[rule.name].push_back(std::move(macro));
        }

        void add_steps(Macro& macro, const size_t from, const size_t to, const std::vector<CST::Node>& nodes) {
            for (const auto& node : nodes) {
                // a node an expansion of another macro left stands for the terms it read
                const Term* term = from + node.term < to ? &this->term(from + node.term) : nullptr;

                // a parameter is where an expansion passes text of its own
                if (term != nullptr && term->kind == Term::PARAMETER) {
                    macro.push_back({ .kind = MacroStep::PARAMETER, .term = node.term });
                    continue;
                }
                // a node that holds a parameter is split, so the text around it is kept
                if (term != nullptr && term->kind == Term::GROUP && holds_parameter(term->from, term->to)) {
                    add_steps(macro, term->from, term->to, node.children);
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

        bool holds_parameter(const size_t from, const size_t to) const {
            for (size_t at = from; at < to; at++) {
                const Term& term = this->term(at);
                if (term.kind == Term::PARAMETER) return true;
                if (term.kind == Term::GROUP && holds_parameter(term.from, term.to)) return true;
            }
            return false;
        }

        Match expand(const std::string& name, const size_t from, const size_t to, const size_t pos) {
            const auto found = context.macros.find(name);
            if (found == context.macros.end()) return Match{};

            // any of the macros that name kept may be the text this expansion was written for
            for (const auto& macro : found->second) {
                const Match match = replay(macro, from, to, pos);
                if (match.ok) return match;
            }
            return Match{};
        }

        Match replay(const Macro& macro, const size_t from, const size_t to, const size_t pos) {
            size_t at = pos;
            size_t arg = from;

            Match out;
            out.ok = true;
            // an expansion stands for the terms the macro it read was written with
            out.terms = macro.size();

            for (const auto& step : macro) {
                if (step.kind == MacroStep::PARAMETER) {
                    if (arg >= to) return Match{};
                    Match read = match_term(arg, arg - from, at);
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
            if (arg != to) return Match{};
            out.len = at - pos;
            return out;
        }

        // Errors

        static void add_error(std::vector<err::CST::Error>& errors, const err::CST::Error& error) {
            for (const auto& one : errors) {
                if (one.code == error.code && one.refs == error.refs) return;
            }
            errors.push_back(error);
        }

        static std::string describe(const Term& term) {
            switch (term.kind) {
                case Term::LITERAL: return "'" + std::string(term.text) + "'";
                case Term::CHARMAP: return charmap_text(term.ranges, term.range_count);
                case Term::RULE: return term.text;
                case Term::GROUP: return "a group";
                case Term::PARAMETER: return "a parameter";
                case Term::MACRO: return "@" + std::string(term.text);
                case Term::STACK: return "%" + std::string(term.text);
                case Term::END: return "the end of the text";
                case Term::CHOICE: return "a choice";
            }
            return "a term";
        }

        static std::string charmap_text(const Range* ranges, const uint32_t count) {
            std::string text = "[";
            for (uint32_t at = 0; at < count; at++) {
                text += escaped(ranges[at].from);
                if (ranges[at].to != ranges[at].from) {
                    text += '-';
                    text += escaped(ranges[at].to);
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

        static void mark_children_errors(CST::Node& node) {
            for (auto& child : node.children) mark_children_errors(child);
            for (const auto& child : node.children) {
                if (child.errors.size() > 0 || child.child_has_error) node.child_has_error = true;
            }
        }
    };

    struct res_t {
        const bool ok;
        const CST::Node* cst = nullptr;
        const std::vector<err::CST::Error> errors;
    };

    inline const res_t parse(const Grammar& grammar, std::string input, Context context = {}) {
        Parser reader(grammar, input, std::move(context));

        // the text as the grammar reads it, and the same again keeping what it cannot read
        Match match = reader.match("grammar", 0);
        if (!match.ok || match.len < input.size()) match = reader.recover();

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


