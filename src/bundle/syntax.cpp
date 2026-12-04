#include "bundle/lib.h"

#include "lang/peg.h"
#include "syntax/parser.h"

#include <cstdint>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace bundle {

    namespace {

        /**
            Writes the tables a parser reads of a grammar: every term of every rule and of
            every group, as a compiler of the parser in memory would hold them, and the
            rules of the grammar as the ranges of that list they read.
        */
        struct Writer {

            /** The lines of the terms, at the place each of them was reserved. */
            std::vector<std::string> terms = {};
            std::ostringstream rules = {};

            /** The ranges of the charmaps, and where the ranges of each charmap start. */
            std::vector<std::pair<uint8_t, uint8_t>> held = {};

            uint32_t used = 0;

            /** How many terms the list holds, which is where the terms inside one start. */
            uint32_t held_terms = 0;

            /** How many rules the grammar has. */
            uint32_t held_rules = 0;

            std::vector<uint32_t> range_from = {};

            /** Writes the text of a term as the code of a C++ string. */
            static std::string written(const std::string& text) {
                std::ostringstream ss;
                ss << '"';
                for (const char ch : text) {
                    if (ch == '"' || ch == '\\') ss << '\\';
                    if (ch == '\n') { ss << "\\n"; continue; }
                    if (ch == '\t') { ss << "\\t"; continue; }
                    if (ch == '\r') { ss << "\\r"; continue; }
                    ss << ch;
                }
                ss << '"';
                return ss.str();
            }

            static const char* predicate(const PEG::Term::Predicate held) {
                switch (held) {
                    case PEG::Term::Predicate::AND: return "syntax::Term::AND";
                    case PEG::Term::Predicate::NOT: return "syntax::Term::NOT";
                    case PEG::Term::Predicate::NONE: return "syntax::Term::NONE";
                }
                return "syntax::Term::NONE";
            }

            static const char* modifier(const PEG::Term::Modifier held) {
                switch (held) {
                    case PEG::Term::Modifier::OPTIONAL: return "syntax::Term::OPTIONAL";
                    case PEG::Term::Modifier::ZERO_OR_N: return "syntax::Term::ZERO_OR_N";
                    case PEG::Term::Modifier::ONE_OR_N: return "syntax::Term::ONE_OR_N";
                    case PEG::Term::Modifier::NONE: return "syntax::Term::ONCE";
                }
                return "syntax::Term::ONCE";
            }

            /** Writes the terms of a list, and the terms inside them, as a range of one list. */
            uint32_t write(const std::vector<PEG::Term>& list) {
                const uint32_t from = held_terms;
                held_terms += (uint32_t) list.size();
                range_from.resize(held_terms);
                terms.resize(held_terms);

                for (size_t i = 0; i < list.size(); i++) write(list[i], from + (uint32_t) i, (uint32_t) i);
                return (uint32_t) (from + list.size());
            }

            void write(const PEG::Term& term, const uint32_t at, const uint32_t index) {
                std::string kind = "syntax::Term::CHOICE";
                std::string text = "\"\"";
                uint32_t from = 0;
                uint32_t to = 0;
                uint32_t count = 0;

                switch (term.type) {
                    case PEG::Term::LITERAL:
                        kind = "syntax::Term::LITERAL";
                        text = written(term.content.str);
                        break;
                    case PEG::Term::CHARMAP: {
                        kind = "syntax::Term::CHARMAP";
                        count = (uint32_t) term.content.charmap.size();
                        range_from[at] = (uint32_t) held.size();
                        for (const auto& range : term.content.charmap) held.push_back(range);
                        break;
                    }
                    case PEG::Term::IDENTIFIER:
                        kind = "syntax::Term::RULE";
                        text = written(term.content.str);
                        break;
                    case PEG::Term::GROUP: {
                        kind = "syntax::Term::GROUP";
                        from = held_terms;
                        to = write(term.content.children);
                        break;
                    }
                    case PEG::Term::GROUP_MACRO: {
                        kind = "syntax::Term::PARAMETER";
                        from = held_terms;
                        to = write(term.content.children);
                        break;
                    }
                    case PEG::Term::CHOICE:
                        break;
                    case PEG::Term::MACRO: {
                        kind = "syntax::Term::MACRO";
                        text = written(term.content.macro.first);
                        from = held_terms;
                        to = write(term.content.macro.second);
                        break;
                    }
                }

                std::ostringstream line;
                line << "{ .kind = " << kind
                     << ", .predicate = " << predicate(term.predicate)
                     << ", .modifier = " << modifier(term.modifier)
                     << ", .text = " << text
                     << ", .ranges = " << (count > 0 ? "GRAMMAR_RANGES + " + std::to_string(range_from[at]) : "nullptr")
                     << ", .range_count = " << count
                     << ", .from = " << from
                     << ", .to = " << to
                     << " },\n";
                this->terms[at] = line.str();
                (void) index;
                used++;
            }
        };
    }

    const res_t write_syntax_parser(std::string peg) {
        const PEG::res_t read = PEG::parse(peg);

        std::vector<err::Bundle::Error> errors = {};
        for (const auto& error : read.errors) {
            errors.push_back({ .code = err::Bundle::INVALID_GRAMMAR, .refs = { error.message() } });
        }
        delete read.grammar;
        if (!errors.empty()) return { .ok = false, .parser = nullptr, .errors = std::move(errors) };

        // the same grammar again, this time kept: the parse of it above is freed
        const PEG::res_t grammar = PEG::parse(peg);

        Writer writer;
        for (const auto& [name, rule] : *grammar.grammar) {
            const uint32_t from = writer.held_terms;
            const uint32_t to = writer.write(rule.terms);
            writer.rules << "        { .name = \"" << name << "\", .from = " << from
                         << ", .to = " << to
                         << ", .is_macro = " << (rule.is_macro ? "true" : "false") << " },\n";
            writer.held_rules++;
        }
        delete grammar.grammar;

        std::ostringstream body;
        body << "// The parser of a grammar, written by langmaker: do not edit.\n\n";
        body << "#include \"langmaker.h\"\n\n";
        body << "using namespace langmaker;\n\n";
        body << "namespace {\n\n";

        body << "    const syntax::Range GRAMMAR_RANGES[] = {\n";
        if (writer.held.empty()) body << "        { .from = 0, .to = 0 },\n";
        for (const auto& range : writer.held) {
            body << "        { .from = " << (uint32_t) range.first << ", .to = " << (uint32_t) range.second << " },\n";
        }
        body << "    };\n\n";

        body << "    const syntax::Term GRAMMAR_TERMS[] = {\n";
        if (writer.terms.empty()) body << "        { },\n";
        for (const auto& line : writer.terms) body << "    " << line;
        body << "    };\n\n";

        body << "    const syntax::Rule GRAMMAR_RULES[] = {\n";
        if (writer.held_rules == 0) body << "        { },\n";
        body << writer.rules.str() << "    };\n\n";

        body << "    const syntax::Grammar GRAMMAR = {\n";
        body << "        .terms = GRAMMAR_TERMS,\n";
        body << "        .rules = GRAMMAR_RULES,\n";
        body << "        .rule_count = " << writer.held_rules << "u,\n";
        body << "    };\n\n";
        body << "}\n\n";

        body << "const syntax::res_t langmaker::syntax::parse(std::string input, syntax::Context context) {\n";
        body << "    return syntax::read(GRAMMAR, std::move(input), std::move(context));\n";
        body << "}\n";

        Parser* parser = new Parser({ LANGMAKER_HEADER, body.str() });
        return { .ok = true, .parser = parser, .errors = {} };
    }

}
