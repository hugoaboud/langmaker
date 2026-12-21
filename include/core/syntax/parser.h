#pragma once

#include "schema.h"

#include <cstdint>
#include <cstring>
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
        uint32_t len = 0;
        uint16_t terms = 1;
        std::vector<err::CST::Error> errors = {};
        /* The nodes the match read, which a node of the tree holds as they are: what a rule
           read at a place is one tree, and it is held by each of the nodes which read it. */
        CST::Kids nodes = {};
    };

    /** The place a rule is read at, which is the rule and where in the text it is read, and
        where what it read is kept: the places a text is read at are a table of their own, so
        what a place read is held once, and the table of the places is made of slots alone. */
    struct MemoKey {
        uint32_t rule = 0;
        uint32_t pos = 0;
        uint32_t at = 0;

        bool operator==(const MemoKey& other) const {
            return this->rule == other.rule && this->pos == other.pos;
        }
    };

    struct MemoKeyHash {
        size_t operator()(const MemoKey& one) const {
            // the place of a rule read is spread over the table by both of its numbers, since
            // a rule is read at the places of a text, and not over the whole of it
            const uint64_t at = ((uint64_t) one.rule << 32) | one.pos;
            return (size_t) (at * 0x9E3779B97F4A7C15ull >> 32);
        }
    };

    /** What a term of a rule read: the text of it, and the nodes of it, which are handed on
        to the term which read it, and are no list a tree holds. */
    struct Reading {
        bool ok = false;
        uint32_t len = 0;
        uint16_t terms = 1;
        std::vector<err::CST::Error> errors = {};
        std::vector<CST::Node> nodes = {};
    };

    /** Squirrel Memo: ... */
    struct Memo {
        Match match = {};
        bool cached = false;
        bool in_rec_path = false;
        bool in_left_rec_cycle = false;
        bool recovery = false;
        uint32_t cycle_depth = 0;
        uint32_t stack_version = 0;
        uint32_t nesting = 0;
    };

    /** Squirrel Parser */
    struct Parser {

        Context context;

        const Grammar& grammar;
        const std::string& input;
        const size_t len;

        bool recovering = false;

        std::unordered_map<std::string, size_t> index = {};

        /* What each rule read at each place it was read, which is what a rule read again at a
           place reads: a text is read at the places the rules of it name, so the memo of a
           parse holds the places it read, and not a place of the text for every rule. */
        std::vector<MemoKey> memo_keys = {};
        std::vector<Memo> memo_values = {};
        size_t memo_used = 0;
        std::vector<uint32_t> depth = {};

        /** One value a stack read: the text of it, which is a range of the text of the
            document, and the depth the rule which read it was at. */
        struct Capture {
            uint32_t from = 0;
            uint32_t to = 0;
            uint32_t depth = 0;
        };

        /** The value a root-permanent stack read at a level, which a rule reads again as it
            is where it reads that level after it ended: the rule which read it, the value it
            grew from, and what it read. A level is the value of the rule which holds it, so
            the value which grew it says which level of the text it is. */
        struct Settled {
            uint32_t depth = 0;
            /* The rule whose terms read the stack, which is the rule a level is read by. */
            const char* rule = "";
            /* The value the level grew from, which is empty where the level is the root. */
            Capture parent = {};
            Capture text = {};
        };

        /** A stack of a grammar: the rule of it, the values it read, and the values it read
            at a level, which a rule reads again after the rule which read them ended. */
        struct Stack {
            bool root_permanent = false;
            std::vector<Capture> values = {};
            std::vector<Settled> settled = {};
        };

        /* The values each stack read, innermost last, the depth of the rule being read, and
           how often a stack changed: a read made before a change is not reused after it. */
        std::vector<Stack> stacks = {};

        /** Where the stack of a rule is in the list of them, which a rule of a grammar is
            read with: a stack is read at the places a rule names it, and not by its name. */
        std::unordered_map<const char*, uint32_t> stack_at = {};

        /** The rule a name a term of the grammar is written with is, which a rule is read by
            where a term names it. */
        std::unordered_map<const char*, uint32_t> rule_at = {};

        /** One value a settled stack had, which a rule puts back where it reads nothing. */
        struct SettledLog {
            uint32_t stack = 0;
            Settled entry = {};
            bool had = false;
        };

        std::vector<SettledLog> settled_log = {};

        /* How many values each stack held where a rule started, and how many settled values it
           started with, which are kept in a stack of their own: a rule reads a rule. */
        std::vector<size_t> captured_sizes = {};

        /** The values each stack held where a rule started, and how many settled values it
            started with, which are forgotten where the rule ends. */
        struct Snapshot {
            size_t sizes_at = 0;
            size_t settled_at = 0;
            size_t count = 0;
        };

        std::vector<Snapshot> snapshots = {};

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
            size_t at = 0;
            /* The rule being read where the term was wanted, which is what a set of characters
               is called: a name or a number is a rule a document writes, and not bytes. */
            const char* rule = "";
            bool any = false;
        };

        /* What the grammar wanted furthest into the text, and where: a text which stops
           being read says the place it stopped at, and what the grammar would have read
           there, which is what a reader is told of it. */
        Wanted deepest = {};

        /* The rule being read, which is what a term of it is called when it is a set of
           characters: a name or a number is a rule a document writes, not a set of bytes. */
        const char* rule_reading = "";

        Parser(const Grammar& grammar, const std::string& input, Context context):
            grammar(grammar),
            input(input),
            len(input.size()),
            context(std::move(context)) {
            depth.resize(len + 1);
            for (uint32_t at = 0; at < grammar.rule_count; at++) {
                index.emplace(grammar.rules[at].name, at);
                if (grammar.rules[at].is_stack) {
                    this->reads_stacks = true;
                    // every stack of the grammar is made before a rule reads one: a rule keeps
                    // the values of every stack where it started, and puts them back where it
                    // reads nothing, which a stack made while it read would not be part of
                    this->stack_of(grammar.rules[at].name);
                }
            }
            this->find_stack_readers();
            this->memo_reset(1 << 14);
            this->memo_values.reserve(len > 4096 ? len * 4 : 16384);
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
            return this->match_at((uint32_t) found->second, pos);
        }

        /** The rule a name of a term is, which is read once for each name a grammar writes. */
        uint32_t rule_of(const char* name) {
            const auto at = this->rule_at.find(name);
            if (at != this->rule_at.end()) return at->second;

            const auto found = index.find(name);
            const uint32_t out = found == index.end() ? NO_RULE : (uint32_t) found->second;
            this->rule_at.emplace(name, out);
            return out;
        }

        Match match_at(const uint32_t at, const size_t pos) {
            // a stack keeps a value for each depth it read at, so a rule knows its own
            const uint32_t outer = this->nesting++;

            const Memo* held = this->memo_find(at, (uint32_t) pos);
            // a match with errors is only worth reusing in the phase it was read in, and one
            // which read a stack only where the stack and the depth it read at are the same
            const bool clean = held != nullptr && held->match.ok && held->match.errors.empty();
            const bool same_stack = !this->rule_reads_stack[at]
                || (held != nullptr && held->stack_version == stack_version && held->nesting == nesting);
            // a rule grows to the longest text it reads, which is a rule read again in the
            // phase it was read in: what recovery read of a text is a tree of its own, and a
            // match read before recovery says nothing of the tree recovery reads
            const bool same_phase = held != nullptr && held->recovery == recovering;
            const bool stale = held == nullptr || !held->cached || held->cycle_depth < depth[pos]
                || !same_stack || (!clean && !same_phase);

            if (stale) {
                if (held != nullptr && held->in_rec_path) {
                    // the rule is already being read here: it stands for its own fixed point
                    if (!held->cached) {
                        Memo& entry = this->memo_at(at, (uint32_t) pos);
                        entry.in_left_rec_cycle = true;
                        entry.cached = true;
                        entry.stack_version = stack_version;
                        entry.nesting = nesting;
                    }
                }
                else {
                    const char* outer_rule = rule_reading;
                    rule_reading = this->rule(at).name;
                    this->memo_at(at, (uint32_t) pos).in_rec_path = true;
                    // a rule which reads no stack, and names no rule which does, leaves the
                    // stacks as they were: the values of them are kept where a rule reads one
                    const bool tracked = reads_stacks && this->rule_reads_stack[at];
                    // a rule written as code is read by the function of it, which is what the
                    // parser the bundler wrote reads a document with
                    const Body body = this->grammar.bodies == nullptr ? nullptr : this->grammar.bodies[at];
                    while (true) {
                        // the values a stack held before the rule are kept where it read none
                        const size_t before = tracked ? this->captured() : 0;
                        Reading next = body != nullptr
                            ? body(*this, pos)
                            : match_alternatives(this->rule(at).from, this->rule(at).to, pos, this->rule(at).from);
                        // the values the rule read of a stack are dropped where it ends, and
                        // a rule which read nothing puts back the values it started with
                        if (tracked) this->unnest(this->nesting, !next.ok, before);
                        // reading the rule read the places it names, which may have grown the
                        // table of them, so the place of the rule is looked up again
                        Memo& entry = this->memo_at(at, (uint32_t) pos);
                        // a rule grows to the longest text it reads within a phase: a match
                        // read by another phase is no seed for the growth of this one, and a
                        // rule which reads no more of the text than the seed it grew from has
                        // grown as far as it goes, which is where a rule which reads nothing
                        // stops instead of growing in a loop of its own
                        const bool same_read = entry.cached && entry.recovery == recovering;
                        if (same_read && __SYNTAX_TAKEN(next) <= __SYNTAX_TAKEN(entry.match)) break;
                        entry.match = this->held(next);
                        entry.cached = true;
                        entry.recovery = recovering;
                        entry.stack_version = stack_version;
                        entry.nesting = nesting;
                        if (!entry.in_left_rec_cycle) break;
                        entry.cycle_depth = ++depth[pos];
                    }
                    Memo& entry = this->memo_at(at, (uint32_t) pos);
                    entry.in_rec_path = false;
                    entry.recovery = recovering;
                    rule_reading = outer_rule;

                    // a rule written `@name` keeps what it read, for the expansions of it
                    if (entry.match.ok && this->rule(at).is_macro) add_macro(this->rule(at), entry.match);
                }
                this->memo_at(at, (uint32_t) pos).cycle_depth = depth[pos];
            }

            this->nesting = outer;
            const Memo* read = this->memo_find(at, (uint32_t) pos);
            return read == nullptr ? Match{} : read->match;
        }

        Match recover() {
            recovering = true;

            Match out;
            out.ok = true;
            size_t pos = 0;
            std::vector<CST::Node> nodes = {};

            while (pos < len) {
                // what the grammar wanted is kept as the text is read on: a place which was
                // read again says nothing of a place before it
                const Match match = this->match("grammar", pos);

                if (match.len > 0 && reads_text(pos, match.len)) {
                    pos += match.len;
                    out.len = pos;
                    this->add_nodes(nodes, match.nodes);
                    // the errors of the start rule itself have no node of their own
                    for (const auto& error : match.errors) add_error(out.errors, error);
                    continue;
                }

                // a run of text nothing reads is one node, and one error: what the language
                // expected where the run starts, said once for the whole run
                if (nodes.size() > 0 && nodes.back().kind == CST::Node::SYNTAX_ERROR && nodes.back().end == pos) {
                    nodes.back().end = pos + 1;
                }
                else {
                    nodes.push_back(__SYNTAX_ERROR_NODE(0, pos, pos + 1));
                    // where the grammar stopped reading is where the text is not read, and
                    // what it wanted there is what the reader is told
                    add_error(nodes.back().errors, wanted_error(pos));
                }
                pos++;
                out.len = pos;
            }

            out.nodes.set(std::move(nodes));
            return out;
        }

        /** What the start rule read of the text, which is the tree of it: the reading is given
            away, since no other reading of the text says the tree of it. */
        Match take(const std::string& name, const size_t pos) {
            const auto found = index.find(name);
            if (found == index.end()) return Match{};
            return std::move(this->memo_at(found->second, pos).match);
        }

        /** The match of a rule read at a place, which holds the nodes of it as a list which
            every node of the tree which reads it holds. */
        static Match held(Reading& reading) {
            Match out;
            out.ok = reading.ok;
            out.len = reading.len;
            out.terms = reading.terms;
            out.errors = std::move(reading.errors);
            out.nodes.set(std::move(reading.nodes));
            return out;
        }

        static constexpr uint32_t NO_RULE = 0xFFFFFFFFu;

        /** Empties the table of what a rule read at a place, holding `slots` places. */
        void memo_reset(const size_t slots) {
            this->memo_keys.assign(slots, MemoKey{ .rule = NO_RULE, .pos = 0, .at = 0 });
            this->memo_used = 0;
        }

        /** Where a rule read at a place is kept, or the slot it is kept in where it is not
            kept yet: a place is looked up by the rule of it and by where it is. */
        size_t memo_slot(const uint32_t rule, const uint32_t pos) const {
            const size_t mask = this->memo_keys.size() - 1;
            size_t at = MemoKeyHash{}({ .rule = rule, .pos = pos }) & mask;
            while (true) {
                const MemoKey& one = this->memo_keys[at];
                if (one.rule == NO_RULE || (one.rule == rule && one.pos == pos)) return at;
                at = (at + 1) & mask;
            }
        }

        /** What a rule read at a place, which is nothing where it was not read there yet. */
        Memo* memo_find(const uint32_t rule, const uint32_t pos) {
            const size_t at = this->memo_slot(rule, pos);
            if (this->memo_keys[at].rule == NO_RULE) return nullptr;
            return &this->memo_values[this->memo_keys[at].at];
        }

        /** What a rule read at a place, which is read once and kept for the rules which read
            it again there. A slot is moved where the table grows, so what is read of a place
            is looked up again after a rule is read: it may have read the places which grew it. */
        Memo& memo_at(const uint32_t rule, const uint32_t pos) {
            Memo* found = this->memo_find(rule, pos);
            if (found != nullptr) return *found;

            // a table which is more than three quarters full is looked up slowly, so it is
            // made larger
            if ((this->memo_used + 1) * 4 > this->memo_keys.size() * 3) {
                this->memo_grow();
                return this->memo_at(rule, pos);
            }

            const size_t at = this->memo_slot(rule, pos);
            this->memo_keys[at] = { .rule = rule, .pos = pos, .at = (uint32_t) this->memo_values.size() };
            this->memo_used++;
            return this->memo_values.emplace_back();
        }

        /** Holds the places a parse read in a table of twice the slots, which are slots alone:
            what a place read is kept where it was kept, and is not moved. */
        void memo_grow() {
            std::vector<MemoKey> keys = std::move(this->memo_keys);

            this->memo_reset(keys.size() * 2);
            for (const MemoKey& one : keys) {
                if (one.rule == NO_RULE) continue;
                this->memo_keys[this->memo_slot(one.rule, one.pos)] = one;
                this->memo_used++;
            }
        }

        // Grammar

        Reading match_alternatives(const size_t from, const size_t to, const size_t pos, const size_t base) {
            Reading best;
            size_t start = from;
            bool any = false;

            for (size_t at = from; at <= to; at++) {
                if (at < to && this->term(at).kind != Term::CHOICE) continue;
                Reading match = match_sequence(start, at, pos, base);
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

        Reading match_sequence(const size_t from, const size_t to, const size_t pos, const size_t base) {
            Reading out;
            out.ok = true;
            size_t at = pos;
            size_t index = from - base;
            std::vector<CST::Node> nodes = {};

            for (size_t i = from; i < to; i++) {
                Reading one = match_term(i, index, at);
                // a term which reads nothing stops the sequence, and says what it wanted: the
                // terms it read before it are kept, so the tree of the text is its parts
                if (!one.ok) return this->stop(out, nodes, at, pos, i, one);
                at += one.len;
                index += one.terms;
                out.len += one.len;
                this->add_nodes(nodes, std::move(one.nodes));
            }

            out.nodes = std::move(nodes);
            return out;
        }

        /** The reading of a sequence of terms which stops at one of them, which read nothing
            where the text is: what the terms before it read is what the sequence read, and the
            term is what the grammar wanted there, where the text is one being written. */
        Reading stop(Reading& out, std::vector<CST::Node>& nodes, const size_t it, const size_t pos, const size_t at, Reading& one) {
            if (__SYNTAX_NEEDED(this->term(at).modifier)) this->want(it, at);
            out.ok = false;
            out.errors = std::move(one.errors);
            out.len = (uint32_t) (it - pos) + one.len;
            this->add_nodes(nodes, std::move(one.nodes));
            out.nodes = std::move(nodes);
            return out;
        }

        /** The reading of a sequence of terms which stops at one of them, which is a term of
            one kind: what a text being written could not read is said of it, and a text which
            is read is not told what it does not hold. */
        Reading stopped(Reading& out, std::vector<CST::Node>& nodes, const size_t it, const size_t pos, const size_t at) {
            Reading one;
            if (recovering) one.errors.push_back(unexpected(it, describe(this->term(at))));
            return this->stop(out, nodes, it, pos, at, one);
        }

        /** One read of a term of a grammar, which is what a term of a kind is read by: a term
            of a grammar written as code is read here where the code of it is the same for
            every grammar, and as the code the bundler wrote for it where it is not. */
        Reading step(const size_t at, const size_t index, const size_t pos) {
            return this->match_once(this->term(at), index, pos);
        }

        /** The text a term read, as the node of it. */
        static CST::Node text_node(const size_t index, const size_t start, const size_t end) {
            return __SYNTAX_TEXT_NODE(index, start, end);
        }

        /** A rule which did not read the text where a term names it, and the code of the rule
            read it: what a text being written read of the rule is kept as the node of it, and
            a text which is read is not told what it does not hold. */
        Reading rule_failed(const char* name, const size_t index, const size_t pos, Reading& one) {
            Reading failed;
            failed.ok = false;
            failed.len = one.len;
            failed.terms = one.terms;
            if (!recovering) return failed;

            std::vector<CST::Node> nodes = std::move(one.nodes);
            std::vector<err::CST::Error> errors = std::move(one.errors);
            this->keep_partial(name, index, pos, one.len, nodes, errors);
            failed.errors = std::move(errors);
            failed.nodes = std::move(nodes);
            return failed;
        }

        /** The node a rule read at a place, which holds what the rule read of the text as it
            is: a rule the code of which reads it where a term names it is no place of a
            parse, so the node of it is made here. */
        static CST::Node rule_node(const char* name, const size_t index, const size_t pos, Reading& one) {
            CST::Node out = __SYNTAX_RULE_NODE(name, index, pos, pos + one.len);
            out.children.set(std::move(one.nodes));
            out.errors = std::move(one.errors);
            return out;
        }

        /** Whether a set of characters of a grammar holds a byte, which the code a grammar is
            written as holds as the bits of it: a byte is held where its bit is set. */
        static bool held(const uint8_t* mask, const uint8_t ch) {
            return (mask[ch >> 3] & (uint8_t) (1u << (ch & 7))) != 0;
        }

        /** Reads the nodes of a rule read at a place into a list of them: a node of the tree
            is held as it is, and the list of the reading holds it as it is read. */
        static void add_nodes(std::vector<CST::Node>& out, const CST::Kids& nodes) {
            if (nodes.held == nullptr) return;
            out.insert(out.end(), nodes.held->begin(), nodes.held->end());
        }

        /** Reads the nodes of a reading into the list of the reading which read it, which are
            no list of a tree: they are handed on as they are, and not copied. */
        static void add_nodes(std::vector<CST::Node>& out, std::vector<CST::Node>&& nodes) {
            if (nodes.empty()) return;
            out.insert(out.end(), std::make_move_iterator(nodes.begin()), std::make_move_iterator(nodes.end()));
        }

        Reading match_term(const size_t at, const size_t index, const size_t pos) {
            const Term& term = this->term(at);

            // a run of text is one node of the tree, and not one node for each byte of it: a
            // reader of the tree draws the text a run read as a whole, so the run is read
            // here, and a node is made of all of it at once
            if (__SYNTAX_MANY(term.modifier) && term.predicate == Term::NONE
                && (term.kind == Term::CHARMAP || term.kind == Term::LITERAL)) {
                return this->read_run(term, index, pos);
            }

            Reading out;
            out.ok = true;
            size_t it = pos;
            unsigned count = 0;
            std::vector<CST::Node> nodes = {};

            /** The reading that did not match: why it did not is the error of the term. */
            Reading failed;

            while (true) {
                Reading one = match_once(this->term(at), index, it);
                if (!one.ok) {
                    failed = std::move(one);
                    break;
                }
                out.terms = one.terms;
                out.len += one.len;
                this->add_nodes(nodes, std::move(one.nodes));
                it += one.len;
                count++;
                // a term that read nothing ends a repetition: it would read nothing again
                if (!__SYNTAX_MANY(this->term(at).modifier) || one.len == 0) break;
            }

            // a term the grammar requires, and the text does not have, is what the grammar
            // wanted where it stopped: one which is not required reads nothing, and says so
            // to no one
            if (__SYNTAX_NEEDED(this->term(at).modifier) && count == 0) return failed;
            out.nodes = std::move(nodes);
            return out;
        }

        /** A term which reads a run of text, `*` or `+` of a set of characters or of a
            literal: the text it read is one node of the tree, which says where the run starts
            and where it ends. */
        Reading read_run(const Term& term, const size_t index, const size_t pos) {
            Reading out;
            out.ok = true;
            size_t it = pos;

            if (term.kind == Term::LITERAL) {
                const size_t size = __SYNTAX_SIZE(term.text);
                while (__SYNTAX_LITERAL(term.text)) it += size;
            }
            else {
                while (__SYNTAX_CHARMAP(term.ranges, term.range_count)) it++;
            }

            if (it == pos) {
                // a run a term requires, and the text does not have, is what the grammar
                // wanted where it stopped: one which is not required reads nothing, and says
                // so to no one
                if (__SYNTAX_NEEDED(term.modifier)) {
                    out.ok = false;
                    if (recovering) out.errors.push_back(unexpected(pos, describe(term)));
                }
                return out;
            }

            out.len = it - pos;
            out.nodes = { __SYNTAX_TEXT_NODE(index, pos, it) };
            return out;
        }

        Reading match_once(const Term& term, const size_t index, const size_t pos) {
            size_t it = pos;
            size_t terms = 1;
            std::vector<CST::Node> nodes;
            std::vector<err::CST::Error> errors;
            bool matched = true;

            switch (term.kind) {
                case Term::LITERAL: {
                    matched = __SYNTAX_LITERAL(term.text);
                    if (!matched) {
                        // what a text being written could not read is said of it, and what a
                        // text which is read could not read is no error of it
                        if (recovering) errors.push_back(unexpected(pos, describe(term)));
                        break;
                    }
                    nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + __SYNTAX_SIZE(term.text)));
                    it += __SYNTAX_SIZE(term.text);
                    break;
                }
                case Term::CHARMAP: {
                    matched = __SYNTAX_CHARMAP(term.ranges, term.range_count);
                    if (!matched) {
                        if (recovering) errors.push_back(unexpected(pos, describe(term)));
                        break;
                    }
                    nodes.push_back(__SYNTAX_TEXT_NODE(index, it, it + 1));
                    it++;
                    break;
                }
                case Term::RULE: {
                    const uint32_t named = this->rule_of(term.text);
                    if (named == NO_RULE) {
                        if (recovering) errors.push_back(unexpected(pos, describe(term)));
                        break;
                    }
                    Match read = this->match_at(named, pos);
                    matched = read.ok;
                    if (!matched) {
                        // what the rule read of the text before it stopped is kept, so the
                        // tree of a text which is not read holds the parts of it which are
                        it += read.len;
                        if (!recovering) break;
                        errors = std::move(read.errors);
                        this->add_nodes(nodes, std::move(read.nodes));
                        // a text which is recovered keeps the parts of it a rule read as
                        // the node of that rule, so a rule is a node of the tree of a
                        // document which is being written, and not a hole in it: what a
                        // reader marks is the text the rule did not read
                        this->keep_partial(term.text, index, pos, it - pos, nodes, errors);
                        // a text which stops being read stops at a term the grammar needs:
                        // the rule of it is what a reader is told the text is not
                        if (__SYNTAX_NEEDED(term.modifier)) want(pos, (size_t) (&term - this->grammar.terms));
                        break;
                    }
                    nodes.push_back(__SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len));
                    nodes.back().children = read.nodes;
                    // the rule says why what it read is not what it should be
                    nodes.back().errors = std::move(read.errors);
                    it += read.len;
                    break;
                }
                case Term::GROUP: {
                    Reading read = match_alternatives(term.from, term.to, pos, term.from);
                    matched = read.ok;
                    if (!matched) {
                        errors = std::move(read.errors);
                        this->add_nodes(nodes, std::move(read.nodes));
                        it += read.len;
                        break;
                    }
                    nodes.push_back(__SYNTAX_GROUP_NODE(index, pos, pos + read.len));
                    nodes.back().children.set(std::move(read.nodes));
                    nodes.back().errors = std::move(read.errors);
                    it += read.len;
                    break;
                }
                case Term::MACRO: {
                    // an expansion reads the text a macro of that name kept
                    Reading read = expand(term.text, term.from, term.to, pos);
                    matched = read.ok;
                    if (!matched) {
                        errors = std::move(read.errors);
                        break;
                    }
                    terms = read.terms;
                    // the node of the macro stays where the expansion is written, as the
                    // node of a rule stays where the rule is named
                    nodes.push_back(__SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len));
                    nodes.back().children.set(std::move(read.nodes));
                    nodes.back().errors = std::move(read.errors);
                    it += read.len;
                    break;
                }
                case Term::END: {
                    // the end of the text reads nothing, and it is where the text ends
                    matched = it >= len;
                    if (!matched && recovering) errors.push_back(unexpected(pos, describe(term)));
                    break;
                }
                case Term::STACK: {
                    // a stack reads the terms of it the first time, and the value it read
                    // before it, on the side of the terms which grow it, every time after
                    Reading read = this->stacked_term(term, pos);
                    matched = read.ok;
                    if (!matched) {
                        errors = std::move(read.errors);
                        break;
                    }
                    terms = read.terms;
                    // the node of the stack stays where the stack is read, as the node of a
                    // rule stays where the rule is named
                    nodes.push_back(__SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len));
                    nodes.back().children.set(std::move(read.nodes));
                    nodes.back().errors = std::move(read.errors);
                    it += read.len;
                    break;
                }
                case Term::PARAMETER: {
                    // out of an expansion, a parameter reads what it holds, as a group does
                    Reading read = match_alternatives(term.from, term.to, pos, term.from);
                    matched = read.ok;
                    if (!matched) {
                        errors = std::move(read.errors);
                        break;
                    }
                    nodes.push_back(__SYNTAX_GROUP_NODE(index, pos, pos + read.len));
                    nodes.back().children.set(std::move(read.nodes));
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
                return { .ok = false, .len = (uint32_t) (it - pos), .terms = (uint16_t) terms, .errors = std::move(errors), .nodes = std::move(nodes) };
            }
            return { .ok = true, .len = (uint32_t) (it - pos), .terms = (uint16_t) terms, .errors = std::move(errors), .nodes = std::move(nodes) };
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
            one.children.set(std::move(nodes));
            // the error of the rule is said where the rule stopped, and it is said once: the
            // errors of the match it read are the ones the caller keeps as well
            one.errors = errors;

            nodes.clear();
            nodes.push_back(std::move(one));
        }

        // Stacks

        /** Where the stack a rule is, which is read at every place a rule names it. */
        uint32_t stack_of(const char* name) {
            const auto found = this->stack_at.find(name);
            if (found != this->stack_at.end()) return found->second;

            const uint32_t at = (uint32_t) this->stacks.size();
            this->stack_at.emplace(name, at);
            this->stacks.emplace_back();
            return at;
        }

        /** The text a stack term reads here, and the value it keeps of it. */
        Reading stacked_term(const Term& term, const size_t pos) {
            const auto at = this->index.find(term.text);
            if (at == this->index.end()) return Reading{};
            const Rule& rule = this->rule(at->second);
            if (!rule.is_stack) return Reading{};

            const uint32_t stack = this->stack_of(rule.name);
            this->stacks[stack].root_permanent = rule.root_permanent;

            // a stack whose first value stays is read again as the literal it is, at the
            // depth it was read at: the expander terms of it are not read a second time
            if (rule.root_permanent) {
                // the value read last at the depth of the rule is the one it read before
                std::vector<Capture>& values = this->stacks[stack].values;
                for (auto one = values.rbegin(); one != values.rend(); one++) {
                    if (one->depth != this->nesting) continue;
                    return this->as_literal(*one, pos);
                }
                // the level of the rule which reads it, of the value it grows from, and of
                // the depth it stands at: a level which was read before is read as it was,
                // and a rule which reads the level grows its own
                const Settled level = {
                    .depth = this->nesting,
                    .rule = this->rule_reading,
                    .parent = values.empty() ? Capture{} : values.back()
                };
                for (const Settled& one : this->stacks[stack].settled) {
                    if (!same_level(one, level)) continue;
                    Reading read = this->as_literal(one.text, pos);
                    // the value is kept again at the depth, so the rules below this one
                    // grow from it as they did from the rule which first read it
                    if (read.ok) {
                        values.push_back({ .from = one.text.from, .to = one.text.to, .depth = this->nesting });
                        this->stack_version++;
                    }
                    return read;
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

            const bool first = this->stacks[stack].values.empty();
            // the value read before is taken here, since reading a text may read a stack the
            // list of them does not hold yet
            const Capture before = first ? Capture{} : this->stacks[stack].values.back();

            // the first value of a stack reads the terms of it, and the others read the
            // value read before them, on the side of the terms which grow it
            Reading out = first
                ? this->match_sequence(stack_from, stack_to, pos, rule.from)
                : this->grown(before, expander_first, grow_from, grow_to, rule.from, pos);
            if (!out.ok) return out;

            const Capture read = { .from = (uint32_t) pos, .to = (uint32_t) (pos + out.len), .depth = this->nesting };
            this->stacks[stack].values.push_back(read);
            // the value of a stack whose first value stays is the level of the rule which read
            // it, which the rules of that level read again as it is
            if (rule.root_permanent) {
                this->settle(stack, {
                    .depth = this->nesting,
                    .rule = this->rule_reading,
                    .parent = before,
                    .text = read
                });
            }
            this->stack_version++;

            return out;
        }

        /** The value a stack read before, as the literal it is, with the terms which grow it. */
        Reading grown(const Capture before, const bool expander_first, const size_t from, const size_t to, const size_t base, const size_t pos) {
            Reading out;
            out.ok = true;

            size_t it = pos;
            size_t terms = 0;
            std::vector<CST::Node> nodes = {};

            for (int side = 0; side < 2; side++) {
                // the terms of the grow, then the value, or the value and then the terms
                const bool value = expander_first ? side == 1 : side == 0;
                if (!value) {
                    Reading read = this->match_sequence(from, to, it, base);
                    if (!read.ok) return Reading{};
                    terms += read.terms;
                    this->add_nodes(nodes, std::move(read.nodes));
                    it += read.len;
                    continue;
                }
                Reading read = this->as_literal(before, it);
                if (!read.ok) return Reading{};
                this->add_nodes(nodes, std::move(read.nodes));
                it += read.len;
                terms++;
            }

            out.len = it - pos;
            out.terms = terms;
            out.nodes = std::move(nodes);
            return out;
        }

        /** A text a stack read before, read again as the literal it is. */
        Reading as_literal(const Capture text, const size_t pos) {
            Reading out;
            const size_t size = text.to - text.from;
            if (pos + size > this->len) return out;
            if (this->input.compare(pos, size, this->input, text.from, size) != 0) return out;
            out.ok = true;
            out.len = size;
            out.nodes = { __SYNTAX_TEXT_NODE(0, pos, pos + size) };
            return out;
        }

        /** How many values each stack holds, before a rule reads the text of it. */
        size_t captured() {
            const size_t at = this->snapshots.size();
            this->snapshots.push_back({
                .sizes_at = this->captured_sizes.size(),
                .settled_at = this->settled_log.size(),
                .count = this->stacks.size()
            });
            for (size_t one = 0; one < this->stacks.size(); one++) {
                this->captured_sizes.push_back(this->stacks[one].values.size());
            }
            return at;
        }

        /** Whether two captures are the same value of a stack: the text of it, where in the
            text of a document it is, and the depth it was read at. */
        static bool same_capture(const Capture& one, const Capture& other) {
            return one.from == other.from && one.to == other.to && one.depth == other.depth;
        }

        /** Whether a value a stack settled is the level a rule reads here, which is the one
            of the depth, of the rule, and of the value it grew from. */
        static bool same_level(const Settled& one, const Settled& other) {
            return one.depth == other.depth && one.rule == other.rule && same_capture(one.parent, other.parent);
        }

        /** Keeps the value a stack read at a level, which the rule which reads that level
            again reads as it is, and not as the expander terms of it. */
        void settle(const uint32_t at, const Settled& entry) {
            std::vector<Settled>& settled = this->stacks[at].settled;
            for (Settled& one : settled) {
                if (!same_level(one, entry)) continue;
                // the value is put back by the rule which read nothing, as it was there
                this->settled_log.push_back({ .stack = at, .entry = one, .had = true });
                one.text = entry.text;
                return;
            }
            this->settled_log.push_back({ .stack = at, .entry = entry, .had = false });
            settled.push_back(entry);
        }

        /**
            Drops the values settled at the levels a value of a stack grew, which are the ones
            the rules inside the rule which read it grew: a level is the value of the rule
            which holds it, so a level ends with the value it grew from. A text read at the
            first depth keeps the value it read for the whole of the document, which is what a
            text of one level is.
        */
        void drop_settled(const uint32_t at, const Capture& parent) {
            std::vector<Settled>& settled = this->stacks[at].settled;
            size_t kept = 0;
            for (size_t one = 0; one < settled.size(); one++) {
                if (!same_capture(settled[one].parent, parent)) {
                    settled[kept] = settled[one];
                    kept++;
                    continue;
                }
                // the value is put back by the rule which read nothing, as it was there
                this->settled_log.push_back({ .stack = at, .entry = settled[one], .had = true });
                this->stack_version++;
            }
            settled.resize(kept);
        }

        /** Puts back the values a rule which read nothing started with. */
        void unsettle(const size_t before) {
            while (this->settled_log.size() > before) {
                const SettledLog& one = this->settled_log.back();
                std::vector<Settled>& settled = this->stacks[one.stack].settled;
                if (one.had) {
                    bool held = false;
                    for (Settled& at : settled) {
                        if (!same_level(at, one.entry)) continue;
                        at.text = one.entry.text;
                        held = true;
                        break;
                    }
                    if (!held) settled.push_back(one.entry);
                }
                else {
                    for (size_t at = 0; at < settled.size(); at++) {
                        if (!same_level(settled[at], one.entry)) continue;
                        settled.erase(settled.begin() + at);
                        break;
                    }
                }
                this->settled_log.pop_back();
            }
        }

        /** Drops the values a stack read inside the rule being read at `depth`: the value a
            level read ends with the value which grew it, and a rule which read nothing puts
            back the values it started with. */
        void unnest(const uint32_t depth, const bool failed, const size_t before) {
            const Snapshot snapshot = this->snapshots[before];

            // a rule which read nothing is no part of the text, so the stacks are as they
            // were before it: a value a sibling kept is not dropped by a failed one
            if (failed) {
                for (size_t one = 0; one < snapshot.count; one++) {
                    std::vector<Capture>& values = this->stacks[one].values;
                    const size_t keep = this->captured_sizes[snapshot.sizes_at + one];
                    if (values.size() > keep) {
                        values.resize(keep);
                        this->stack_version++;
                    }
                }
                this->unsettle(snapshot.settled_at);
                this->forget(before);
                return;
            }

            for (size_t one = 0; one < this->stacks.size(); one++) {
                Stack& stack = this->stacks[one];
                while (!stack.values.empty() && stack.values.back().depth >= depth) {
                    const Capture read = stack.values.back();
                    stack.values.pop_back();
                    // the levels the value read are the ones the rules inside this one grew,
                    // and they end with it: a rule read after it grows its own
                    this->drop_settled((uint32_t) one, read);
                    this->stack_version++;
                }
            }

            this->forget(before);
        }

        /** Forgets the values a rule started with, which it read a text of its own since. */
        void forget(const size_t before) {
            this->captured_sizes.resize(this->snapshots[before].sizes_at);
            this->snapshots.resize(before);
        }

        // Macros

        void add_macro(const Rule& rule, const Match& match) {
            Macro macro;
            add_steps(macro, rule.from, rule.to, match.nodes);

            // a macro which kept the text another one kept reads the same text where it is
            // expanded, so one of the two says what both of them say
            std::vector<Macro>& kept = context.macros[rule.name];
            for (const Macro& one : kept) {
                if (same_macro(one, macro)) return;
            }
            kept.push_back(std::move(macro));
        }

        /** Whether two macros stand for the same text, which is read the same way. */
        static bool same_macro(const Macro& one, const Macro& other) {
            if (one.size() != other.size()) return false;
            for (size_t at = 0; at < one.size(); at++) {
                if (one[at].kind != other[at].kind) return false;
                if (one[at].term != other[at].term) return false;
                if (one[at].node_kind != other[at].node_kind) return false;
                if (one[at].rule != other[at].rule) return false;
                if (one[at].text != other[at].text) return false;
            }
            return true;
        }

        void add_steps(Macro& macro, const size_t from, const size_t to, const CST::Kids& nodes) {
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

        Reading expand(const std::string& name, const size_t from, const size_t to, const size_t pos) {
            const auto found = context.macros.find(name);
            if (found != context.macros.end()) {
                // any of the macros that name kept may be the text this expansion was written for
                for (const auto& macro : found->second) {
                    const Reading match = replay(macro, from, to, pos);
                    if (match.ok) return match;
                }
                return Reading{};
            }

            // a macro whose rule was not read before the expansion reads the rule itself, as
            // a rule written by name does; a rule with parameters is read only by an
            // expansion which fills them
            const auto at = index.find(name);
            if (at == index.end()) return Reading{};
            const Rule& rule = this->rule(at->second);
            if (!rule.is_macro || holds_parameter(rule.from, rule.to)) return Reading{};

            // the rule keeps what it reads, for the expansions which follow this one
            const Match read = match(name, pos);
            Reading out;
            out.ok = read.ok;
            out.len = read.len;
            out.terms = read.terms;
            out.errors = read.errors;
            out.nodes = std::vector<CST::Node>(read.nodes.begin(), read.nodes.end());
            return out;
        }

        Reading replay(const Macro& macro, const size_t from, const size_t to, const size_t pos) {
            size_t at = pos;
            size_t arg = from;

            Reading out;
            out.ok = true;
            // an expansion stands for the terms the macro it read was written with
            out.terms = macro.size();

            std::vector<CST::Node> nodes = {};

            for (const auto& step : macro) {
                if (step.kind == MacroStep::PARAMETER) {
                    if (arg >= to) return Reading{};
                    Reading read = match_term(arg, arg - from, at);
                    if (!read.ok) return Reading{};
                    // the terms of an argument are read where the parameter of the macro was,
                    // and the nodes of them are the nodes of the expansion: a node read by a
                    // rule is held by the tree it is read in, so the ones an expansion reads
                    // again are its own, and not the ones the tree of the text holds
                    for (const auto& node : read.nodes) {
                        nodes.push_back(node);
                        nodes.back().term = step.term;
                    }
                    at += read.len;
                    arg++;
                    continue;
                }
                const size_t size = step.text.size();
                if (at + size > len || input.compare(at, size, step.text) != 0) return Reading{};
                nodes.push_back(__SYNTAX_STEP_NODE(step, at, at + size));
                at += size;
            }

            // an expansion passes one argument per parameter of the macro
            if (arg != to) return Reading{};
            out.len = at - pos;
            out.nodes = std::move(nodes);
            return out;
        }

        // Errors

        /** Keeps what the grammar wanted furthest into the text, and the last of the terms it
            wanted where it stopped: the outermost one says what a reader needs to know. */
        void want(const size_t pos, const size_t at) {
            if (deepest.any && pos < deepest.pos) return;
            deepest = { .pos = pos, .at = at, .rule = rule_reading, .any = true };
        }

        /** What the term the grammar wanted furthest into the text is called, which is read
            where a text is said to be one the grammar does not read. */
        std::string wanted_text() const {
            const Term& one = this->term(deepest.at);
            if (one.kind == Term::CHARMAP && deepest.rule[0] != '\0') return deepest.rule;
            return describe(one);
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
            if (one.kind == Term::CHARMAP && rule_reading[0] != '\0') return rule_reading;
            return describe(one);
        }

        /** What a text nothing reads was told to be: the terms the grammar wanted furthest
            into it, which is where it stopped being read. */
        err::CST::Error wanted_error(const size_t pos) const {
            // the grammar says where it stopped reading, and what it would have read there
            if (deepest.any && deepest.pos >= pos) return unexpected(deepest.pos, this->wanted_text());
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

        // the nodes of a tree are held as they are read, so the flag a node of it says of the
        // errors below it is set on the node itself, and read again where the tree is read
        static void mark_children_errors(CST::Node& node) {
            if (node.children.held != nullptr) {
                for (auto& child : node.children.list()) mark_children_errors(child);
            }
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
        cst->children = match.nodes;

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


