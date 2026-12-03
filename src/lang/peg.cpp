#include "lang/peg.h"
#include "core/peek.h"

#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace PEG {

    namespace {

        struct Parser {

            const std::string& input;
            size_t len;

            /** The grammar the caller is handed: the rules are read straight into it. */
            Grammar& grammar;
            std::vector<err::PEG::Error> errors = {};

            size_t it = 0;

            Parser(const std::string& input, Grammar& grammar):
                input(input),
                len(input.size()),
                grammar(grammar) {}

            void run() {
                while (it < len) {                    
                    __SKIP(__IS_BLANK)
                    if (__AT_END) break;
                    if (__IS_NL) { it++; continue; }

                    if (at_comment()) {
                        if (!skip_comment()) break;
                        continue;
                    }

                    parse_rule();
                }
            }

            void parse_rule() {
                const size_t start = it;

                // @
                const bool is_macro = input[it] == '@';
                if (is_macro) it++;

                // rule
                __CAPTURE(name, (__IS_NAME),
                    add_error(err::PEG::INVALID_SYNTAX, start, it + 1);
                    __SKIP_LINE
                    return;
                )
                __SKIP(__IS_BLANK)

                // <-
                if (!__PEEK2('<','-')) {
                    add_error(__AT_LINE_END
                        ? __UNEXPECTED_END_CODE(PEG)
                        : err::PEG::INVALID_SYNTAX, start_name, it);
                    __SKIP_LINE
                    return;
                }
                it += 2;

                std::vector<Term> terms;
                if (!parse_terms('\0', name, terms)) {
                    // what it could not read is the rest of the line: the next rule may be intact
                    __SKIP_LINE
                    return;
                }
                if (terms.empty()) {
                    add_error(err::PEG::EMPTY_RULE, start, it);
                    return;
                }

                // a rule the text writes twice is the one it writes last
                grammar.erase(name);
                grammar.emplace(name, Rule{ name, std::move(terms), is_macro });
            }

            /** Reads terms up to `close`, or up to the end of the line when it is '\0'. */
            bool parse_terms(const char close, const std::string& rule, std::vector<Term>& terms) {
                bool ended_in_comment = false;

                while (!__AT_LINE_END) {
                    __SKIP(__IS_BLANK);
                    if (__AT_LINE_END || (close != '\0' && input[it] == close)) break;
                    if (at_comment()) {
                        const bool block = at_block_comment();
                        if (!skip_comment()) { ended_in_comment = true; break; }
                        if (!block) break;
                        continue;
                    }

                    if (input[it] == '/') {
                        if (terms.empty() || terms.back().type == Term::CHOICE) {
                            add_error(err::PEG::INVALID_SYNTAX, it, it + 1);
                            return false;
                        }
                        terms.push_back(Term::choice());
                        it++;
                        continue;
                    }
                    if (!parse_term(rule, terms)) return false;
                }

                // ends in a comment, ok if terms parsed
                if (ended_in_comment) return close == '\0' && !terms.empty();

                // ends in a choice, invalid syntax
                if (!terms.empty() && terms.back().type == Term::CHOICE) {
                    add_error(__UNEXPECTED_END_CODE(PEG), it, it);
                    return false;
                }
                if (close == '\0' || (!__AT_END && input[it] == close)) return true;

                // the group or the expansion runs to the end without closing
                add_error(__UNEXPECTED_END_CODE(PEG), it, it);
                return false;
            }

            // Terms

            bool parse_term(const std::string& rule, std::vector<Term>& terms) {
                const size_t start = it;
                const Term::Predicate predicate = parse_predicate();

                if __AT_LINE_END {
                    add_error(__UNEXPECTED_END_CODE(PEG), start, it);
                    return false;
                }

                switch (input[it]) {
                    case '\'': return parse_literal(predicate, terms);
                    case '[': return parse_charmap(predicate, terms);
                    case '(': return parse_group(predicate, ')', rule, terms);
                    case '{': return parse_group(predicate, '}', rule, terms);
                    case '@': return parse_expansion(predicate, rule, terms);
                }
                if (__IS_NAME) return parse_identifier(predicate, terms);

                add_error(err::PEG::INVALID_SYNTAX, start, it + 1);
                return false;
            }

            bool parse_literal(const Term::Predicate predicate, std::vector<Term>& terms) {
                const size_t start = it++;
                std::string content;
                bool closed = false;

                while (!__AT_LINE_END) {
                    const char ch = input[it];
                    if (ch == '\'') { closed = true; it++; break; }
                    if (ch == '\\') {
                        it++;
                        if __AT_LINE_END break;
                        content.push_back(parse_escaped_char(input[it]));
                        it++;
                        continue;
                    }
                    content.push_back(ch);
                    it++;
                }

                if (!closed) {
                    add_error(__UNEXPECTED_END_CODE(PEG), start, it); return false;
                }
                if (content.empty()) {
                    add_error(err::PEG::EMPTY_LITERAL, start, it); return false;
                }

                const Term::Modifier modifier = parse_modifier();
                terms.push_back(Term::literal(content, predicate, modifier));
                return true;
            }

            bool parse_charmap(const Term::Predicate predicate, std::vector<Term>& terms) {
                const size_t start = it++;
                const size_t from = it;
                bool closed = false;

                while (!__AT_LINE_END) {
                    if (input[it] == '\\') {
                        // an escape holds the byte after it, a closing bracket included
                        it++;
                        if (!__AT_LINE_END) it++;
                        continue;
                    }
                    if (input[it] == ']') { closed = true; break; }
                    it++;
                }

                if (!closed) { add_error(__UNEXPECTED_END_CODE(PEG), start, it); return false; }

                const size_t to = it++;
                const charmap_t charmap = parse_charmap(input, from, to);
                if (charmap.empty()) { add_error(err::PEG::EMPTY_CHARMAP, start, it); return false; }

                const Term::Modifier modifier = parse_modifier();
                terms.push_back(Term::charmap(charmap, predicate, modifier));
                return true;
            }

            bool parse_group(const Term::Predicate predicate, const char close, const std::string& rule, std::vector<Term>& terms) {
                it++; // '(' or '{'
                std::vector<Term> children;
                if (!parse_terms(close, rule, children)) return false;
                it++; // its closing sign

                const Term::Modifier modifier = parse_modifier();
                if (close == ')')
                    terms.push_back(Term::group(children, predicate, modifier));
                else if (close == '}')
                    terms.push_back(Term::group_macro(children, predicate, modifier));
                return true;
            }

            bool parse_expansion(const Term::Predicate predicate, const std::string& rule, std::vector<Term>& terms) {
                const size_t start = it++;

                __CAPTURE(name, (__IS_NAME), 
                    add_error(err::PEG::INVALID_SYNTAX, start, it + 1);
                    return false;
                )
                std::vector<Term> args;
                if (!__AT_LINE_END && input[it] == '{') {
                    it++;
                    if (!parse_terms('}', rule, args)) return false;
                    it++; // '}'
                }

                const Term::Modifier modifier = parse_modifier();
                std::pair<std::string, std::vector<Term>> macro = { name, std::move(args) };
                terms.push_back(Term::macro(macro, predicate, modifier));
                return true;
            }

            bool parse_identifier(const Term::Predicate predicate, std::vector<Term>& terms) {
                const size_t start = it;
                __CAPTURE(name, (__IS_NAME), 
                    add_error(err::PEG::INVALID_SYNTAX, start, it + 1);
                    return false;
                )
                const Term::Modifier modifier = parse_modifier();
                terms.push_back(Term::identifier(name, predicate, modifier));
                return true;
            }

            Term::Predicate parse_predicate() {
                if __AT_LINE_END return Term::Predicate::NONE;
                switch (input[it]) {
                    case '&': it++; return Term::Predicate::AND;
                    case '!': it++; return Term::Predicate::NOT;
                }
                return Term::Predicate::NONE;
            }

            Term::Modifier parse_modifier() {
                if __AT_LINE_END return Term::Modifier::NONE;
                switch (input[it]) {
                    case '?': it++; return Term::Modifier::OPTIONAL;
                    case '*': it++; return Term::Modifier::ZERO_OR_N;
                    case '+': it++; return Term::Modifier::ONE_OR_N;
                }
                return Term::Modifier::NONE;
            }

            // The text

            bool at_comment() const {
                return at_block_comment() || (it + 1 < input.size() && input[it] == '/' && input[it + 1] == '/');
            }

            bool at_block_comment() const {
                return it + 1 < input.size() && input[it] == '/' && input[it + 1] == '*';
            }

            bool skip_comment() {
                const size_t start = it;
                if (!at_block_comment()) { __SKIP_LINE; return true; }

                it += 2;
                while (!__AT_END && !(input[it] == '*' && it + 1 < input.size() && input[it + 1] == '/')) it++;
                if (__AT_END) {
                    add_error(err::PEG::UNEXPECTED_EOF, start, it);
                    return false;
                }
                it += 2; // the closing star and slash
                return true;
            }

            void add_error(const err::PEG::Code code, const uint32_t start = err::NOPOS, const uint32_t end = err::NOPOS, std::initializer_list<std::string> refs = {}) {
                errors.push_back({ code, std::vector<std::string>(refs), start, end });
            }

            // 

            static char parse_escaped_char(const char ch) {
                switch (ch) {
                    case 'n': return '\n';
                    case 't': return '\t';
                    case 'r': return '\r';
                    case '0': return '\0';
                }
                return ch;
            }

            static uint8_t parse_hex_digit(const char ch) {
                if (ch >= '0' && ch <= '9') return (uint8_t) (ch - '0');
                if (ch >= 'A' && ch <= 'F') return (uint8_t) (ch - 'A' + 10);
                if (ch >= 'a' && ch <= 'f') return (uint8_t) (ch - 'a' + 10);
                return 0;
            }

            static charmap_t parse_charmap(const std::string& def, size_t i, const size_t end) {
                charmap_t charmap;
                for (; i < end; i++) {
                    if (def[i] == '\\' && i + 1 < end) {
                        const uint8_t ch = (uint8_t) parse_escaped_char(def[i + 1]);
                        charmap.push_back({ ch, ch });
                        i++;
                        continue;
                    }
                    if (def[i] == '#' && i + 3 < end && def[i + 1] == 'x') {
                        const uint8_t ch = (uint8_t) (16 * parse_hex_digit(def[i + 2]) + parse_hex_digit(def[i + 3]));
                        charmap.push_back({ ch, ch });
                        i += 3;
                        continue;
                    }
                    if (i + 2 < end && def[i + 1] == '-') {
                        charmap.push_back({ (uint8_t) def[i], (uint8_t) def[i + 2] });
                        i += 2;
                        continue;
                    }
                    charmap.push_back({ (uint8_t) def[i], (uint8_t) def[i] });
                }
                return charmap;
            }
        };
    }

    const res_t parse(std::string ebnf) {
        Grammar* grammar = new Grammar();
        Parser parser(ebnf, *grammar);
        parser.run();

        if (parser.errors.empty() && !parser.grammar.contains("grammar")) {
            parser.add_error(err::PEG::NO_GRAMMAR_RULE);
        }

        return {
            .ok = parser.errors.empty(),
            .grammar = grammar,
            .errors = std::move(parser.errors)
        };
    }

}
