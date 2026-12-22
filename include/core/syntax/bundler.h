#pragma once

#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "schema.h"

/*
    Syntax : Bundler

    Writes the parser of a grammar as the code of one: the tables the compiler made of it,
    as the arrays a generated parser is write with.
*/
namespace langmaker::syntax {

    namespace {

        /** The text of a term, as the code of a C++ string. */
        std::string write(const char* text) {
            std::ostringstream ss;
            ss << '"';
            for (const char* at = text; *at != '\0'; at++) {
                switch (*at) {
                    case '"': ss << "\\\""; break;
                    case '\\': ss << "\\\\"; break;
                    case '\n': ss << "\\n"; break;
                    case '\t': ss << "\\t"; break;
                    case '\r': ss << "\\r"; break;
                    default: ss << *at; break;
                }
            }
            ss << '"';
            return ss.str();
        }

        /** The name a term is write with, by what it reads. */
        const char* write(const syntax::Term::Kind kind) {
            switch (kind) {
                case syntax::Term::LITERAL: return "syntax::Term::LITERAL";
                case syntax::Term::CHARMAP: return "syntax::Term::CHARMAP";
                case syntax::Term::RULE: return "syntax::Term::RULE";
                case syntax::Term::GROUP: return "syntax::Term::GROUP";
                case syntax::Term::PARAMETER: return "syntax::Term::PARAMETER";
                case syntax::Term::MACRO: return "syntax::Term::MACRO";
                case syntax::Term::STACK: return "syntax::Term::STACK";
                case syntax::Term::END: return "syntax::Term::END";
                case syntax::Term::CHOICE: return "syntax::Term::CHOICE";
            }
            return "syntax::Term::CHOICE";
        }

        /** The name a term is write with, by what it requires first. */
        const char* write(const syntax::Term::Predicate predicate) {
            switch (predicate) {
                case syntax::Term::AND: return "syntax::Term::AND";
                case syntax::Term::NOT: return "syntax::Term::NOT";
                case syntax::Term::NONE: return "syntax::Term::NONE";
            }
            return "syntax::Term::NONE";
        }

        /** The name a term is write with, by how often it reads. */
        const char* write(const syntax::Term::Modifier modifier) {
            switch (modifier) {
                case syntax::Term::OPTIONAL: return "syntax::Term::OPTIONAL";
                case syntax::Term::ZERO_OR_N: return "syntax::Term::ZERO_OR_N";
                case syntax::Term::ONE_OR_N: return "syntax::Term::ONE_OR_N";
                case syntax::Term::ONCE: return "syntax::Term::ONCE";
            }
            return "syntax::Term::ONCE";
        }

        /** The tables of a schema, as the code which writes them again. */
        struct Encoder {

            const syntax::Grammar& grammar;

            /** The ranges of the charmaps, kept in the order the terms name them. */
            std::vector<syntax::Range> ranges = {};
            /** Where the ranges of each term start, by the place of the term. */
            std::vector<uint32_t> range_from = {};

            std::ostringstream body = {};

            Encoder(const syntax::Grammar& grammar): grammar(grammar) {}

            /** Holds the ranges of every charmap of the schema, before they are write. */
            void hold() {
                const uint32_t count = this->terms_count();
                range_from.resize(count);

                for (uint32_t at = 0; at < count; at++) {
                    const syntax::Term& term = grammar.terms[at];
                    range_from[at] = (uint32_t) ranges.size();
                    for (uint32_t one = 0; one < term.range_count; one++) ranges.push_back(term.ranges[one]);
                }
            }

            /** How many terms the schema holds: they are one list, and a group holds more. */
            uint32_t terms_count() const {
                uint32_t count = 0;
                for (uint32_t at = 0; at < grammar.rule_count; at++) {
                    if (grammar.rules[at].to > count) count = grammar.rules[at].to;
                }
                // the terms a group or an expansion holds come after the ones of the rules
                for (uint32_t at = 0; at < count; at++) {
                    if (grammar.terms[at].to > count) count = grammar.terms[at].to;
                }
                return count;
            }

            void ranges_table() {
                body << "    const syntax::Range GRAMMAR_RANGES[] = {\n";
                if (ranges.empty()) body << "        { .from = 0, .to = 0 },\n";
                for (const auto& range : ranges) {
                    body << "        { .from = " << (uint32_t) range.from << ", .to = " << (uint32_t) range.to << " },\n";
                }
                body << "    };\n\n";
            }

            void terms() {
                body << "    const syntax::Term GRAMMAR_TERMS[] = {\n";
                if (this->terms_count() == 0) body << "        { },\n";
                for (uint32_t at = 0; at < this->terms_count(); at++) {
                    const syntax::Term& term = grammar.terms[at];

                    // a charmap knows its ranges as a place in the list the code holds
                    std::ostringstream ranges;
                    if (term.range_count > 0) ranges << "GRAMMAR_RANGES + " << range_from[at];
                    else ranges << "nullptr";

                    body << "        { .kind = " << write(term.kind)
                        << ", .predicate = " << write(term.predicate)
                        << ", .modifier = " << write(term.modifier)
                        << ", .text = " << write(term.text)
                        << ", .ranges = " << ranges.str()
                        << ", .range_count = " << term.range_count
                        << ", .from = " << term.from
                        << ", .to = " << term.to
                        << " },\n";
                }
                body << "    };\n\n";
            }

            void rules() {
                body << "    const syntax::Rule GRAMMAR_RULES[] = {\n";
                if (grammar.rule_count == 0) body << "        { },\n";
                for (uint32_t at = 0; at < grammar.rule_count; at++) {
                    const syntax::Rule& rule = grammar.rules[at];
                    body << "        { .name = " << write(rule.name)
                        << ", .from = " << rule.from
                        << ", .to = " << rule.to
                        << ", .is_macro = " << (rule.is_macro ? "true" : "false")
                        << ", .is_stack = " << (rule.is_stack ? "true" : "false")
                        << ", .root_permanent = " << (rule.root_permanent ? "true" : "false")
                        << ", .terminal = " << (rule.terminal ? "true" : "false")
                        << " },\n";
                }
                body << "    };\n\n";
            }

            void grammar_table() {
                body << "    const syntax::Grammar GRAMMAR = {\n";
                body << "        .terms = GRAMMAR_TERMS,\n";
                body << "        .rules = GRAMMAR_RULES,\n";
                body << "        .rule_count = " << grammar.rule_count << "u,\n";
                body << "        .bodies = GRAMMAR_BODIES,\n";
                body << "    };\n\n";
            }

            // The code the rules of the grammar are read by

            /** The name the body of a range of terms is written with: a range of terms is what
                a rule of a grammar reads, and a group of terms is read as one, so the name of a
                body is the range it reads. */
            static std::string alts_name(const uint32_t from, const uint32_t to) {
                return "alts_" + std::to_string(from) + "_" + std::to_string(to);
            }

            /** The name the sequence of one alternative is written with. */
            static std::string seq_name(const uint32_t from, const uint32_t to) {
                return "seq_" + std::to_string(from) + "_" + std::to_string(to);
            }

            /** The text of a term, as a comment of the code which holds no line of its own. */
            static std::string comment(const syntax::Term& term) {
                std::string out = {};
                switch (term.kind) {
                    case syntax::Term::LITERAL: out = "literal "; break;
                    case syntax::Term::CHARMAP: out = "set "; break;
                    case syntax::Term::RULE: out = "rule "; break;
                    case syntax::Term::GROUP: out = "group"; break;
                    case syntax::Term::PARAMETER: out = "parameter"; break;
                    case syntax::Term::MACRO: out = "expansion "; break;
                    case syntax::Term::STACK: out = "stack "; break;
                    case syntax::Term::END: out = "end of the text"; break;
                    case syntax::Term::CHOICE: out = "choice"; break;
                }
                if (term.kind != syntax::Term::LITERAL && term.kind != syntax::Term::RULE
                    && term.kind != syntax::Term::MACRO && term.kind != syntax::Term::STACK) {
                    return out;
                }

                // the text of a term is quoted, so a byte of it which is a backslash ends no
                // line of the code: a comment which ends with one is a line of its own and the
                // line after it
                out += '\'';
                for (const char* at = term.text; *at != '\0' && out.size() < 40; at++) {
                    const unsigned char ch = (unsigned char) *at;
                    if (ch == '\\') out += "\\\\";
                    else out += (ch < 0x20 || ch >= 0x7F) ? '.' : (char) ch;
                }
                out += '\'';
                return out;
            }

            /** The alternatives a range of terms holds, which is what a rule of the grammar
                reads: an alternative ends where a choice is written. */
            std::vector<std::pair<uint32_t, uint32_t>> alternatives(const uint32_t from, const uint32_t to) const {
                std::vector<std::pair<uint32_t, uint32_t>> out = {};
                uint32_t start = from;
                for (uint32_t at = from; at <= to; at++) {
                    if (at < to && grammar.terms[at].kind != syntax::Term::CHOICE) continue;
                    out.push_back({ start, at });
                    start = at + 1;
                }
                return out;
            }

            /** Holds the range of terms a rule is read by, and the ones of the groups it
                holds: a group of terms is read as a rule is, so it is written as one. */
            void hold_readings(const uint32_t from, const uint32_t to, std::vector<std::pair<uint32_t, uint32_t>>& out) const {
                for (uint32_t at = from; at < to; at++) {
                    const syntax::Term& term = grammar.terms[at];
                    if (term.kind != syntax::Term::GROUP && term.kind != syntax::Term::PARAMETER) continue;
                    this->hold_readings(term.from, term.to, out);
                }
                for (const auto& one : out) {
                    if (one.first == from && one.second == to) return;
                }
                out.push_back({ from, to });
            }

            /** The rules of the grammar by the names their terms are written with. */
            std::unordered_map<std::string, uint32_t> rules_by_name = {};

            /** The ranges of terms the code of the grammar reads, which are the ranges of the
                rules of it and of the groups it holds, which are read as rules are. */
            std::vector<std::pair<uint32_t, uint32_t>> held_ranges = {};

            /** Whether a range of terms is the terms of a rule written `#name`, which is read
                as the text of it and as no node of it. */
            bool terminal_range(const uint32_t from, const uint32_t to) const {
                for (uint32_t at = 0; at < grammar.rule_count; at++) {
                    if (grammar.rules[at].from == from && grammar.rules[at].to == to) return grammar.rules[at].terminal;
                }
                return false;
            }

            /** Whether a range of terms is one the code of the grammar reads. */
            bool has_range(const uint32_t from, const uint32_t to) const {
                for (const auto& one : this->held_ranges) {
                    if (one.first == from && one.second == to) return true;
                }
                return false;
            }

            /** Whether each rule of the grammar is read by the code of it where a term names
                it: a rule which reads no stack, and no rule which does, reads the same text
                wherever it stands, so the code of a term reads it where it is written. A rule
                which reads itself, or an expansion which keeps what it read, is read by the
                parser, which keeps what a rule read where it stands. */
            std::vector<bool> direct = {};

            void hold_direct() {
                const uint32_t count = grammar.rule_count;
                for (uint32_t at = 0; at < count; at++) this->rules_by_name[grammar.rules[at].name] = at;

                std::vector<std::vector<uint32_t>> named = std::vector<std::vector<uint32_t>>(count);
                for (uint32_t at = 0; at < count; at++) {
                    this->named_rules(grammar.rules[at].from, grammar.rules[at].to, named[at]);
                }

                // a rule which reads a stack, and a rule which names one, is read where it
                // stands: what it reads depends on the values of the stack
                std::vector<bool> stacks = std::vector<bool>(count, false);
                for (uint32_t at = 0; at < count; at++) {
                    if (grammar.rules[at].is_stack || grammar.rules[at].is_macro) stacks[at] = true;
                    else if (this->reads_stack(grammar.rules[at].from, grammar.rules[at].to)) stacks[at] = true;
                }
                for (bool changed = true; changed;) {
                    changed = false;
                    for (uint32_t at = 0; at < count; at++) {
                        if (stacks[at]) continue;
                        for (const uint32_t one : named[at]) {
                            if (!stacks[one]) continue;
                            stacks[at] = true;
                            changed = true;
                            break;
                        }
                    }
                }

                this->direct.assign(count, false);
                for (uint32_t at = 0; at < count; at++) {
                    if (stacks[at]) continue;
                    std::vector<bool> seen = std::vector<bool>(count, false);
                    this->direct[at] = !this->reaches(named, at, at, seen);
                }
            }

            /** Whether a rule reads the rule it is, which is what a rule which is written in
                the terms of itself says: it is read by the parser, which grows what it read. */
            bool reaches(const std::vector<std::vector<uint32_t>>& named, const uint32_t from, const uint32_t to, std::vector<bool>& seen) const {
                for (const uint32_t one : named[from]) {
                    if (one == to) return true;
                    if (seen[one]) continue;
                    seen[one] = true;
                    if (this->reaches(named, one, to, seen)) return true;
                }
                return false;
            }

            /** The rules a range of terms names, which are the ones it reads. */
            void named_rules(const uint32_t from, const uint32_t to, std::vector<uint32_t>& out) const {
                for (uint32_t at = from; at < to; at++) {
                    const syntax::Term& term = grammar.terms[at];
                    if (term.kind == syntax::Term::GROUP || term.kind == syntax::Term::PARAMETER) {
                        this->named_rules(term.from, term.to, out);
                        continue;
                    }
                    if (term.kind != syntax::Term::RULE) continue;
                    const auto found = this->rules_by_name.find(term.text);
                    if (found != this->rules_by_name.end()) out.push_back(found->second);
                }
            }

            /** Whether a range of terms reads a stack where it stands. */
            bool reads_stack(const uint32_t from, const uint32_t to) const {
                for (uint32_t at = from; at < to; at++) {
                    const syntax::Term& term = grammar.terms[at];
                    if (term.kind == syntax::Term::STACK) return true;
                    if (term.kind == syntax::Term::GROUP && this->reads_stack(term.from, term.to)) return true;
                }
                return false;
            }

            /** Writes the sets of characters of the grammar as the bytes each of them holds: a
                byte of a text is held by the set of a term, and a parser which reads a text
                reads a byte of it and not a list of ranges for every byte. */
            void charmaps() {
                bool any = false;
                for (uint32_t at = 0; at < this->terms_count(); at++) {
                    const syntax::Term& term = grammar.terms[at];
                    if (term.kind != syntax::Term::CHARMAP || term.range_count == 0) continue;

                    uint8_t mask[32] = {};
                    for (uint32_t one = 0; one < term.range_count; one++) {
                        for (uint32_t ch = term.ranges[one].from; ch <= term.ranges[one].to; ch++) {
                            mask[ch >> 3] |= (uint8_t) (1u << (ch & 7));
                        }
                    }

                    if (!any) body << "    // The bytes each set of characters of the grammar holds, as the bits of them\n\n";
                    any = true;
                    body << "    const uint8_t GRAMMAR_CHARMAP_" << at << "[32] = {";
                    for (uint32_t one = 0; one < 32; one++) body << (one == 0 ? " " : ", ") << (uint32_t) mask[one];
                    body << " };\n";
                }
                if (any) body << "\n";
            }

            /** Writes the code the rules of the grammar are read by: an alternative reads the
                terms of it one after another, and a rule reads the first alternative which
                does. */
            void readings() {
                std::vector<std::pair<uint32_t, uint32_t>> ranges = {};
                for (uint32_t at = 0; at < grammar.rule_count; at++) {
                    this->hold_readings(grammar.rules[at].from, grammar.rules[at].to, ranges);
                }
                this->held_ranges = ranges;

                body << "    // The code the rules of the grammar are read by, written by the bundler\n\n";
                for (const auto& range : ranges) {
                    body << "    bool " << alts_name(range.first, range.second) << "(syntax::Parser& p, size_t& it, uint32_t& index);\n";
                    for (const auto& one : this->alternatives(range.first, range.second)) {
                        body << "    bool " << seq_name(one.first, one.second) << "(syntax::Parser& p, size_t& it, uint32_t& index);\n";
                    }
                }
                body << "\n";

                for (const auto& range : ranges) {
                    this->write_alts(range.first, range.second);
                    for (const auto& one : this->alternatives(range.first, range.second)) {
                        this->write_seq(one.first, one.second, range.first);
                    }
                }

                body << "    /** What each rule of the grammar reads at a place, as the code of it. */\n";
                body << "    const syntax::Body GRAMMAR_BODIES[] = {\n";
                for (uint32_t at = 0; at < grammar.rule_count; at++) {
                    body << "        &" << alts_name(grammar.rules[at].from, grammar.rules[at].to)
                         << ", // " << grammar.rules[at].name << "\n";
                }
                body << "    };\n\n";
            }

            /** Writes what a range of terms reads, which is the first alternative of it which
                reads the text. */
            void write_alts(const uint32_t from, const uint32_t to) {
                const std::vector<std::pair<uint32_t, uint32_t>> alts = this->alternatives(from, to);

                body << "    /** The terms " << from << ".." << to << " of the grammar, by the alternatives of them. */\n";
                body << "    bool " << alts_name(from, to) << "(syntax::Parser& p, size_t& it, uint32_t& index) {\n";
                // a rule written `#name` reads the text of it as a node of its own, and no node
                // below it, which is what the terms of it read
                if (this->terminal_range(from, to)) body << "        const syntax::Parser::NoCollect no_collect(p);\n";
                body << "        const size_t pos = it;\n";
                body << "        syntax::Parser::Alternative best = p.alternatives_begin();\n";
                for (const auto& alt : alts) {
                    // the alternative which got the furthest into the text is what a text being
                    // written is told of, which is why a text is not read
                    body << "        {\n";
                    body << "            const uint32_t mark = p.level_size();\n";
                    body << "            if (" << seq_name(alt.first, alt.second) << "(p, it, index)) return true;\n";
                    body << "            p.alternative_lost(best, it, pos, mark);\n";
                    body << "        }\n";
                }
                body << "        return p.alternatives_end(best, it, pos);\n";
                body << "    }\n\n";
            }

            /** Writes one alternative of a range of terms, which reads the terms of it. */
            void write_seq(const uint32_t from, const uint32_t to, const uint32_t base) {
                body << "    /** The terms " << from << ".." << to << " of the grammar, as one alternative of it. */\n";
                body << "    bool " << seq_name(from, to) << "(syntax::Parser& p, size_t& it, uint32_t& index) {\n";
                body << "        const uint32_t nodes = p.level_size();\n";
                body << "        index = " << (from - base) << ";\n";

                for (uint32_t at = from; at < to; at++) this->write_term(at);

                body << "        return true;\n";
                body << "    }\n\n";
            }

            /** Writes the code one term of the grammar is read by: a term of a kind the code
                holds a reading of is read here, and a term of any other kind is read by the
                parser, which is what a term of a grammar reads of a text. */
            void write_term(const uint32_t at) {
                const syntax::Term& term = grammar.terms[at];
                const bool many = term.modifier == syntax::Term::ZERO_OR_N || term.modifier == syntax::Term::ONE_OR_N;
                // a term the grammar requires, and one it does not: a term read as often as it
                // can of zero times needs nothing
                const bool needed = term.modifier == syntax::Term::ONCE || term.modifier == syntax::Term::ONE_OR_N;
                const bool plain = term.predicate == syntax::Term::NONE;
                const bool run = plain && many && (term.kind == syntax::Term::CHARMAP || term.kind == syntax::Term::LITERAL);

                body << "\n        // term " << at << ", " << comment(term) << "\n";

                // where the sequence read the term is what it is told to have wanted, and not
                // where the term stopped reading
                if (run || (plain && (term.kind == syntax::Term::LITERAL || term.kind == syntax::Term::CHARMAP
                    || term.kind == syntax::Term::END))) {
                    body << "        const size_t pos_" << at << " = it;\n";
                }

                if (run) return this->write_run(at, needed);
                if (plain && term.kind == syntax::Term::LITERAL) return this->write_literal(at, needed);
                if (plain && term.kind == syntax::Term::CHARMAP) return this->write_charmap(at, needed);

                if (plain && term.kind == syntax::Term::END) {
                    // the end of the text reads nothing, and a term which reads nothing ends a
                    // repetition of itself, so what it reads is where the text ends
                    if (needed) body << "        if (it < p.len) { p.stopped_at(nodes, pos_" << at << ", it, " << at << "); return false; }\n";
                    body << "        index += 1;\n";
                    return;
                }

                this->write_step(at, needed, many);
            }

            /** Writes a literal of the grammar, which a text is read by as the bytes of it. */
            void write_literal(const uint32_t at, const bool needed) {
                const size_t size = std::string(grammar.terms[at].text).size();
                const std::string text = write(grammar.terms[at].text);
                const std::string test = "p.len - it >= " + std::to_string(size)
                    + " && std::memcmp(p.input.data() + it, " + text + ", " + std::to_string(size) + ") == 0";

                if (!needed) {
                    body << "        if (" << test << ") {\n";
                    body << "            p.push(p.text_node(index, it, it + " << size << "));\n";
                    body << "            it += " << size << ";\n";
                    body << "        }\n";
                    body << "        index += 1;\n";
                    return;
                }
                body << "        if (!(" << test << ")) { p.stopped_at(nodes, pos_" << at << ", it, " << at << "); return false; }\n";
                body << "        p.push(p.text_node(index, it, it + " << size << "));\n";
                body << "        it += " << size << ";\n";
                body << "        index += 1;\n";
            }

            /** Writes a set of characters of the grammar, which a text is read by as the bytes
                of it. */
            void write_charmap(const uint32_t at, const bool needed) {
                const std::string test = "it < p.len && syntax::Parser::held(GRAMMAR_CHARMAP_" + std::to_string(at)
                    + ", (uint8_t) p.input[it])";

                if (!needed) {
                    body << "        if (" << test << ") {\n";
                    body << "            p.push(p.text_node(index, it, it + 1));\n";
                    body << "            it++;\n";
                    body << "        }\n";
                    body << "        index += 1;\n";
                    return;
                }
                body << "        if (!(" << test << ")) { p.stopped_at(nodes, pos_" << at << ", it, " << at << "); return false; }\n";
                body << "        p.push(p.text_node(index, it, it + 1));\n";
                body << "        it++;\n";
                body << "        index += 1;\n";
            }

            /** Writes a run of text, which is what a term read `*` or `+` times reads: the text
                of the run is one node of the tree, and not one node for each byte of it. */
            void write_run(const uint32_t at, const bool needed) {
                const syntax::Term& term = grammar.terms[at];
                body << "        {\n";
                body << "            const size_t start = it;\n";

                if (term.kind == syntax::Term::LITERAL) {
                    const size_t size = std::string(term.text).size();
                    if (size > 0) {
                        body << "            while (p.len - it >= " << size << " && std::memcmp(p.input.data() + it, "
                             << write(term.text) << ", " << size << ") == 0) it += " << size << ";\n";
                    }
                }
                else {
                    body << "            while (it < p.len && syntax::Parser::held(GRAMMAR_CHARMAP_" << at << ", (uint8_t) p.input[it])) it++;\n";
                }

                body << "            if (it == start) {\n";
                if (needed) body << "                { p.stopped_at(nodes, pos_" << at << ", it, " << at << "); return false; }\n";
                body << "            }\n";
                body << "            else p.push(p.text_node(index, start, it));\n";
                body << "        }\n";
                body << "        index += 1;\n";
            }

            /** Writes a term any other kind of a grammar is read by, which the parser reads:
                what a term of a grammar reads of a text is what the parser reads of it. */
            void write_step(const uint32_t at, const bool needed, const bool many) {
                // a term which names a rule the code of which reads it is read by that code,
                // and every other term is read by the parser
                const syntax::Term& term = grammar.terms[at];
                const auto found = this->rules_by_name.find(term.text);
                const bool named = term.kind == syntax::Term::RULE && found != this->rules_by_name.end();
                const bool code = named && this->direct[found->second];
                // a group of terms is read by the code of its terms, which is what a group is
                // written as: a group is read as a rule is, and no term of it is read here
                const bool grouped = !code && term.kind == syntax::Term::GROUP
                    && term.predicate == syntax::Term::NONE && this->has_range(term.from, term.to);
                const std::string slot = "_" + std::to_string(at);
                // the term of a reading which one read of the term reads, which is the term of
                // the rule the term is, and not one for each time it is read
                const std::string inner = code || grouped ? "inner" + slot : "index" + slot;
                const std::string count = code || grouped ? "1" : inner + " - index";
                const std::string stop = "p.stop_at(nodes, pos_" + std::to_string(at) + ", " + std::to_string(at) + ");";

                // a rule the code of which reads it reads the terms of it as a rule of its own,
                // and keeps what it read as the node of the rule; every other term is read by
                // the parser, which reads it where the text is
                // the kind of term the code of a grammar does not read itself is read by the
                // function of it, and not by a switch of the kind at every term it reads
                std::string read = "p.step(" + std::to_string(at) + ", " + inner + ", it)";
                if (term.kind == syntax::Term::RULE) read = "p.step_rule(" + std::to_string(at) + ", " + inner + ", it)";
                else if (term.kind == syntax::Term::GROUP || term.kind == syntax::Term::PARAMETER) read = "p.step_group(" + std::to_string(at) + ", " + inner + ", it)";
                else if (term.kind == syntax::Term::MACRO) read = "p.step_macro(" + std::to_string(at) + ", " + inner + ", it)";
                else if (term.kind == syntax::Term::STACK) read = "p.step_stack(" + std::to_string(at) + ", " + inner + ", it)";
                std::string before = "uint32_t " + inner + " = " + (code || grouped ? "0" : "index") + ";\n";
                before += "                const size_t pos" + slot + " = it;\n";
                std::string keep = "";
                std::string fail = stop;
                std::string lost = "";
                if (code) {
                    const syntax::Rule& rule = grammar.rules[found->second];
                    const std::string name = write(rule.name);
                    before += "                const uint32_t mark" + slot + " = p.level_size();\n";
                    // a rule which reads no byte of the text where it is read reads nothing
                    // there, so the code of it is no reading of the text at all
                    read = "(p.reads_it_at(" + std::to_string(found->second) + ", it) && " + alts_name(rule.from, rule.to) + "(p, it, inner" + slot + "))";
                    keep = "p.rule_node(" + name + ", index, pos" + slot + ", it, mark" + slot + ");";
                    fail = "p.rule_failed(" + name + ", index, pos" + slot + ", it, mark" + slot + "); " + stop;
                    lost = "p.rule_failed(" + name + ", index, pos" + slot + ", it, mark" + slot + ");";
                }
                else if (grouped) {
                    before += "                const uint32_t mark" + slot + " = p.level_size();\n";
                    read = alts_name(term.from, term.to) + "(p, it, inner" + slot + ")";
                    keep = "p.group_node(index, pos" + slot + ", it, mark" + slot + ");";
                }

                // the term of a reading is the term of the rule the term is: a rule the code
                // of which reads a term keeps the terms of that rule, and the terms of the
                // rule which reads it are the ones of its own
                const std::string advance = code || grouped ? "index += 1;" : "index = " + inner + ";";
                if (!many) {
                    body << "        {\n";
                    body << "            " << before;
                    if (needed) {
                        body << "            if (!" << read << ") { " << fail << " return false; }\n";
                        if (!keep.empty()) body << "            " << keep << "\n";
                        body << "            " << advance << "\n";
                    }
                    else {
                        body << "            if (" << read << ") {\n";
                        if (!keep.empty()) body << "                " << keep << "\n";
                        body << "                " << advance << "\n";
                        body << "            }\n";
                        body << "            else { it = pos" << slot << "; index += 1; }\n";
                    }
                    body << "        }\n";
                    return;
                }

                // a term which reads as much of the text as it reads, which `*` and `+` write:
                // what it read is the node of the term it is, and not a node for each time it
                // read it
                body << "        {\n";
                body << "            unsigned count = 0;\n";
                body << "            size_t done = it;\n";
                body << "            uint32_t last = 1;\n";
                body << "            while (true) {\n";
                body << "                const size_t start" << slot << " = it;\n";
                body << "                " << before;
                body << "                if (!" << read << ") { " << lost << " break; }\n";
                if (code || grouped) body << "                " << keep << "\n";
                body << "                last = " << count << ";\n";
                body << "                done = it;\n";
                body << "                count++;\n";
                body << "                if (it == start" << slot << ") break;\n";
                body << "            }\n";
                // the term is wanted where the repetition of it started, which is where the
                // text is when it read no term at all
                if (needed) body << "            if (count == 0) { p.stop_at(nodes, done, " << at << "); return false; }\n";
                body << "            it = done;\n";
                body << "            index += count == 0 ? 1 : last;\n";
                body << "        }\n";
            }
        };
    }

    namespace bundler {
        struct res_t {
            const bool ok;
            const std::string parser = "";
            const std::vector<err::Bundle::Error> errors;
        };
    }

    /** The parser of a schema, as the code of one, and the errors of a schema to write. */
    inline const bundler::res_t write_syntax_parser(std::string name, const syntax::Grammar& grammar) {
        // a parser reads a document from its `grammar` rule, so a schema without one is refused
        bool root = false;
        for (uint32_t at = 0; at < grammar.rule_count; at++) {
            root = root || std::string(grammar.rules[at].name) == "grammar";
        }
        if (!root) {
            return {
                .ok = false,
                .errors = { { .code = err::Bundle::NO_GRAMMAR_RULE } }
            };
        }

        Encoder encoder(grammar);
        encoder.hold();
        encoder.hold_direct();
        encoder.ranges_table();
        encoder.charmaps();
        encoder.terms();
        encoder.rules();
        encoder.readings();
        encoder.grammar_table();

        std::ostringstream body;
        body << "// The parser of a grammar, write by langmaker: do not edit.\n\n";
        body << "#include \"langmaker.h\"\n\n";
        body << "using namespace langmaker;\n\n";
        body << "namespace " << name << " {\n\n";
        body << "  namespace {\n\n";
        body << encoder.body.str();
        body << "  }\n";
        body << "  /** The tables of the syntax of this parser, which a grammar of it is read with. */\n";
        body << "  inline const syntax::Grammar& grammar() { return GRAMMAR; }\n";
        body << "  /** The tables of this parser, as a grammar which no code reads: what the terms\n";
        body << "      of the rules of it read, which is what the parser itself reads a text by. */\n";
        body << "  inline const syntax::Grammar& interpreted() {\n";
        body << "      static const syntax::Grammar tables = {\n";
        body << "          .terms = GRAMMAR.terms,\n";
        body << "          .rules = GRAMMAR.rules,\n";
        body << "          .rule_count = GRAMMAR.rule_count,\n";
        body << "          .bodies = nullptr,\n";
        body << "      };\n";
        body << "      return tables;\n";
        body << "  }\n";
        body << "  inline const syntax::res_t parse(std::string input, syntax::Context context = {}) {\n";
        body << "      return syntax::parse(GRAMMAR, std::move(input), std::move(context));\n";
        body << "  }\n";
        body << "  inline const syntax::res_t interpret(std::string input, syntax::Context context = {}) {\n";
        body << "      return syntax::parse(interpreted(), std::move(input), std::move(context));\n";
        body << "  }\n";
        body << "}\n\n";

        return { .ok = true, .parser = body.str(), .errors = {} };
    }
}