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
                        << " },\n";
                }
                body << "    };\n\n";
            }

            void grammar_table() {
                body << "    const syntax::Grammar GRAMMAR = {\n";
                body << "        .terms = GRAMMAR_TERMS,\n";
                body << "        .rules = GRAMMAR_RULES,\n";
                body << "        .rule_count = " << grammar.rule_count << "u,\n";
                body << "    };\n\n";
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
        encoder.ranges_table();
        encoder.terms();
        encoder.rules();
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
        body << "  inline const syntax::res_t parse(std::string input, syntax::Context context = {}) {\n";
        body << "      return syntax::parse(GRAMMAR, std::move(input), std::move(context));\n";
        body << "  }\n";
        body << "}\n\n";

        return { .ok = true, .parser = body.str(), .errors = {} };
    }
}