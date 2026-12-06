#pragma once

#include <cstring>
#include <string>
#include <vector>

#include "schema.h"

/*
    Syntax : Regex

    An editor colors the text of a language by patterns, and the pattern of a rule is the terms
    of it read as a regex: a literal is the text it reads, a charmap is the characters it holds,
    a choice is an alternative of the pattern, and a term which is read a number of times is a
    group the pattern repeats.

    A rule which is not such a pattern is one of no regex: a macro reads the text of a document
    at run time, a predicate reads ahead of the text, a stack is read with what the terms before
    it read, and a rule which reads itself is a text of no end.
*/

namespace langmaker::syntax {

    /** A rule of a language, as the regex an editor reads the text of it with. */
    struct Regex {
        /** Whether the rule is a pattern, and the pattern it is. */
        bool ok = false;
        std::string pattern = {};

        /** What of the rule is not a pattern, when it is not one. */
        std::string error = {};
    };

    namespace pattern {

        /** Whether a character is read as a part of a pattern, and not as itself. */
        inline bool special(const char ch) {
            switch (ch) {
                case '\\': case '^': case '$': case '.': case '|': case '?': case '*': case '+':
                case '(': case ')': case '[': case ']': case '{': case '}': case '-':
                    return true;
                default:
                    return false;
            }
        }

        /** A character, as a pattern reads it. */
        inline std::string of_char(const uint8_t ch) {
            switch (ch) {
                case '\n': return "\\n";
                case '\r': return "\\r";
                case '\t': return "\\t";
                default: break;
            }

            // a byte which is not one a text is written with is said as the byte it is
            if (ch < 0x20 || ch == 0x7f) {
                const char* digits = "0123456789abcdef";
                std::string out = "\\x";
                out += digits[(ch >> 4) & 0xf];
                out += digits[ch & 0xf];
                return out;
            }

            return special((char) ch) ? std::string("\\") + (char) ch : std::string(1, (char) ch);
        }

        /** A text, as a pattern reads it. */
        inline std::string of_text(const char* text) {
            std::string out = {};
            for (const char* it = text; it != nullptr && *it != '\0'; it++) out += of_char((uint8_t) *it);
            return out;
        }

        /** The characters a charmap holds, as a pattern reads them. */
        inline std::string of_charmap(const Term& term) {
            std::string out = {};

            for (uint32_t at = 0; at < term.range_count; at++) {
                const Range& range = term.ranges[at];
                out += of_char(range.from);
                // the characters between the two a range holds are the range of a pattern
                if (range.from != range.to) out += "-" + of_char(range.to);
            }

            return "[" + out + "]";
        }

        /** Whether a pattern is one term of one, which a pattern holding it reads as itself. */
        inline bool atom(const std::string& one) {
            if (one.empty()) return false;

            // a character is a term of its own, and an escape stands for one
            if (one.size() == 1) return true;
            if (one[0] == '\\') return one.size() == 2 || (one.size() == 4 && one[1] == 'x');

            // a charmap is a term of its own, and so is a group closed by the last character
            if (one[0] == '[' && one.back() == ']') return true;
            if (one[0] != '(' || one.back() != ')') return false;

            int depth = 0;
            for (size_t at = 0; at < one.size(); at++) {
                if (one[at] == '\\') { at++; continue; }
                if (one[at] == '(') depth++;
                else if (one[at] == ')') {
                    depth--;
                    if (depth == 0) return at + 1 == one.size();
                }
            }
            return false;
        }

        /** The terms of a rule, or of a group of one, as a pattern reads them. */
        struct Expander {

            const Grammar& grammar;

            /** The rules which are being read, which is what a rule of them cannot read. */
            std::vector<const char*> reading = {};

            explicit Expander(const Grammar& grammar): grammar(grammar) {}

            /** The rule a name is written by, and nothing when the language holds none. */
            const Rule* rule_of(const char* name) const {
                if (name == nullptr) return nullptr;

                for (uint32_t at = 0; at < this->grammar.rule_count; at++) {
                    const Rule& rule = this->grammar.rules[at];
                    if (rule.name != nullptr && std::strcmp(rule.name, name) == 0) return &rule;
                }
                return nullptr;
            }

            /** Whether a rule is being read, which is what a rule of a pattern cannot do. */
            bool reading_rule(const char* name) const {
                for (const auto* one : this->reading) {
                    if (one != nullptr && std::strcmp(one, name) == 0) return true;
                }
                return false;
            }

            /** What a term is written as, which what of it is not a pattern says. */
            std::string written_as(const Term& term) const {
                const std::string text = term.text == nullptr ? "" : term.text;

                switch (term.kind) {
                    case Term::LITERAL: return "'" + text + "'";
                    case Term::CHARMAP: return "a charmap";
                    case Term::RULE: return "the rule `" + text + "`";
                    case Term::GROUP: return "a group";
                    case Term::MACRO: return "the macro `" + text + "`";
                    case Term::PARAMETER: return "a parameter";
                    case Term::STACK: return "the stack `" + text + "`";
                    case Term::CHOICE: return "a choice";
                    case Term::END: return "the end of the text";
                }
                return "a term";
            }

            bool terms_of(const uint32_t from, const uint32_t to, std::string& out, std::string& error);
            bool term_of(const Term& term, std::string& out, std::string& error);
        };

        /**
            The terms of a rule, or of a group of one, as a pattern reads them: a choice is
            written between the terms of two alternatives, so the terms between two choices
            are one alternative of the pattern.
        */
        inline bool Expander::terms_of(const uint32_t from, const uint32_t to, std::string& out, std::string& error) {
            std::vector<std::string> alternatives = { std::string() };

            for (uint32_t at = from; at < to; at++) {
                const Term& term = this->grammar.terms[at];

                if (term.kind == Term::CHOICE) {
                    alternatives.push_back(std::string());
                    continue;
                }

                std::string one = {};
                if (!this->term_of(term, one, error)) return false;
                alternatives.back() += one;
            }

            // a pattern of one alternative is the alternative itself, and one of many is a
            // group of them, which the term which reads the rule reads as itself
            if (alternatives.size() > 1) out += "(?:";
            for (size_t at = 0; at < alternatives.size(); at++) {
                if (at > 0) out += "|";
                out += alternatives[at];
            }
            if (alternatives.size() > 1) out += ")";

            return true;
        }

        /** What a term reads, as a pattern reads it. */
        inline bool Expander::term_of(const Term& term, std::string& out, std::string& error) {
            // a predicate reads ahead of the text, and says nothing of what a pattern matches
            if (term.predicate != Term::NONE) {
                error = this->written_as(term) + " is read by a predicate (`!` or `&`), which a pattern holds no form of";
                return false;
            }

            std::string one = {};
            switch (term.kind) {
                case Term::CHOICE:
                    // a choice of no alternative reads nothing, which a pattern reads as well
                    return true;

                case Term::LITERAL:
                    one = of_text(term.text);
                    break;

                case Term::CHARMAP:
                    one = of_charmap(term);
                    break;

                case Term::END:
                    error = "the rule reads the end of a text, which a pattern holds no form of";
                    return false;

                case Term::MACRO:
                case Term::PARAMETER:
                    error = this->written_as(term) + " is read at run time, so the terms of it are no pattern";
                    return false;

                case Term::STACK:
                    error = this->written_as(term) + " is read with what the terms before it read, which a pattern holds no form of";
                    return false;

                case Term::GROUP:
                    // the terms of a group are read as the terms which hold it read them, and
                    // a choice of them is a group of its own already
                    if (!this->terms_of(term.from, term.to, one, error)) return false;
                    break;

                case Term::RULE: {
                    const Rule* rule = this->rule_of(term.text);
                    if (rule == nullptr) {
                        error = std::string("`") + (term.text == nullptr ? "" : term.text) + "` is no rule of the language";
                        return false;
                    }
                    if (rule->is_macro) {
                        error = "the rule `" + std::string(rule->name == nullptr ? "" : rule->name) + "` is a macro, which reads a text at run time";
                        return false;
                    }
                    if (rule->is_stack) {
                        error = "the rule `" + std::string(rule->name == nullptr ? "" : rule->name) + "` is a stack, which is read with what the terms before it read";
                        return false;
                    }
                    if (this->reading_rule(rule->name)) {
                        error = "the rule `" + std::string(rule->name == nullptr ? "" : rule->name) + "` reads itself, and a pattern of a text is no recursion";
                        return false;
                    }

                    this->reading.push_back(rule->name);
                    const bool ok = this->terms_of(rule->from, rule->to, one, error);
                    this->reading.pop_back();
                    if (!ok) return false;
                    break;
                }
            }

            // how many times a term is read is how many times a pattern reads it, and a term
            // which is read more than once is a group of its own
            if (term.modifier == Term::ONCE) {
                out += one;
                return true;
            }

            const std::string held = atom(one) ? one : "(?:" + one + ")";
            out += held + (term.modifier == Term::OPTIONAL ? "?" : term.modifier == Term::ZERO_OR_N ? "*" : "+");
            return true;
        }
    }

    /**
        The pattern of a rule of a language: the regex an editor reads the text a rule reads
        with, which is the terms of the rule expanded, and what of the rule is not a pattern.
    */
    inline Regex regex_of(const Grammar& grammar, const std::string& name) {
        Regex out = {};

        pattern::Expander expander(grammar);

        const Rule* rule = expander.rule_of(name.c_str());
        if (rule == nullptr) {
            out.error = "`" + name + "` is no rule of the language";
            return out;
        }
        if (rule->is_macro) {
            out.error = "`" + name + "` is a macro, which reads a text at run time";
            return out;
        }
        if (rule->is_stack) {
            out.error = "`" + name + "` is a stack, which is read with what the terms before it read";
            return out;
        }

        expander.reading.push_back(rule->name);

        std::string error = {};
        if (!expander.terms_of(rule->from, rule->to, out.pattern, error)) {
            out.pattern.clear();
            out.error = error;
            return out;
        }

        out.ok = true;
        return out;
    }
}
