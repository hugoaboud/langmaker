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
        .rule = RULE, \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
        .kind = CST::Node::Kind::KIND, \
        .term = (uint8_t) (TERM), \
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
        .rule = (STEP).rule.c_str(), \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
        .kind = (STEP).node_kind, \
        .term = (STEP).term, \
    }

// [frag] Parse predicate
#define __SYNTAX_PREDICATE(PREDICATE) \
    switch (PREDICATE) { \
        case Term::NONE: break; \
        case Term::AND: this->store->level_rewind(nodes); it = pos; break; \
        case Term::NOT: matched = !matched; this->store->level_rewind(nodes); it = pos; break; \
    }

namespace langmaker::syntax {

    /** Squirrel Match: ... */
    struct Match {
        /* The nodes the match read, which a node of the tree holds as they are: what a rule
           read at a place is one tree, and it is held by each of the nodes which read it. */
        CST::Kids nodes = {};
        /* The errors the match read, which are a range of the store of the tree, and are none
           of them where the text is read. */
        CST::Errors errors = {};
        uint32_t len = 0;
        uint16_t terms = 1;
        bool ok = false;
    };

    /** The match of a rule which is no rule of the grammar, which read nothing at all. */
    inline const Match NO_MATCH = {};

    /** What a term of a rule read: the text of it, and the nodes of it, which are handed on
        to the term which read it, and are no list a tree holds.

        The nodes of a reading are a range of the level the reading was read at, which is
        where the nodes of a rule are read before the rule which read them ends, and they are
        handed on as where they are and how many they are: a reading allocates nothing of its
        own, and the nodes of it are no list which is copied where the reading is handed on.
        A reading of a text being written holds the nodes of it in the store of the tree, so
        they are kept as they are read. */
    struct Reading {
        CST::Errors errors = {};
        /* The nodes of the reading, as where they are in the level of it, or where they are
           in the store of the tree where the reading holds them there. */
        const CST::Node* nodes_held = nullptr;
        uint32_t nodes_at = 0;
        uint32_t nodes_count = 0;
        uint32_t len = 0;
        uint16_t terms = 1;
        bool ok = false;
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
           place reads: a place of the text holds the rules read there, and the rules of a
           place are the slots of it, which are next to each other: a place is looked up once
           for a rule, and no rule of it is a place of its own in a table of the whole text. */
        struct MemoSlot {
            /* Where what the rule read at the place is kept, which is where it is read: a
               rule read at a place is a place of the memo, and no place is moved where the
               memo grows. */
            Memo* memo = nullptr;
            uint32_t rule = 0;
            /* The slot after it of the same place, which is the rule read after it there. */
            uint32_t next = 0;
        };

        std::vector<MemoSlot> memo_slots = {};
        std::vector<uint32_t> memo_head = {};

        /* Where what a rule read at a place is kept: blocks of places, which are never moved,
           since the rule read at a place holds where it is kept until it ends. */
        static constexpr uint32_t MEMO_BLOCK = 4096u;
        std::vector<Memo*> memo_blocks = {};
        uint32_t memo_count = 0;

        /* Where the nodes of the document are: the nodes of the tree, and the nodes a rule
           reads the terms of it into, which the rule reads into the tree where it ends. A
           reading holds the nodes of it as a range of the level it was read at, so no reading
           holds a list of its own, and no reading allocates. The tree of a document is held
           by where it was read, and no node of it is freed on its own. */
        std::shared_ptr<CST::Store> store = std::make_shared<CST::Store>();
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
        std::vector<uint32_t> rule_stack = {};

        /* The rule a term of the grammar names, which is no rule where it names none: a term
           written by name is read by the rule of it, and the name of it is resolved once. */
        std::vector<uint32_t> term_rule = {};

        /** Where the terms of a stack rule are read: a sign `<<` or `>>` of the rule splits it
            in the terms of the stack and the terms which grow the value read before it, which
            is what the rule reads where it is read, and not what every read of it looks for. */
        struct StackSplit {
            uint32_t from = 0;
            uint32_t to = 0;
            uint32_t stack_from = 0;
            uint32_t stack_to = 0;
            uint32_t grow_from = 0;
            uint32_t grow_to = 0;
            bool expander_first = false;
        };

        std::vector<StackSplit> stack_split = {};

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
        std::vector<uint8_t> rule_reads_stack = {};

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

        /* How many errors were read of the text, which is none of them where the text is a
           document of the language: a tree which read no error holds none of them, so the
           nodes of it are no walk of the tree to find them. */
        uint32_t errors_read = 0;

        /* Whether the nodes a rule reads are the nodes of the tree: a rule written `#name`
           reads the text of it as a node of its own, and no node below it. */
        bool collect = true;

        Parser(const Grammar& grammar, const std::string& input, Context context):
            grammar(grammar),
            input(input),
            len(input.size()),
            context(std::move(context)) {
            depth.resize(len + 1);
            this->rule_stack.assign(grammar.rule_count, NO_RULE);
            for (uint32_t at = 0; at < grammar.rule_count; at++) {
                index.emplace(grammar.rules[at].name, at);
                if (grammar.rules[at].is_stack) {
                    this->reads_stacks = true;
                    // every stack of the grammar is made before a rule reads one: a rule keeps
                    // the values of every stack where it started, and puts them back where it
                    // reads nothing, which a stack made while it read would not be part of
                    this->stack_of(at);
                }
            }
            uint32_t term_count = 0;
            for (uint32_t at = 0; at < grammar.rule_count; at++) {
                if (grammar.rules[at].to > term_count) term_count = grammar.rules[at].to;
            }
            this->term_rule.assign(term_count, NO_RULE);
            for (uint32_t at = 0; at < term_count; at++) {
                const Term& one = this->term(at);
                if (one.text == nullptr) continue;
                if (one.kind != Term::RULE && one.kind != Term::MACRO && one.kind != Term::STACK) continue;
                const auto found = this->index.find(one.text);
                if (found != this->index.end()) this->term_rule[at] = (uint32_t) found->second;
            }

            this->stack_split.assign(grammar.rule_count, StackSplit{});
            for (uint32_t at = 0; at < grammar.rule_count; at++) {
                const Rule& one = grammar.rules[at];
                StackSplit split = {};
                split.from = one.from;
                split.to = one.to;
                // a sign of a stack rule splits it in two: the terms of the stack, and the
                // terms which grow the value read before it
                uint32_t mark = one.to;
                for (uint32_t i = one.from; i < one.to; i++) {
                    const Term& term = this->term(i);
                    if (term.kind != Term::LITERAL || term.text == nullptr) continue;
                    if (term.text[0] == term.text[1] && (term.text[0] == '<' || term.text[0] == '>') && term.text[2] == '\0') {
                        mark = i;
                        split.expander_first = term.text[0] == '<';
                        break;
                    }
                }
                const bool cut = mark != one.to;
                split.stack_from = !cut ? one.from : split.expander_first ? mark + 1 : one.from;
                split.stack_to = !cut ? one.to : split.expander_first ? one.to : mark;
                split.grow_from = !cut ? one.from : split.expander_first ? one.from : mark + 1;
                split.grow_to = !cut ? one.to : split.expander_first ? mark : one.to;
                this->stack_split[at] = split;
            }

            this->find_stack_readers();
            this->find_firsts();
            this->memo_reset(len + 1);
            // a text is read at the places of a rule or a few of them, so the places of it are
            // read into room of their own
            this->memo_slots.reserve(len > 4096 ? len * 2 : 16384);
        }

        ~Parser() { this->memo_clear(); }

        /** Says which rules read a stack, and which of them read one by reading a rule or a
            macro which does: a rule of no stack reads the same text wherever it stands in the
            document, so a match of it is the same wherever it is read, and a rule which reads
            a stack is read at the depth it stands at. */
        void find_stack_readers() {
            const size_t count = this->grammar.rule_count;
            this->rule_reads_stack.assign(count, 0);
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
                if (this->rule_reads_stack[at] != 0) continue;

                this->rule_reads_stack[at] = 1;
                for (const uint32_t above : namers[at]) {
                    if (this->rule_reads_stack[above] == 0) reading.push_back(above);
                }
            }
        }

        /** The bytes a rule reads first, which are the ones the terms of it read in order,
            with the ones of the terms after a term which may read nothing. A rule which reads
            a stack, a macro, a parameter or the end of the text, or which may read nothing at
            all, reads the bytes of no rule this says: no text is read by the rule where its
            bytes are not, so the rule is no node of the tree there. */
        struct Firsts {
            uint64_t bits[4] = { 0, 0, 0, 0 };
            bool known = false;
            bool nullable = true;
        };

        std::vector<Firsts> firsts = {};

        /** Says which bytes each rule of the grammar reads first. */
        void find_firsts() {
            this->firsts.assign(this->grammar.rule_count, Firsts{});
            std::vector<bool> done = std::vector<bool>(this->grammar.rule_count, false);
            for (uint32_t at = 0; at < this->grammar.rule_count; at++) this->firsts_of_rule(at, done, 0);
        }

        Firsts firsts_of_rule(const uint32_t at, std::vector<bool>& done, const uint32_t depth) {
            if (done[at]) return this->firsts[at];
            if (depth > 12) return Firsts{};
            done[at] = true;
            const Rule& rule = this->rule(at);
            Firsts out = {};
            if (rule.is_stack || rule.is_macro) return out;
            out = this->firsts_of(rule.from, rule.to, done, depth);
            this->firsts[at] = out;
            return out;
        }

        Firsts firsts_of(const size_t from, const size_t to, std::vector<bool>& done, const uint32_t depth) {
            Firsts out = {};
            out.known = true;
            out.nullable = false;
            size_t start = from;

            for (size_t at = from; at <= to; at++) {
                if (at < to && this->term(at).kind != Term::CHOICE) continue;
                // the terms since the last choice of the range are an alternative of it, and
                // a range reads the bytes of every alternative of it
                Firsts one = {};
                one.known = true;
                one.nullable = true;
                for (size_t i = start; i < at && one.nullable; i++) {
                    const Firsts part = this->firsts_of_term(i, done, depth);
                    if (!part.known) return Firsts{};
                    for (int byte = 0; byte < 4; byte++) one.bits[byte] |= part.bits[byte];
                    one.nullable = part.nullable;
                }
                for (int byte = 0; byte < 4; byte++) out.bits[byte] |= one.bits[byte];
                out.nullable = out.nullable || one.nullable;
                start = at + 1;
            }

            return out;
        }

        Firsts firsts_of_term(const size_t at, std::vector<bool>& done, const uint32_t depth) {
            const Term& term = this->term(at);
            Firsts out = {};
            if (term.predicate != Term::NONE) return out;

            switch (term.kind) {
                case Term::LITERAL: {
                    if (term.text == nullptr || term.text[0] == '\0') return Firsts{};
                    out.known = true;
                    out.nullable = false;
                    const uint8_t ch = (uint8_t) term.text[0];
                    out.bits[ch >> 6] |= 1ull << (ch & 63);
                    break;
                }
                case Term::CHARMAP: {
                    if (term.range_count == 0) return Firsts{};
                    out.known = true;
                    out.nullable = false;
                    for (uint32_t range = 0; range < term.range_count; range++) {
                        for (uint32_t ch = term.ranges[range].from; ch <= term.ranges[range].to; ch++) {
                            out.bits[ch >> 6] |= 1ull << (ch & 63);
                        }
                    }
                    break;
                }
                case Term::RULE: {
                    const uint32_t named = this->term_rule[(size_t) (&term - this->grammar.terms)];
                    if (named == NO_RULE) return Firsts{};
                    out = this->firsts_of_rule(named, done, depth + 1);
                    break;
                }
                case Term::GROUP: {
                    // a group reads the bytes of every alternative of it
                    out = this->firsts_of(term.from, term.to, done, depth + 1);
                    break;
                }
                default: return Firsts{};
            }

            if (term.modifier == Term::ZERO_OR_N || term.modifier == Term::OPTIONAL) out.nullable = true;
            return out;
        }

        /** Whether a rule reads no byte of the text where it is read, which is where the byte
            there is none of the ones it reads first. */
        bool reads_nothing_at(const uint32_t at, const size_t pos) const {
            const Firsts& one = this->firsts[at];
            if (!one.known || one.nullable) return false;
            if (pos >= this->len) return true;
            const uint8_t ch = (uint8_t) this->input[pos];
            return (one.bits[ch >> 6] & (1ull << (ch & 63))) == 0;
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
                const uint32_t named = this->term_rule[at];
                if (named != NO_RULE) out.push_back(named);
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

        /** A rule read at a place, which is where what it read is kept: no place of the memo
            is moved, so what a rule read is handed on as the place of it. */
        const Match& match(const std::string& name, const size_t pos) {
            const auto found = index.find(name);
            if (found == index.end()) return NO_MATCH;
            return this->match_at((uint32_t) found->second, pos);
        }

        const Match& match_at(const uint32_t at, const size_t pos) {
            // a stack keeps a value for each depth it read at, so a rule knows its own
            const uint32_t outer = this->nesting++;
            // a rule written `#name` is the text of the tree: the node of it holds no node
            // below it, so the terms of it are read as the text they read, and the node of
            // the rule is the text of all of them
            const bool collecting = this->collect;
            if (this->rule(at).terminal) this->collect = false;

            // a rule is read at a place once, and what it read there is kept where it was
            // read: the place of it is looked up here, and it is no other look-up which says
            // what it read
            Memo* entry = this->memo_find(at, (uint32_t) pos);
            // a match with errors is only worth reusing in the phase it was read in, and one
            // which read a stack only where the stack and the depth it read at are the same
            const bool clean = entry != nullptr && entry->match.ok && entry->match.errors.empty();
            const bool same_stack = this->rule_reads_stack[at] == 0
                || (entry != nullptr && entry->stack_version == stack_version && entry->nesting == nesting);
            // a rule grows to the longest text it reads, which is a rule read again in the
            // phase it was read in: what recovery read of a text is a tree of its own, and a
            // match read before recovery says nothing of the tree recovery reads
            const bool same_phase = entry != nullptr && entry->recovery == recovering;
            const bool stale = entry == nullptr || !entry->cached || entry->cycle_depth < depth[pos]
                || !same_stack || (!clean && !same_phase);

            if (!stale) {
                this->nesting = outer;
                this->collect = collecting;
                return entry->match;
            }

            if (entry != nullptr && entry->in_rec_path) {
                // the rule is already being read here: it stands for its own fixed point
                if (!entry->cached) {
                    entry->in_left_rec_cycle = true;
                    entry->cached = true;
                    entry->stack_version = stack_version;
                    entry->nesting = nesting;
                }
                entry->cycle_depth = depth[pos];
                this->nesting = outer;
                this->collect = collecting;
                return entry->match;
            }

            if (entry == nullptr) entry = &this->memo_new(at, (uint32_t) pos);
            const char* outer_rule = rule_reading;
            rule_reading = this->rule(at).name;
            entry->in_rec_path = true;
            // a rule which reads no stack, and names no rule which does, leaves the stacks as
            // they were: the values of them are kept where a rule reads one
            const bool tracked = reads_stacks && this->rule_reads_stack[at] != 0;
            // a rule written as code is read by the function of it, which is what the parser
            // the bundler wrote reads a document with
            const Body body = this->grammar.bodies == nullptr ? nullptr : this->grammar.bodies[at];
            while (true) {
                // the nodes the rule reads are the nodes the level of it reads, and the rule
                // reads them into the tree of the document where it ends
                const uint32_t mark = this->level_size();
                // the values a stack held before the rule are kept where it read none
                const size_t before = tracked ? this->captured() : 0;
                Reading next = body != nullptr
                    ? body(*this, pos)
                    : match_alternatives(this->rule(at).from, this->rule(at).to, pos, this->rule(at).from);
                // the values the rule read of a stack are dropped where it ends, and a rule
                // which read nothing puts back the values it started with
                if (tracked) this->unnest(this->nesting, !next.ok, before);
                // a rule grows to the longest text it reads within a phase: a match read by
                // another phase is no seed for the growth of this one, and a rule which reads
                // no more of the text than the seed it grew from has grown as far as it goes,
                // which is where a rule which reads nothing stops instead of growing in a loop
                const bool same_read = entry->cached && entry->recovery == recovering;
                const bool grown = !same_read || __SYNTAX_TAKEN(next) > __SYNTAX_TAKEN(entry->match);
                if (grown) {
                    entry->match = this->held(next, mark);
                    entry->cached = true;
                    entry->recovery = recovering;
                    entry->stack_version = stack_version;
                    entry->nesting = nesting;
                }
                // the nodes the rule read are the nodes of the tree of the document where the
                // rule ended, and are no nodes of the level any more
                this->store->level_rewind(mark);
                if (!grown || !entry->in_left_rec_cycle) break;
                entry->cycle_depth = ++depth[pos];
            }

            entry->in_rec_path = false;
            entry->recovery = recovering;
            entry->cycle_depth = depth[pos];
            rule_reading = outer_rule;
            // a rule written `@name` keeps what it read, for the expansions of it
            if (entry->match.ok && this->rule(at).is_macro) add_macro(this->rule(at), entry->match);

            this->nesting = outer;
            this->collect = collecting;
            return entry->match;
        }

        Match recover() {
            recovering = true;

            Match out;
            out.ok = true;
            size_t pos = 0;
            std::vector<CST::Node> nodes = {};
            std::vector<err::CST::Error> errors = {};

            while (pos < len) {
                // what the grammar wanted is kept as the text is read on: a place which was
                // read again says nothing of a place before it
                const Match match = this->match("grammar", pos);

                if (match.len > 0 && reads_text(pos, match.len)) {
                    pos += match.len;
                    out.len = pos;
                    for (const auto& node : match.nodes) nodes.push_back(node);
                    // the errors of the start rule itself have no node of their own
                    for (const auto& error : match.errors) add_error(errors, error);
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
                    const std::vector<err::CST::Error> said = { wanted_error(pos) };
                    nodes.back().errors = this->kept_errors(said);
                }
                pos++;
                out.len = pos;
            }

            out.errors = this->kept_errors(errors);
            if (!nodes.empty()) {
                CST::Node* at = this->store->nodes((uint32_t) nodes.size());
                for (size_t one = 0; one < nodes.size(); one++) at[one] = nodes[one];
                out.nodes = { at, (uint32_t) nodes.size() };
            }
            return out;
        }

        /** What the start rule read of the text, which is the tree of it: the reading is given
            away, since no other reading of the text says the tree of it. */
        Match take(const std::string& name, const size_t pos) {
            const auto found = index.find(name);
            if (found == index.end()) return Match{};
            return std::move(this->memo_at(found->second, pos).match);
        }

        /** The match of a rule read at a place, which holds the nodes of it as a range of the
            store of the tree, which every node of the tree which reads it holds: the nodes
            the rule read of its terms are read into the tree where the rule ends. */
        Match held(Reading& reading, const uint32_t from) {
            Match out;
            out.ok = reading.ok;
            out.len = reading.len;
            out.terms = reading.terms;
            out.errors = reading.errors;
            out.nodes = reading.nodes_held != nullptr
                ? CST::Kids{ reading.nodes_held, reading.nodes_count }
                : this->keep_level(from);
            return out;
        }

        static constexpr uint32_t NO_RULE = 0xFFFFFFFFu;

        /** Empties the places a rule is read at, of which the text holds one for each place
            it is read at, and none of them is read at yet. */
        void memo_reset(const size_t places) {
            this->memo_head.assign(places, NO_RULE);
            this->memo_slots.clear();
            this->memo_count = 0;
        }

        /** What a rule read at a place, as it was kept, which is nothing where it was not
            read there yet: the rules of a place are the slots of it, which are next to each
            other. */
        Memo* memo_find(const uint32_t rule, const uint32_t pos) {
            for (uint32_t at = this->memo_head[pos]; at != NO_RULE; at = this->memo_slots[at].next) {
                if (this->memo_slots[at].rule == rule) return this->memo_slots[at].memo;
            }
            return nullptr;
        }

        /** Where a rule read at a place is kept, which is the place of it: a rule is read once
            at a place, and where it is kept is a slot of that place. */
        Memo& memo_at(const uint32_t rule, const uint32_t pos) {
            Memo* found = this->memo_find(rule, pos);
            return found != nullptr ? *found : this->memo_new(rule, pos);
        }

        /** Where a rule read at a place is kept, where it was not read there yet. */
        Memo& memo_new(const uint32_t rule, const uint32_t pos) {
            const uint32_t count = this->memo_count++;
            const uint32_t block = count / MEMO_BLOCK;
            if (block == this->memo_blocks.size()) this->memo_blocks.push_back(new Memo[MEMO_BLOCK]);
            Memo* out = &this->memo_blocks[block][count % MEMO_BLOCK];
            this->memo_slots.push_back({ .memo = out, .rule = rule, .next = this->memo_head[pos] });
            this->memo_head[pos] = (uint32_t) (this->memo_slots.size() - 1);
            return *out;
        }

        /** Frees the places a text was read at, which are read into blocks of their own. */
        void memo_clear() {
            for (Memo* block : this->memo_blocks) delete[] block;
            this->memo_blocks.clear();
        }

        // The nodes of a reading

        /** How many nodes the level being read holds, which is where a reading of it starts. */
        uint32_t level_size() const { return this->store->level_size(); }

        /** Reads a node into the level being read, which is where the nodes of the terms a
            rule reads are read: a rule written `#name` reads the text of its terms and no
            node of them, so no node is read where one is read. */
        void push(CST::Node&& node) {
            if (!this->collect) return;
            this->store->level_push(std::move(node));
        }

        /** Where a node of the level being read is written, which a node of the tree is built
            at: a node is built where it is read, and is no node which is moved there. */
        CST::Node* next_node() {
            if (!this->collect) return nullptr;
            return &this->store->level_emplace();
        }

        /** Reads the level where a reading of it started: the nodes of the reading are the
            nodes of the node which holds them, and are no nodes of the level. A text being
            written keeps what it read where it read it, so its reading is no range of a level. */
        void level_rewind_to(const Reading& reading) {
            if (reading.nodes_held == nullptr) this->store->level_rewind(reading.nodes_at);
        }

        /** The nodes a reading read, which are the nodes the level of it read since it
            started: a range of them which is no range of a block of the level, or which a
            text being written keeps as it is read, is kept in the store of the tree. */
        void read_nodes(Reading& out, const uint32_t from) {
            out.nodes_at = from;
            out.nodes_count = this->store->level_size() - from;
            out.nodes_held = nullptr;
        }

        /** Keeps the nodes a reading read in the store of the tree, so they are the nodes of
            it where the level they were read at is read into again. The level is not rewound:
            a reading is a range of the rule which reads it, and it is that rule which reads
            the level into the tree. */
        void hold_nodes(Reading& out, const Reading* extra) {
            const uint32_t level_count = out.nodes_held == nullptr ? out.nodes_count : 0;
            const uint32_t extra_count = extra == nullptr ? 0 : extra->nodes_count;
            const uint32_t count = level_count + extra_count;
            if (count == 0) {
                out.nodes_held = nullptr;
                out.nodes_at = 0;
                out.nodes_count = 0;
                return;
            }

            CST::Node* at = this->store->nodes(count);
            for (uint32_t one = 0; one < level_count; one++) {
                at[one] = this->store->level_node(out.nodes_at + one);
            }
            for (uint32_t one = 0; one < extra_count; one++) {
                at[level_count + one] = this->node_of(*extra, one);
            }
            out.nodes_held = at;
            out.nodes_at = 0;
            out.nodes_count = count;
        }

        /** The node of a group of a rule, which holds what the group read as the nodes below
            it, and is read where the group read it. */
        void group_node(const size_t index, const size_t pos, Reading& one) {
            const CST::Kids kids = this->keep_reading(one);
            this->level_rewind_to(one);
            CST::Node* made = this->next_node();
            if (made == nullptr) return;
            *made = __SYNTAX_GROUP_NODE(index, pos, pos + one.len);
            made->children = kids;
            made->errors = one.errors;
        }

        /** A node of a reading, which is where the level of the reading put it, or where the
            reading holds it in the store of the tree. */
        const CST::Node& node_of(const Reading& reading, const uint32_t at) const {
            if (reading.nodes_held != nullptr) return reading.nodes_held[at];
            return this->store->level_at(reading.nodes_at + at);
        }

        /** The nodes a reading read as the nodes of a node of the tree, which are kept in the
            store of the tree where they are a range of the level of the reading. */
        CST::Kids keep_reading(const Reading& reading) {
            if (reading.nodes_count == 0) return {};
            if (reading.nodes_held != nullptr) return { reading.nodes_held, reading.nodes_count };
            CST::Node* at = this->store->nodes(reading.nodes_count);
            for (uint32_t one = 0; one < reading.nodes_count; one++) {
                at[one] = this->store->level_node(reading.nodes_at + one);
            }
            return { at, reading.nodes_count };
        }

        /** The nodes the level read since `from` as the nodes of a node of the tree, which are
            read into the store of the tree where the rule which read them ends. */
        CST::Kids keep_level(const uint32_t from) {
            const uint32_t count = this->store->level_size() - from;
            if (count == 0) return {};
            CST::Node* at = this->store->nodes(count);
            for (uint32_t one = 0; one < count; one++) at[one] = this->store->level_node(from + one);
            return { at, count };
        }

        // The errors of a reading

        /** The errors of a reading with one more error in it, which says an error once for
            each place it is at: a term which reads nothing is what the terms after it fail
            on, and the first of them is the error a reader is told. */
        CST::Errors with_error(const CST::Errors& list, const err::CST::Error& error) {
            for (const auto& one : list) {
                if (one.start != err::NOPOS && one.start == error.start) return list;
                if (one.start == err::NOPOS && error.start == err::NOPOS && one.code == error.code && one.refs == error.refs) return list;
            }
            const uint32_t count = (uint32_t) list.size();
            const uint32_t* held = this->store->errors(count + 1);
            err::CST::Error* at = CST::Store::errors_of(held);
            for (uint32_t one = 0; one < count; one++) at[one] = list[one];
            at[count] = error;
            this->errors_read++;
            return { held };
        }

        /** The errors of two readings, which are the ones of both of them, once each. */
        CST::Errors with_errors(const CST::Errors& list, const CST::Errors& other) {
            if (other.empty()) return list;
            if (list.empty()) return other;
            CST::Errors out = list;
            for (const auto& error : other) out = this->with_error(out, error);
            return out;
        }

        /** The errors of a text being written, which are the ones a reader is told of it. */
        CST::Errors kept_errors(const std::vector<err::CST::Error>& list) {
            if (list.empty()) return {};
            this->errors_read += (uint32_t) list.size();
            const uint32_t* held = this->store->errors((uint32_t) list.size());
            err::CST::Error* at = CST::Store::errors_of(held);
            for (size_t one = 0; one < list.size(); one++) at[one] = list[one];
            return { held };
        }

        // Grammar

        /** What an alternative which read nothing reads, where the alternative before it
            read nothing as well: the alternative which got the furthest is the one the text
            is told by, and where the text is being written, what it read is the nodes of it.
            A text which is read builds its tree out of the nodes of the rules which read it,
            so it keeps no node of an alternative it does not read. */
        void alternative_lost(Reading& best, bool& any, Reading& one, const uint32_t mark) {
            if (this->recovering) return this->alternative_kept(best, any, one, mark);
            // a text which is read keeps the alternative which got the furthest, which says
            // how far it read and no node of it: the reading of a text which is not read is a
            // place of the text, and the nodes of it are the ones of the rules which read it
            if (one.len > best.len) best.len = one.len;
            this->store->level_rewind(mark);
        }

        /** What an alternative which read nothing read, where the text is being written: the
            nodes of it are the nodes of the tree, so they are kept where they were read. */
        void alternative_kept(Reading& best, bool& any, Reading& one, const uint32_t mark) {
            const bool keep = !any || one.len > best.len;
            if (keep && one.nodes_held == nullptr && this->level_size() > mark) {
                one.nodes_at = mark;
                one.nodes_count = this->level_size() - mark;
                this->hold_nodes(one, nullptr);
            }
            else if (!keep && any && one.len <= best.len) {
                this->store->level_rewind(mark);
                return;
            }
            if (!keep) {
                one.nodes_at = 0;
                one.nodes_count = 0;
                one.nodes_held = nullptr;
            }
            best = one;
            any = true;
            this->store->level_rewind(mark);
        }

        Reading match_alternatives(const size_t from, const size_t to, const size_t pos, const size_t base) {
            Reading best = {};
            size_t start = from;
            bool any = false;

            for (size_t at = from; at <= to; at++) {
                if (at < to && this->term(at).kind != Term::CHOICE) continue;
                const uint32_t mark = this->level_size();
                Reading match = match_sequence(start, at, pos, base);
                if (match.ok) return match;
                this->alternative_lost(best, any, match, mark);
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
            // the nodes of the terms a sequence reads are the nodes the level of it reads, in
            // the order they are read, so a sequence is the range of the level it started at
            const uint32_t nodes = this->level_size();

            for (size_t i = from; i < to; i++) {
                Reading one = match_term(i, index, at);
                // a term which reads nothing stops the sequence, and says what it wanted: the
                // terms it read before it are kept, so the tree of the text is its parts
                if (!one.ok) {
                    this->stop(out, nodes, at, pos, i, one);
                    return out;
                }
                at += one.len;
                index += one.terms;
                out.len += one.len;
            }

            this->read_nodes(out, nodes);
            return out;
        }

        /** The reading of a sequence of terms which stops at one of them, which read nothing
            where the text is: what the terms before it read is what the sequence read, and the
            term is what the grammar wanted there, where the text is one being written. */
        void stop(Reading& out, const uint32_t from, const size_t it, const size_t pos, const size_t at, const Reading& one) {
            if (__SYNTAX_NEEDED(this->term(at).modifier)) this->want(it, at);
            out.ok = false;
            out.len = (uint32_t) (it - pos) + one.len;
            if (this->recovering) return this->stop_reading(out, from, one);
            // a text which is read drops what it read of the terms before the one it stopped
            // at: the tree of it is the nodes of the rules which read it
            this->store->level_rewind(from);
            out.nodes_at = 0;
            out.nodes_count = 0;
            out.nodes_held = nullptr;
        }

        /** What a text being written keeps of the terms a sequence read before the one it
            stopped at, which are the parts of the tree of it. */
        void stop_reading(Reading& out, const uint32_t from, const Reading& one) {
            out.errors = this->with_errors(out.errors, one.errors);
            out.nodes_at = from;
            out.nodes_count = this->level_size() - from;
            out.nodes_held = nullptr;
            if (one.nodes_held != nullptr) this->hold_nodes(out, &one);
        }

        /** The reading of a sequence of terms which stops at one of them, which is a term of
            one kind: what a text being written could not read is said of it, and a text which
            is read is not told what it does not hold. */
        void stopped(Reading& out, const uint32_t from, const size_t it, const size_t pos, const size_t at) {
            if (this->recovering) return this->stopped_reading(out, from, it, pos, at);
            if (__SYNTAX_NEEDED(this->term(at).modifier)) this->want(it, at);
            out.ok = false;
            out.len = (uint32_t) (it - (size_t) pos);
            this->store->level_rewind(from);
            out.nodes_at = 0;
            out.nodes_count = 0;
            out.nodes_held = nullptr;
        }

        /** What a text being written is told of a term of a kind it could not read. */
        void stopped_reading(Reading& out, const uint32_t from, const size_t it, const size_t pos, const size_t at) {
            Reading one;
            one.errors = this->with_error({}, unexpected(it, describe(this->term(at))));
            this->stop(out, from, it, pos, at, one);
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

            // what the rule read before it stopped is kept as the node of that rule, which is
            // read where the rule read it: a text being written is a tree which is read as it
            // is written, and a rule of it which did not end is a node with a hole in it
            this->keep_partial(name, index, pos, one.len, one);
            failed.errors = one.errors;
            return failed;
        }

        /** The node a rule read at a place, which holds what the rule read of the text as it
            is: a rule the code of which reads it where a term names it is no place of a
            parse, so the node of it is made here. */
        void rule_node(const char* name, const size_t index, const size_t pos, Reading& one) {
            // the nodes the rule read are the nodes below the node of it, and are no nodes of
            // the level where it read them
            const CST::Kids kids = this->keep_reading(one);
            if (one.nodes_held == nullptr) this->store->level_rewind(one.nodes_at);
            CST::Node* out = this->next_node();
            if (out == nullptr) return;
            *out = __SYNTAX_RULE_NODE(name, index, pos, pos + one.len);
            out->children = kids;
            out->errors = one.errors;
        }

        /** Whether a set of characters of a grammar holds a byte, which the code a grammar is
            written as holds as the bits of it: a byte is held where its bit is set. */
        static bool held(const uint8_t* mask, const uint8_t ch) {
            return (mask[ch >> 3] & (uint8_t) (1u << (ch & 7))) != 0;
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
            const uint32_t nodes = this->level_size();

            /** The reading that did not match: why it did not is the error of the term. */
            Reading failed;

            while (true) {
                Reading one = match_once(this->term(at), index, it);
                if (!one.ok) {
                    failed = one;
                    break;
                }
                out.terms = one.terms;
                out.len += one.len;
                it += one.len;
                count++;
                // a term that read nothing ends a repetition: it would read nothing again
                if (!__SYNTAX_MANY(this->term(at).modifier) || one.len == 0) break;
            }

            // a term the grammar requires, and the text does not have, is what the grammar
            // wanted where it stopped: one which is not required reads nothing, and says so
            // to no one
            if (__SYNTAX_NEEDED(this->term(at).modifier) && count == 0) return failed;
            this->read_nodes(out, nodes);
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
                    if (recovering) out.errors = this->with_error({}, unexpected(pos, describe(term)));
                }
                return out;
            }

            out.len = it - pos;
            const uint32_t nodes = this->level_size();
            this->push(__SYNTAX_TEXT_NODE(index, pos, it));
            this->read_nodes(out, nodes);
            return out;
        }

        Reading match_once(const Term& term, const size_t index, const size_t pos) {
            size_t it = pos;
            size_t terms = 1;
            const uint32_t nodes = this->level_size();
            CST::Errors errors = {};
            bool matched = true;

            switch (term.kind) {
                case Term::LITERAL: {
                    matched = __SYNTAX_LITERAL(term.text);
                    if (!matched) {
                        // what a text being written could not read is said of it, and what a
                        // text which is read could not read is no error of it
                        if (recovering) errors = this->with_error(errors, unexpected(pos, describe(term)));
                        break;
                    }
                    this->push(__SYNTAX_TEXT_NODE(index, it, it + __SYNTAX_SIZE(term.text)));
                    it += __SYNTAX_SIZE(term.text);
                    break;
                }
                case Term::CHARMAP: {
                    matched = __SYNTAX_CHARMAP(term.ranges, term.range_count);
                    if (!matched) {
                        if (recovering) errors = this->with_error(errors, unexpected(pos, describe(term)));
                        break;
                    }
                    this->push(__SYNTAX_TEXT_NODE(index, it, it + 1));
                    it++;
                    break;
                }
                case Term::RULE: {
                    const uint32_t named = this->term_rule[(size_t) (&term - this->grammar.terms)];
                    if (named == NO_RULE) {
                        if (recovering) errors = this->with_error(errors, unexpected(pos, describe(term)));
                        break;
                    }
                    // a rule which reads no byte of the text where it is read reads nothing
                    // there, and is no node of the tree: what it reads first is no byte of
                    // the text, so it is no place of a parse
                    if (!recovering && this->reads_nothing_at(named, pos)) {
                        matched = false;
                        if (__SYNTAX_NEEDED(term.modifier)) want(pos, (size_t) (&term - this->grammar.terms));
                        break;
                    }
                    const Match& read = this->match_at(named, pos);
                    matched = read.ok;
                    if (!matched) {
                        // what the rule read of the text before it stopped is kept, so the
                        // tree of a text which is not read holds the parts of it which are
                        it += read.len;
                        if (!recovering) break;
                        errors = this->with_errors(errors, read.errors);
                        // a text which is recovered keeps the parts of it a rule read as
                        // the node of that rule, so a rule is a node of the tree of a
                        // document which is being written, and not a hole in it: what a
                        // reader marks is the text the rule did not read
                        this->keep_partial(term.text, index, pos, it - pos, read.nodes, read.errors);
                        // a text which stops being read stops at a term the grammar needs:
                        // the rule of it is what a reader is told the text is not
                        if (__SYNTAX_NEEDED(term.modifier)) want(pos, (size_t) (&term - this->grammar.terms));
                        break;
                    }
                    if (CST::Node* made = this->next_node()) {
                        *made = __SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len);
                        made->children = read.nodes;
                        // the rule says why what it read is not what it should be
                        made->errors = read.errors;
                    }
                    it += read.len;
                    break;
                }
                case Term::GROUP: {
                    Reading read = match_alternatives(term.from, term.to, pos, term.from);
                    matched = read.ok;
                    if (!matched) {
                        errors = this->with_errors(errors, read.errors);
                        it += read.len;
                        break;
                    }
                    this->group_node(index, pos, read);
                    it += read.len;
                    break;
                }
                case Term::MACRO: {
                    // an expansion reads the text a macro of that name kept
                    Reading read = this->expand(this->term_rule[(size_t) (&term - this->grammar.terms)], term.from, term.to, pos);
                    matched = read.ok;
                    if (!matched) {
                        errors = this->with_errors(errors, read.errors);
                        break;
                    }
                    terms = read.terms;
                    // the node of the macro stays where the expansion is written, as the
                    // node of a rule stays where the rule is named
                    CST::Kids kids = this->keep_reading(read);
                    this->level_rewind_to(read);
                    CST::Node made = __SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len);
                    made.children = kids;
                    made.errors = read.errors;
                    this->push(std::move(made));
                    it += read.len;
                    break;
                }
                case Term::END: {
                    // the end of the text reads nothing, and it is where the text ends
                    matched = it >= len;
                    if (!matched && recovering) errors = this->with_error(errors, unexpected(pos, describe(term)));
                    break;
                }
                case Term::STACK: {
                    // a stack reads the terms of it the first time, and the value it read
                    // before it, on the side of the terms which grow it, every time after
                    Reading read = this->stacked_term(term, pos);
                    matched = read.ok;
                    if (!matched) {
                        errors = this->with_errors(errors, read.errors);
                        break;
                    }
                    terms = read.terms;
                    // the node of the stack stays where the stack is read, as the node of a
                    // rule stays where the rule is named
                    CST::Kids kids = this->keep_reading(read);
                    this->level_rewind_to(read);
                    CST::Node made = __SYNTAX_RULE_NODE(term.text, index, pos, pos + read.len);
                    made.children = kids;
                    made.errors = read.errors;
                    this->push(std::move(made));
                    it += read.len;
                    break;
                }
                case Term::PARAMETER: {
                    // out of an expansion, a parameter reads what it holds, as a group does
                    Reading read = match_alternatives(term.from, term.to, pos, term.from);
                    matched = read.ok;
                    if (!matched) {
                        errors = this->with_errors(errors, read.errors);
                        break;
                    }
                    this->group_node(index, pos, read);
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

            Reading out;
            out.ok = matched;
            out.len = (uint32_t) (it - pos);
            out.terms = (uint16_t) terms;
            out.errors = errors;
            out.nodes_at = nodes;
            out.nodes_count = this->level_size() - nodes;
            out.nodes_held = nullptr;
            // a term which read nothing keeps the nodes of the text it read where the text is
            // being written, and is no node of the tree where the text is read
            if (!matched) {
                if (recovering) this->hold_nodes(out, nullptr);
                this->store->level_rewind(nodes);
            }
            return out;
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
        void keep_partial(const char* name, const size_t index, const size_t pos, const size_t length, const CST::Kids& nodes, const CST::Errors& errors) {
            // what a rule read of itself out of recovery is the node of a rule which did not
            // end, and a text which is not being recovered is a text whose tree is not drawn
            if (!recovering || nodes.count == 0 || length == 0) return;

            CST::Node one = __SYNTAX_RULE_NODE(name, index, pos, pos + length);
            one.children = nodes;
            // the error of the rule is said where the rule stopped, and it is said once: the
            // errors of the match it read are the ones the caller keeps as well
            one.errors = errors;

            this->push(std::move(one));
        }

        /** Keeps the nodes a reading read before the rule it read stopped as the node of that
            rule, which is read where the rule read them. */
        void keep_partial(const char* name, const size_t index, const size_t pos, const size_t length, const Reading& one) {
            if (!recovering || one.nodes_count == 0 || length == 0) return;
            const CST::Kids nodes = this->keep_reading(one);
            this->level_rewind_to(one);
            this->keep_partial(name, index, pos, length, nodes, one.errors);
        }

        // Stacks

        /** Where the stack a rule is, which is read at every place a rule names it: a rule
            which is no stack has none of it, and one which is a stack has the one it read. */
        uint32_t stack_of(const uint32_t rule_at) {
            if (this->rule_stack[rule_at] != NO_RULE) return this->rule_stack[rule_at];
            const uint32_t at = (uint32_t) this->stacks.size();
            this->rule_stack[rule_at] = at;
            this->stacks.emplace_back();
            return at;
        }

        /** The text a stack term reads here, and the value it keeps of it. */
        Reading stacked_term(const Term& term, const size_t pos) {
            const uint32_t named = this->term_rule[(size_t) (&term - this->grammar.terms)];
            if (named == NO_RULE) return Reading{};
            const Rule& rule = this->rule(named);
            if (!rule.is_stack) return Reading{};

            const uint32_t stack = this->stack_of(named);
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
            // expander terms which grow the value read before it, which is read once for the
            // rule where the rules of the grammar are read
            const StackSplit split = this->stack_split[named];
            const bool expander_first = split.expander_first;
            const size_t stack_from = split.stack_from;
            const size_t stack_to = split.stack_to;
            const size_t grow_from = split.grow_from;
            const size_t grow_to = split.grow_to;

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
            const uint32_t nodes = this->level_size();

            for (int side = 0; side < 2; side++) {
                // the terms of the grow, then the value, or the value and then the terms
                const bool value = expander_first ? side == 1 : side == 0;
                if (!value) {
                    Reading read = this->match_sequence(from, to, it, base);
                    if (!read.ok) return Reading{};
                    terms += read.terms;
                    it += read.len;
                    continue;
                }
                Reading read = this->as_literal(before, it);
                if (!read.ok) return Reading{};
                it += read.len;
                terms++;
            }

            out.len = it - pos;
            out.terms = terms;
            this->read_nodes(out, nodes);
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
            const uint32_t nodes = this->level_size();
            this->push(__SYNTAX_TEXT_NODE(0, pos, pos + size));
            this->read_nodes(out, nodes);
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
            std::vector<Macro>& kept = context.macros[(uint32_t) (&rule - this->grammar.rules)];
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
                    .rule = node.rule.c_str(),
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

        Reading expand(const uint32_t named, const size_t from, const size_t to, const size_t pos) {
            const auto found = context.macros.find(named);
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
            const Rule& rule = this->rule(named);
            if (!rule.is_macro || holds_parameter(rule.from, rule.to)) return Reading{};

            // the rule keeps what it reads, for the expansions which follow this one
            const Match& read = this->match_at(named, pos);
            Reading out;
            out.ok = read.ok;
            out.len = read.len;
            out.terms = read.terms;
            out.errors = read.errors;
            const uint32_t nodes = this->level_size();
            for (const auto& node : read.nodes) this->push(CST::Node(node));
            this->read_nodes(out, nodes);
            return out;
        }

        Reading replay(const Macro& macro, const size_t from, const size_t to, const size_t pos) {
            size_t at = pos;
            size_t arg = from;

            Reading out;
            out.ok = true;
            // an expansion stands for the terms the macro it read was written with
            out.terms = macro.size();

            const uint32_t nodes = this->level_size();

            for (const auto& step : macro) {
                if (step.kind == MacroStep::PARAMETER) {
                    if (arg >= to) return Reading{};
                    Reading read = match_term(arg, arg - from, at);
                    if (!read.ok) return Reading{};
                    // the terms of an argument are read where the parameter of the macro was,
                    // and the nodes of them are the nodes of the expansion: a node read by a
                    // rule is held by the tree it is read in, so the ones an expansion reads
                    // again are its own, and not the ones the tree of the text holds
                    for (uint32_t one = 0; one < read.nodes_count; one++) {
                        this->push(CST::Node(this->node_of(read, one)));
                        this->store->level_node(this->level_size() - 1).term = step.term;
                    }
                    at += read.len;
                    arg++;
                    continue;
                }
                const size_t size = step.text.size();
                if (at + size > len || input.compare(at, size, step.text) != 0) return Reading{};
                this->push(__SYNTAX_STEP_NODE(step, at, at + size));
                at += size;
            }

            // an expansion passes one argument per parameter of the macro
            if (arg != to) return Reading{};
            out.len = at - pos;
            this->read_nodes(out, nodes);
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
            for (const CST::Node& child : node.children) {
                mark_children_errors(const_cast<CST::Node&>(child));
            }
            for (const CST::Node& child : node.children) {
                if (child.errors.size() > 0 || child.child_has_error) node.child_has_error = true;
            }
        }
    };

    struct res_t {
        const bool ok;
        const CST::Node* cst = nullptr;
        const std::vector<err::CST::Error> errors;
        /* Where the nodes of the tree of the document are, which the parse of it read it
           into: a node of the tree holds the nodes below it as a range of it, so the tree of
           a document is freed where its parse is. */
        std::shared_ptr<CST::Store> store = {};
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
        CST::Node* cst = reader.store->nodes(1);
        *cst = __SYNTAX_NODE(GRAMMAR, "grammar", 0, 0, match.len);
        cst->children = match.nodes;

        // the errors of the start rule itself, and where recovery found nothing to say of
        // the text: a text is not of a language because recovery read the whole of it
        cst->errors = match.errors;
        CST::link_parents(cst);

        // a place in the document holds one error: the terms around it are what follows
        // from it, and a reader is told it once. A text the grammar read reads no error, so
        // the nodes of it are no walk of the tree to find the ones they hold
        std::vector<err::CST::Error> collected = {};
        std::vector<err::CST::Error> errors = {};
        if (reader.errors_read > 0) {
            Parser::mark_children_errors(*cst);
            cst->collect_errors(collected);
            for (const auto& error : collected) Parser::add_error(errors, error);
        }

        // what the grammar wanted where it stopped is the error of a text the recovery of it
        // says nothing more about
        if (!whole && errors.empty()) errors.push_back(stopped);

        return {
            .ok = errors.empty(),
            .cst = cst,
            .errors = std::move(errors),
            .store = reader.store
        };
    }
}


