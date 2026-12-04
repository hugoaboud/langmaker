#pragma once
#include "cst.h"

#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef RUNTIME_GRAMMAR
    #include "lang/peg.h"
#endif

/*
    Syntax : Squirrel parser
    https://arxiv.org/html/2601.05012v1

    The parser reads a text against a grammar compiled into tables of terms: a generated
    parser writes those tables itself, and the parser of a grammar in memory compiles the
    grammar it was handed into the very same tables. Both read with the code below, so
    neither can drift from the other.
*/

namespace syntax {

    /** A range of bytes a charmap holds. */
    struct Range {
        uint8_t from = 0;
        uint8_t to = 0;
    };

    /**
        A term of a compiled grammar: what it reads of the text, and the terms it holds.

        Every term of a grammar lives in one list, and holds the terms inside it as a
        range of that same list, so a grammar needs no recursion to be walked.
    */
    struct Term {

        enum Kind : uint8_t {
            LITERAL = 0x00,
            CHARMAP,
            RULE,
            GROUP,
            PARAMETER,
            CHOICE,
            MACRO
        } kind = CHOICE;

        enum Predicate : uint8_t {
            NONE = 0x00,
            AND,
            NOT
        } predicate = NONE;

        enum Modifier : uint8_t {
            ONCE = 0x00,
            OPTIONAL,
            ZERO_OR_N,
            ONE_OR_N
        } modifier = ONCE;

        /** The text of a literal, the rule a term reads, or the macro it expands. */
        const char* text = "";
        /** The ranges of a charmap. */
        const Range* ranges = nullptr;
        uint32_t range_count = 0;
        /** The terms inside a group, a parameter, or an expansion. */
        uint32_t from = 0;
        uint32_t to = 0;
    };

    /** A rule of a compiled grammar: the terms of it, as a range of the term list. */
    struct Rule {
        const char* name = "";
        uint32_t from = 0;
        uint32_t to = 0;
        bool is_macro = false;
    };

    /** A grammar, compiled: what a generated parser is written from. */
    struct Grammar {
        const Term* terms = nullptr;
        const Rule* rules = nullptr;
        uint32_t rule_count = 0;
    };

    /**
        A macro as the text it matched: the nodes of that text in order, and where the
        parameters of the macro were, whose text the expansion that uses it passes.
    */
    struct MacroStep {
        enum Kind {
            TEXT = 0x00,
            PARAMETER
        } kind = Kind::TEXT;

        /* What the text matched, kept so an expansion reads it again as the node the
           macro was written with. A parameter holds no text: the expansion passes it. */
        CST::Node::Kind node_kind = CST::Node::Kind::LITERAL;
        uint8_t term = 0;
        std::string rule = {};
        std::string text = {};
    };

    typedef std::vector<MacroStep> Macro;

    /**
        What a parser holds before it reads: the macros its rules declare as it goes,
        and the ones it was handed, by the name of the rule they were declared with.
    */
    struct Context {
        std::unordered_map<std::string, std::vector<Macro>> macros = {};
    };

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

    struct res_t {
        const bool ok;
        const CST::Node* cst = nullptr;
        const std::vector<err::CST::Error> errors;
    };

}

/*
    The behavior of a term: what it reads of the text, and the node it leaves. A generated
    parser embeds these in the rule it was generated for; the parser of a grammar in
    memory reads the very same macros.
*/

// A literal reads the text it was written with
#define __SYNTAX_LITERAL(TEXT) \
    (len - it >= __SYNTAX_SIZE(TEXT) && input.compare(it, __SYNTAX_SIZE(TEXT), TEXT) == 0)

#define __SYNTAX_SIZE(TEXT) std::char_traits<char>::length(TEXT)

// A charmap reads one byte, the one some range of it holds
#define __SYNTAX_CHARMAP(RANGES, COUNT) \
    (it < len && __SYNTAX_HELD(RANGES, COUNT, (uint8_t) input[it]))

// The byte the ranges of a charmap hold
#define __SYNTAX_HELD(RANGES, COUNT, CH) \
    [&] { \
        for (uint32_t __range = 0; __range < COUNT; __range++) { \
            if (CH >= RANGES[__range].from && CH <= RANGES[__range].to) return true; \
        } \
        return false; \
    }()

// How much text a match took: a match that failed is shorter than one that read nothing
#define __SYNTAX_TAKEN(MATCH) ((MATCH).ok ? (int32_t) (MATCH).len : -1)

// A predicate reads a term without taking it: no text, no node
#define __SYNTAX_PREDICATE(PREDICATE) \
    switch (PREDICATE) { \
        case Term::NONE: break; \
        case Term::AND: nodes.clear(); it = pos; break; \
        case Term::NOT: matched = !matched; nodes.clear(); it = pos; break; \
    }

// A modifier reads the term again while it matches, `+` needing the first reading
#define __SYNTAX_MANY(MODIFIER) \
    (MODIFIER == Term::ZERO_OR_N || MODIFIER == Term::ONE_OR_N)

#define __SYNTAX_NEEDED(MODIFIER) \
    (MODIFIER == Term::ONCE || MODIFIER == Term::ONE_OR_N)

// The node a term leaves: where it read, under the term of the rule which read it
#define __SYNTAX_NODE(KIND, RULE, TERM, START, END) \
    CST::Node { \
        .kind = CST::Node::Kind::KIND, \
        .rule = RULE, \
        .term = (uint8_t) (TERM), \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
    }

// A literal and a charmap read text, a group reads terms, a rule what the rule it names read
#define __SYNTAX_TEXT_NODE(TERM, START, END) __SYNTAX_NODE(LITERAL, "", TERM, START, END)
#define __SYNTAX_GROUP_NODE(TERM, START, END) __SYNTAX_NODE(GROUP, "", TERM, START, END)
#define __SYNTAX_RULE_NODE(NAME, TERM, START, END) __SYNTAX_NODE(RULE, NAME, TERM, START, END)

// The node of a text nothing in the grammar reads
#define __SYNTAX_ERROR_NODE(TERM, START, END) __SYNTAX_NODE(SYNTAX_ERROR, "", TERM, START, END)

// The node of a text a macro kept, read again as the node the macro was written with
#define __SYNTAX_STEP_NODE(STEP, START, END) \
    CST::Node { \
        .kind = (STEP).node_kind, \
        .rule = (STEP).rule, \
        .term = (STEP).term, \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
    }

namespace syntax {

    namespace {

    #ifdef RUNTIME_GRAMMAR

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
            uint32_t hold(const std::vector<PEG::Term>& list) {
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
            void write(const PEG::Term& term, const uint32_t at) {
                Term out;
                out.predicate = held(term.predicate);
                out.modifier = held(term.modifier);

                switch (term.type) {
                    case PEG::Term::LITERAL:
                        out.kind = Term::LITERAL;
                        out.text = hold(term.content.str);
                        break;
                    case PEG::Term::CHARMAP:
                        out.kind = Term::CHARMAP;
                        out.range_count = (uint32_t) term.content.charmap.size();
                        range_from[at] = (uint32_t) ranges.size();
                        for (const auto& range : term.content.charmap) {
                            ranges.push_back({ .from = range.first, .to = range.second });
                        }
                        break;
                    case PEG::Term::IDENTIFIER:
                        out.kind = Term::RULE;
                        out.text = hold(term.content.str);
                        break;
                    case PEG::Term::GROUP:
                        out.kind = Term::GROUP;
                        out.from = hold(term.content.children);
                        out.to = (uint32_t) (out.from + term.content.children.size());
                        break;
                    case PEG::Term::GROUP_MACRO:
                        out.kind = Term::PARAMETER;
                        out.from = hold(term.content.children);
                        out.to = (uint32_t) (out.from + term.content.children.size());
                        break;
                    case PEG::Term::CHOICE:
                        out.kind = Term::CHOICE;
                        break;
                    case PEG::Term::MACRO:
                        out.kind = Term::MACRO;
                        out.text = hold(term.content.macro.first);
                        out.from = hold(term.content.macro.second);
                        out.to = (uint32_t) (out.from + term.content.macro.second.size());
                        break;
                }

                terms[at] = out;
            }

            static Term::Predicate held(const PEG::Term::Predicate predicate) {
                switch (predicate) {
                    case PEG::Term::Predicate::AND: return Term::AND;
                    case PEG::Term::Predicate::NOT: return Term::NOT;
                    case PEG::Term::Predicate::NONE: return Term::NONE;
                }
                return Term::NONE;
            }

            static Term::Modifier held(const PEG::Term::Modifier modifier) {
                switch (modifier) {
                    case PEG::Term::Modifier::OPTIONAL: return Term::OPTIONAL;
                    case PEG::Term::Modifier::ZERO_OR_N: return Term::ZERO_OR_N;
                    case PEG::Term::Modifier::ONE_OR_N: return Term::ONE_OR_N;
                    case PEG::Term::Modifier::NONE: return Term::ONCE;
                }
                return Term::ONCE;
            }

            /** Compiles every rule of a grammar, and the terms of every group of them. */
            Grammar compile(const PEG::Grammar& grammar) {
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

            Compiled(const PEG::Grammar& read) {
                this->grammar = compiler.compile(read);
            }

            Compiled(const Compiled&) = delete;
            Compiled& operator=(const Compiled&) = delete;

            operator const Grammar&() const { return this->grammar; }
        };

    #endif

        /**
            The parser of a compiled grammar: the squirrel algorithm of the article, the
            two phases of error recovery of it, and the macros above for every term.
            A generated parser reads with it as it is, having only written the tables.
        */
        struct Parser {

            const Grammar& grammar;
            const std::string& input;
            const size_t len;

            /** The phase: whether a term the text does not have is read around, as an error. */
            bool recovering = false;

            /** The macros the rules declare as they are read, by the rule that declared them. */
            Context context;

            /** The rules, at the index the memo of a rule is kept by. */
            std::unordered_map<std::string, size_t> index = {};
            std::vector<std::vector<Memo>> memo = {};

            /** The version of the memo of a position: growing a left recursion bumps it. */
            std::vector<uint32_t> depth = {};

            Parser(const Grammar& grammar, const std::string& input, Context context):
                grammar(grammar),
                input(input),
                len(input.size()),
                context(std::move(context)) {
                depth.resize(len + 1);
                for (uint32_t at = 0; at < grammar.rule_count; at++) {
                    index.emplace(grammar.rules[at].name, at);
                    memo.emplace_back(len + 1);
                }
            }

            const Rule& rule(const size_t at) const {
                return this->grammar.rules[at];
            }

            const Term& term(const size_t at) const {
                return this->grammar.terms[at];
            }

            /** A rule read at a position: cached, and grown to its longest match while it
                recurses to itself. Squirrel, section 3. */
            Match match(const std::string& name, const size_t pos) {
                const auto found = index.find(name);
                if (found == index.end()) return Match{};
                const size_t at = found->second;

                Memo& entry = memo[at][pos];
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
                            Match next = match_alternatives(this->rule(at).from, this->rule(at).to, pos, this->rule(at).from);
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
                            entry.match.errors.push_back({ .code = err::CST::PARSING_STOPPED, .refs = { this->rule(at).name } });
                        }
                        // a rule written `@name` keeps what it read, for the expansions of it
                        if (entry.match.ok && this->rule(at).is_macro) add_macro(this->rule(at), entry.match);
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

            /** The terms of one alternative, read in order: all of them, or nothing. With
                recovery, a term the text does not have is an error the terms after it read
                around, and the alternative is what it could read. */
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

            /** A term read as often as its modifier says, and not a reading less. */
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

            /** One reading of a term: what it takes of the text from `pos`, the node it
                leaves there, and why it could not when it could not. */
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

            // Macros

            /** Keeps the text a macro rule read, split where the parameters of it are. */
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

            /** Whether the terms of a rule or of a group write a parameter. */
            bool holds_parameter(const size_t from, const size_t to) const {
                for (size_t at = from; at < to; at++) {
                    const Term& term = this->term(at);
                    if (term.kind == Term::PARAMETER) return true;
                    if (term.kind == Term::GROUP && holds_parameter(term.from, term.to)) return true;
                }
                return false;
            }

            /** A macro name expanded: the text it kept, read again with the arguments passed. */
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

            /** The text of a macro, read again: what it kept as it is, and its parameters
                with the arguments the expansion passes, in the order they come. */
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

            /** Adds an error to a node or to a reading, unless that very error is already there. */
            static void add_error(std::vector<err::CST::Error>& errors, const err::CST::Error& error) {
                for (const auto& one : errors) {
                    if (one.code == error.code && one.refs == error.refs) return;
                }
                errors.push_back(error);
            }

            /** What a term reads, as the notation writes it, for the error that names it. */
            static std::string describe(const Term& term) {
                switch (term.kind) {
                    case Term::LITERAL: return "'" + std::string(term.text) + "'";
                    case Term::CHARMAP: return charmap_text(term.ranges, term.range_count);
                    case Term::RULE: return term.text;
                    case Term::GROUP: return "a group";
                    case Term::PARAMETER: return "a parameter";
                    case Term::MACRO: return "@" + std::string(term.text);
                    case Term::CHOICE: return "a choice";
                }
                return "a term";
            }

            /** The text of a charmap, as the notation writes it. */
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

            /** A node says the nodes below it hold errors, so a parent knows without looking. */
            static void mark_children_errors(CST::Node& node) {
                for (auto& child : node.children) mark_children_errors(child);
                for (const auto& child : node.children) {
                    if (child.errors.size() > 0 || child.child_has_error) node.child_has_error = true;
                }
            }
        };
    }

    #ifdef RUNTIME_GRAMMAR
        /** Compiles a grammar into the tables a parser reads it by. */
        inline Compiled compile(const PEG::Grammar& grammar) {
            return Compiled(grammar);
        }
    #endif

    /** Reads a text against a compiled grammar: the whole text, or what of it could be read
        with the errors of what could not. */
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
