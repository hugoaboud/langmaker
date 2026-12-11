#pragma once

#include "schema.h"

#include <cstdint>
#include <deque>
#include <iterator>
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

        /* The value a stack read last at a depth, which it is read as again after the rule
           which read it ends: an expander of a root-permanent stack is not read twice. */
        std::unordered_map<std::string, std::unordered_map<uint32_t, std::string>> settled = {};

        /** One value a settled stack had, which a rule puts back where it reads nothing. */
        struct Settled {
            std::string stack = {};
            uint32_t depth = 0;
            bool had = false;
            std::string text = {};
        };

        std::vector<Settled> settled_log = {};

        /** How many values each stack held, and how many settled values a rule started with. */
        struct Captures {
            std::unordered_map<std::string, size_t> sizes = {};
            size_t settled = 0;
        };

        uint32_t nesting = 0;
        uint32_t stack_version = 0;

        /* Whether the grammar holds a stack at all, and which of its rules read one: what a
           rule which reads a stack read depends on the values of it, and on the depth it is
           read at, so a memo of that rule holds for one depth, and the memo of every other
           rule holds wherever it is read. */
        bool reads_stacks = false;
        std::vector<bool> rule_reads_stack = {};

        /** A term the grammar wanted at a place, and did not read: a text nothing reads is
            told as the place it stopped being read, and as what was wanted there. */
        struct Wanted {
            size_t pos = 0;
            std::string term = {};
        };

        /* What the grammar wanted furthest into the text, and where: a text which stops
           being read says the place it stopped at, and what the grammar would have read
           there, which is what a reader is told of it. */
        Wanted deepest = {};
        bool deepest_any = false;

        /* The rule being read, which is what a term of it is called when it is a set of
           characters: a name or a number is a rule a document writes, not a set of bytes. */
        std::string rule_reading = {};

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
            this->find_stack_readers();
        }

        /** Says which rules read a stack, and which of them read one by reading a rule or a
            macro which does: a rule of no stack reads the same text wherever it stands in the
            document, so a match of it is the same wherever it is read, and a rule which reads
            a stack is read at the depth it stands at. */
        void find_stack_readers() {
            const size_t count = this->grammar.rule_count;
            this->rule_reads_stack.assign(count, false);
            if (!this->reads_stacks) return;

            // the rules which name each rule, so the rules which read a stack are walked up
            // to the ones which read them, and no further
            std::vector<std::vector<uint32_t>> namers = std::vector<std::vector<uint32_t>>(count);
            std::vector<uint32_t> reading = {};

            for (uint32_t at = 0; at < count; at++) {
                const Rule& one = this->rule(at);
                std::vector<uint32_t> named = {};

                this->name_rules(one.from, one.to, named);
                for (const uint32_t below : named) namers[below].push_back(at);

                if (this->reads_stack_between(one.from, one.to)) reading.push_back(at);
            }

            while (!reading.empty()) {
                const uint32_t at = reading.back();
                reading.pop_back();
                if (this->rule_reads_stack[at]) continue;

                this->rule_reads_stack[at] = true;
                for (const uint32_t above : namers[at]) {
                    if (!this->rule_reads_stack[above]) reading.push_back(above);
                }
            }
        }

        /** The rules a range of terms names, which are the ones a rule is read by. */
        void name_rules(const size_t from, const size_t to, std::vector<uint32_t>& out) const {
            for (size_t at = from; at < to; at++) {
                const Term& one = this->term(at);
                if (one.kind == Term::GROUP) {
                    this->name_rules(one.from, one.to, out);
                    continue;
                }
                if (one.kind != Term::RULE && one.kind != Term::MACRO) continue;
                const auto found = this->index.find(one.text);
                if (found != this->index.end()) out.push_back(found->second);
            }
        }

        /** Whether the terms of a range read a stack, which only a rule of it says directly. */
        bool reads_stack_between(const size_t from, const size_t to) const {
            for (size_t at = from; at < to; at++) {
                const Term& one = this->term(at);
                if (one.kind == Term::STACK) return true;
                if (one.kind == Term::GROUP && this->reads_stack_between(one.from, one.to)) return true;
            }
            return false;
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
            const bool same_stack = !this->rule_reads_stack[at] || (entry.stack_version == stack_version && entry.nesting == nesting);
            // a rule grows to the longest text it reads, which is a rule read again in the
            // phase it was read in: what recovery read of a text is a tree of its own, and a
            // match read before recovery says nothing of the tree recovery reads
            const bool same_phase = entry.recovery == recovering;
            if (!entry.cached || entry.cycle_depth < depth[pos] || !same_stack || (!clean && !same_phase)) {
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
                    const std::string outer_rule = rule_reading;
                    rule_reading = this->rule(at).name;
                    entry.in_rec_path = true;
                    while (true) {
                        // the values a stack held before the rule are kept where it read none
                        const Captures before = this->captured();
                        Match next = match_alternatives(this->rule(at).from, this->rule(at).to, pos, this->rule(at).from);
                        // the values the rule read of a stack are dropped where it ends, and
                        // a rule which read nothing puts back the values it started with
                        if (reads_stacks) this->unnest(this->nesting, !next.ok, before);
                        // a rule grows to the longest text it reads within a phase: a match
                        // read by another phase is no seed for the growth of this one, and a
                        // rule which reads no more of the text than the seed it grew from has
                        // grown as far as it goes, which is where a rule which reads nothing
                        // stops instead of growing in a loop of its own
                        const bool same_read = entry.cached && entry.recovery == recovering;
                        if (same_read && __SYNTAX_TAKEN(next) <= __SYNTAX_TAKEN(entry.match)) break;
                        entry.match = std::move(next);
                        entry.cached = true;
                        entry.recovery = recovering;
                        entry.stack_version = stack_version;
                        entry.nesting = nesting;
                        if (!entry.in_left_rec_cycle) break;
                        entry.cycle_depth = ++depth[pos];
                    }
                    entry.in_rec_path = false;
                    entry.recovery = recovering;
                    rule_reading = outer_rule;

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

            while (pos < len) {
                // what the grammar wanted is kept as the text is read on: a place which was
                // read again says nothing of a place before it
                const Match match = this->match("grammar", pos);

                if (match.len > 0 && reads_text(pos, match.len)) {
                    pos += match.len;
                    out.len = pos;
                    out.nodes.insert(out.nodes.end(), match.nodes.begin(), match.nodes.end());
                    // the errors of the start rule itself have no node of their own
                    for (const auto& error : match.errors) add_error(out.errors, error);
                    continue;
                }

                // a run of text nothing reads is one node, and one error: what the language
                // expected where the run starts, said once for the whole run
                if (out.nodes.size() > 0 && out.nodes.back().kind == CST::Node::SYNTAX_ERROR && out.nodes.back().end == pos) {
                    out.nodes.back().end = pos + 1;
                }
                else {
                    out.nodes.push_back(__SYNTAX_ERROR_NODE(0, pos, pos + 1));
                    // where the grammar stopped reading is where the text is not read, and
                    // what it wanted there is what the reader is told
                    add_error(out.nodes.back().errors, wanted_error(pos));
                }
                pos++;
                out.len = pos;
            }

            return out;
        }

        /** What the start rule read of the text, which is the tree of it: the reading is given
            away, since no other reading of the text says the tree of it. */
        Match take(const std::string& name, const size_t pos) {
            const auto found = index.find(name);
            if (found == index.end()) return Match{};
            return std::move(memo[found->second][pos].match);
        }

        // Grammar

        Match match_alternatives(const size_t from, const size_t to, const size_t pos, const size_t base) {
            Match best;
            size_t start = from;
            bool any = false;

            for (size_t at = from; at <= to; at++) {
                if (at < to && this->term(at).kind != Term::CHOICE) continue;
                Match match = match_sequence(start, at, pos, base);
                if (match.ok) return match;
                if (!any || match.len > best.len) {
                    best = std::move(match);
                    any = true;
                }
                start = at + 1;
            }

            // no alternative matches: what the one that got the furthest wanted is why the
            // text is not read, so it is said where it stopped
            return best;
        }

        Match match_sequence(const size_t from, const size_t to, const size_t pos, const size_t base) {
            Match out;
            out.ok = true;
            size_t at = pos;
            size_t index = from - base;

            for (size_t i = from; i < to; i++) {
                Match one = match_term(i, index, at);
                // a term which reads nothing stops the sequence, and says what it wanted: the
                // terms it read before it are kept, so the tree of the text is its parts
                if (!one.ok) {
                    if (__SYNTAX_NEEDED(this->term(i).modifier)) want(at, described(i));
                    out.ok = false;
                    out.errors = std::move(one.errors);
                    out.len += one.len;
                    out.nodes.insert(out.nodes.end(), std::make_move_iterator(one.nodes.begin()), std::make_move_iterator(one.nodes.end()));
                    return out;
                }
                at += one.len;
                index += one.terms;
                out.len += one.len;
                out.nodes.insert(out.nodes.end(), std::make_move_iterator(one.nodes.begin()), std::make_move_iterator(one.nodes.end()));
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
                out.nodes.insert(out.nodes.end(), std::make_move_iterator(one.nodes.begin()), std::make_move_iterator(one.nodes.end()));
                it += one.len;
                count++;
                // a term that read nothing ends a repetition: it would read nothing again
                if (!__SYNTAX_MANY(this->term(at).modifier) || one.len == 0) break;
            }

            // a term the grammar requires, and the text does not have, is what the grammar
            // wanted where it stopped: one which is not required reads nothing, and says so
            // to no one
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
                    if (!matched) {
                        errors.push_back(unexpected(pos, describe(term)));
                        break;
                    }
                    nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + __SYNTAX_SIZE(term.text)));
                    it += __SYNTAX_SIZE(term.text);
                    break;
                }
                case Term::CHARMAP: {
                    matched = __SYNTAX_CHARMAP(term.ranges, term.range_count);
                    if (!matched) {
                        errors.push_back(unexpected(pos, describe(term)));
                        break;
                    }
                    nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + 1));
                    it++;
                    break;
                }
                case Term::RULE: {
                    Match read = match(term.text, pos);
                    matched = read.ok;
                    if (!matched) {
                        // what the rule read of the text before it stopped is kept, so the
                        // tree of a text which is not read holds the parts of it which are
                        errors = std::move(read.errors);
                        nodes = std::move(read.nodes);
                        it += read.len;
                        // a text which is recovered keeps the parts of it a rule read as
                        // the node of that rule, so a rule is a node of the tree of a
                        // document which is being written, and not a hole in it: what a
                        // reader marks is the text the rule did not read
                        this->keep_partial(term.text, index, pos, it - pos, nodes, errors);
                        // a text which stops being read stops at a term the grammar needs:
                        // the rule of it is what a reader is told the text is not
                        if (__SYNTAX_NEEDED(term.modifier)) want(pos, term.text);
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
                        nodes = std::move(read.nodes);
                        it += read.len;
                        break;
                    }
                    nodes.push_back(__SYNTAX_GROUP_NODE(index, pos, pos + read.len));
                    nodes.back().children = std::move(read.nodes);
                    nodes.back().errors = std::move(read.errors);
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
                    // the node of the macro stays where the expansion is written, as the
                    // node of a rule stays where the rule is named
                    nodes.push_back(__SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len));
                    nodes.back().children = std::move(read.nodes);
                    nodes.back().errors = std::move(read.errors);
                    it += read.len;
                    break;
                }
                case Term::END: {
                    // the end of the text reads nothing, and it is where the text ends
                    matched = it >= len;
                    if (!matched) errors.push_back(unexpected(pos, describe(term)));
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
                    // the node of the stack stays where the stack is read, as the node of a
                    // rule stays where the rule is named
                    nodes.push_back(__SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len));
                    nodes.back().children = std::move(read.nodes);
                    nodes.back().errors = std::move(read.errors);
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

            if (!matched) {
                return { .ok = false, .len = it - pos, .terms = terms, .errors = std::move(errors), .nodes = std::move(nodes) };
            }
            return { .ok = true, .len = it - pos, .terms = terms, .errors = std::move(errors), .nodes = std::move(nodes) };
        }

        /**
            Keeps the parts of a text a rule read before it stopped as the node of that rule,
            which is what a text being written is read as.

            A text which is not one of a language yet is a text which is being written: what
            recovery could read of it is the tree of it, so a document is a tree with a hole
            where it is not read, and not a text with no tree at all. The node a rule read of
            itself is the node a reader of the tree draws the parts of it with, and the error
            which says what it wanted is where the parts stop.
        */
        void keep_partial(const char* name, const size_t index, const size_t pos, const size_t length, std::vector<CST::Node>& nodes, const std::vector<err::CST::Error>& errors) {
            // what a rule read of itself out of recovery is the node of a rule which did not
            // end, and a text which is not being recovered is a text whose tree is not drawn
            if (!recovering || nodes.empty() || length == 0) return;

            CST::Node one = __SYNTAX_RULE_NODE(name, index, pos, pos + length);
            one.children = std::move(nodes);
            // the error of the rule is said where the rule stopped, and it is said once: the
            // errors of the match it read are the ones the caller keeps as well
            one.errors = errors;

            nodes.clear();
            nodes.push_back(std::move(one));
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
                const auto past = this->settled.find(term.text);
                if (past != this->settled.end()) {
                    const auto one = past->second.find(this->nesting);
                    if (one != past->second.end()) {
                        Match read = this->as_literal(one->second, pos);
                        // the value is kept again at the depth, so the rules below this one
                        // grow from it as they did from the rule which first read it
                        if (read.ok) {
                            this->stacks[term.text].push_back({ .text = one->second, .depth = this->nesting });
                            this->stack_version++;
                        }
                        return read;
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
                ? this->match_sequence(stack_from, stack_to, pos, rule.from)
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
                    Match read = this->match_sequence(from, to, it, base);
                    if (!read.ok) return Match{};
                    terms += read.terms;
                    nodes.insert(nodes.end(), std::make_move_iterator(read.nodes.begin()), std::make_move_iterator(read.nodes.end()));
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

        /** How many values each stack holds, before a rule reads the text of it. */
        Captures captured() const {
            Captures out = {};
            for (const auto& held : this->stacks) out.sizes.emplace(held.first, held.second.size());
            out.settled = this->settled_log.size();
            return out;
        }

        /** Keeps the value a stack read at a depth, which a later rule reads as it is. */
        void settle(const std::string& stack, const uint32_t depth, const std::string& text) {
            auto& held = this->settled[stack];
            const auto found = held.find(depth);
            this->settled_log.push_back({
                .stack = stack,
                .depth = depth,
                .had = found != held.end(),
                .text = found == held.end() ? std::string() : found->second
            });
            held[depth] = text;
        }

        /**
            Drops the values settled below a depth, which are the ones the rules a rule read
            kept: a level of a text is read at the level of the rule which holds it, so the
            value a depth grew to is the one the rules of a rule read, and a rule which is
            read after it grows its own. A text read at the first depth keeps the value it
            read for the whole of the document, which is what a text of one level is.
        */
        void drop_below(const uint32_t depth) {
            if (!this->reads_stacks) return;

            std::vector<uint32_t> below = {};
            for (auto& held : this->settled) {
                below.clear();
                for (const auto& one : held.second) {
                    if (one.first > depth) below.push_back(one.first);
                }
                for (const uint32_t at : below) {
                    // the value is put back by the rule which read nothing, as it was there
                    this->settled_log.push_back({ .stack = held.first, .depth = at, .had = true, .text = held.second[at] });
                    held.second.erase(at);
                    this->stack_version++;
                }
            }
        }

        /** Puts back the values a rule which read nothing started with. */
        void unsettle(const size_t before) {
            while (this->settled_log.size() > before) {
                const Settled& one = this->settled_log.back();
                auto found = this->settled.find(one.stack);
                if (found != this->settled.end()) {
                    if (one.had) found->second[one.depth] = one.text;
                    else found->second.erase(one.depth);
                }
                this->settled_log.pop_back();
            }
        }

        /** Drops the values a stack read inside the rule being read at `depth`: the value a
            root-permanent stack read is kept at its depth, so the rule after it reads the
            same value, and a rule which read nothing puts back the values it started with. */
        void unnest(const uint32_t depth, const bool failed, const Captures& before) {
            // a rule which read nothing is no part of the text, so the stacks are as they
            // were before it: a value a sibling kept is not dropped by a failed one
            if (failed) {
                for (auto& held : this->stacks) {
                    const auto found = before.sizes.find(held.first);
                    const size_t keep = found == before.sizes.end() ? 0 : found->second;
                    if (held.second.size() > keep) {
                        held.second.resize(keep);
                        this->stack_version++;
                    }
                }
                this->unsettle(before.settled);
                return;
            }

            for (auto& held : this->stacks) {
                std::vector<Capture>& captures = held.second;
                const auto found = this->index.find(held.first);
                const bool permanent = found != this->index.end() && this->rule(found->second).root_permanent;

                while (!captures.empty() && captures.back().depth >= depth) {
                    // the value of a root-permanent stack is kept at its depth, so the rule
                    // after it reads the same value instead of reading the expanders again
                    if (permanent) this->settle(held.first, captures.back().depth, captures.back().text);
                    captures.pop_back();
                    this->stack_version++;
                }
            }

            // the levels below the one which ends were grown by the rules this one read, so a
            // rule read after it grows them from its own value: a level is as indented as the
            // rule which holds it, and not as the rule which held it in another block
            this->drop_below(depth);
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
            if (found != context.macros.end()) {
                // any of the macros that name kept may be the text this expansion was written for
                for (const auto& macro : found->second) {
                    const Match match = replay(macro, from, to, pos);
                    if (match.ok) return match;
                }
                return Match{};
            }

            // a macro whose rule was not read before the expansion reads the rule itself, as
            // a rule written by name does; a rule with parameters is read only by an
            // expansion which fills them
            const auto at = index.find(name);
            if (at == index.end()) return Match{};
            const Rule& rule = this->rule(at->second);
            if (!rule.is_macro || holds_parameter(rule.from, rule.to)) return Match{};

            // the rule keeps what it reads, for the expansions which follow this one
            return match(name, pos);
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

        /** Keeps what the grammar wanted furthest into the text, and the last of the terms it
            wanted where it stopped: the outermost one says what a reader needs to know. */
        void want(const size_t pos, const std::string& term) {
            if (deepest_any && pos < deepest.pos) return;
            deepest = { .pos = pos, .term = term };
            deepest_any = true;
        }

        /** Keeps an error once for each place it is at: a term which reads nothing is what
            the terms after it fail on, and the first of them is the error a reader is told. */
        static void add_error(std::vector<err::CST::Error>& errors, const err::CST::Error& error) {
            for (const auto& one : errors) {
                if (one.start != err::NOPOS && one.start == error.start) return;
                if (one.start == err::NOPOS && error.start == err::NOPOS && one.code == error.code && one.refs == error.refs) return;
            }
            errors.push_back(error);
        }

        /** What a term which read nothing stands for in what a reader is told: the text it is
            written as, or the rule it is read by when it is a set of characters, since a set
            of characters is a name or a number to whoever writes a document. */
        std::string described(const size_t at) const {
            const Term& one = this->term(at);
            if (one.kind == Term::CHARMAP && !rule_reading.empty()) return rule_reading;
            return describe(one);
        }

        /** What a text nothing reads was told to be: the terms the grammar wanted furthest
            into it, which is where it stopped being read. */
        err::CST::Error wanted_error(const size_t pos) const {
            // the grammar says where it stopped reading, and what it would have read there
            if (deepest_any && deepest.pos >= pos) return unexpected(deepest.pos, deepest.term);
            return { .code = err::CST::UNREAD_TEXT, .refs = { "grammar" }, .start = (uint32_t) pos, .end = (uint32_t) (pos + 1) };
        }

        /** Whether what a rule read is text of the language, and not the spaces between the
            texts of it: the spaces before a text nothing reads belong to it. */
        bool reads_text(const size_t pos, const size_t length) const {
            for (size_t at = pos; at < pos + length && at < this->len; at++) {
                const char ch = this->input[at];
                if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') return true;
            }
            return false;
        }

        /** What a term says which read nothing: what the language expected at a place, and
            where it is, so an error is a place in the document and not the whole of it. */
        err::CST::Error unexpected(const size_t pos, const std::string& expected) const {
            if (pos >= this->len) {
                // nothing is there to be marked: the text ends where the term is required
                return { .code = err::CST::UNEXPECTED_END, .refs = { expected }, .start = (uint32_t) pos, .end = (uint32_t) pos };
            }
            return { .code = err::CST::UNEXPECTED_TEXT, .refs = { expected }, .start = (uint32_t) pos, .end = (uint32_t) (pos + 1) };
        }


        std::string describe(const Term& term) const {
            switch (term.kind) {
                case Term::LITERAL: return "'" + std::string(term.text) + "'";
                case Term::CHARMAP: return charmap_text(term.ranges, term.range_count);
                case Term::RULE: return term.text;
                case Term::GROUP: return describe_group(term);
                case Term::PARAMETER: return "a parameter";
                case Term::MACRO: return "@" + std::string(term.text);
                case Term::STACK: return "%" + std::string(term.text);
                case Term::END: return "the end of the text";
                case Term::CHOICE: return "a choice";
            }
            return "a term";
        }

        /** What a group stands for: the rules its alternatives are, when they are rules, so a
            text which is not read is told what the grammar would have read there. */
        std::string describe_group(const Term& term) const {
            std::vector<std::string> parts = {};
            bool rules = true;

            for (size_t at = term.from; at < term.to; at++) {
                const Term& one = this->term(at);
                if (one.kind == Term::CHOICE) continue;
                // the first term of an alternative is what the alternative stands for
                if (at > term.from && this->term(at - 1).kind != Term::CHOICE) continue;
                if (one.kind != Term::RULE) rules = false;
                if (parts.size() < 3) parts.push_back(this->describe(one));
            }
            if (!rules || parts.empty()) return "a group";

            std::string text = {};
            for (size_t at = 0; at < parts.size(); at++) {
                if (at > 0) text += at + 1 == parts.size() ? " or " : ", ";
                text += parts[at];
            }
            return text;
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
        const Match& read = reader.match("grammar", 0);
        const bool whole = read.ok && read.len >= input.size();

        // what the grammar wanted where it stopped, which is the error of a text it does not
        // read, and not what the recovery of it says: a text is not of a language because
        // recovery read the whole of it
        const err::CST::Error stopped = whole ? err::CST::Error{} : reader.wanted_error(read.len);

        // the nodes of the text are the tree of it, so the reading which read them is taken
        Match match = whole ? reader.take("grammar", 0) : reader.recover();

        // the text the start rule read, and the nodes of the terms it read it with
        CST::Node* cst = new CST::Node(__SYNTAX_NODE(GRAMMAR, "grammar", 0, 0, match.len));
        cst->children = std::move(match.nodes);

        // the errors of the start rule itself, and where recovery found nothing to say of
        // the text: a text is not of a language because recovery read the whole of it
        cst->errors = std::move(match.errors);
        Parser::mark_children_errors(*cst);
        CST::link_parents(*cst);

        // a place in the document holds one error: the terms around it are what follows
        // from it, and a reader is told it once
        std::vector<err::CST::Error> collected = {};
        std::vector<err::CST::Error> errors = {};
        cst->collect_errors(collected);
        for (const auto& error : collected) Parser::add_error(errors, error);

        // what the grammar wanted where it stopped is the error of a text the recovery of it
        // says nothing more about
        if (!whole && errors.empty()) errors.push_back(stopped);

        return {
            .ok = errors.empty(),
            .cst = cst,
            .errors = std::move(errors)
        };
    }
}


