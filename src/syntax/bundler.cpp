#include "bundle/lib.h"

#define RUNTIME_GRAMMAR

#include "lang/peg.h"
#include "syntax/parser.h"

#include <cstdint>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace bundle {

    namespace {

        /** The text of a term, as the code of a C++ string. */
        std::string written(const char* text) {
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

        /** The name a term is written with, by what it reads. */
        const char* written(const syntax::Term::Kind kind) {
            switch (kind) {
                case syntax::Term::LITERAL: return "syntax::Term::LITERAL";
                case syntax::Term::CHARMAP: return "syntax::Term::CHARMAP";
                case syntax::Term::RULE: return "syntax::Term::RULE";
                case syntax::Term::GROUP: return "syntax::Term::GROUP";
                case syntax::Term::PARAMETER: return "syntax::Term::PARAMETER";
                case syntax::Term::MACRO: return "syntax::Term::MACRO";
                case syntax::Term::CHOICE: return "syntax::Term::CHOICE";
            }
            return "syntax::Term::CHOICE";
        }

        /** The name a term is written with, by what it requires first. */
        const char* written(const syntax::Term::Predicate predicate) {
            switch (predicate) {
                case syntax::Term::AND: return "syntax::Term::AND";
                case syntax::Term::NOT: return "syntax::Term::NOT";
                case syntax::Term::NONE: return "syntax::Term::NONE";
            }
            return "syntax::Term::NONE";
        }

        /** The name a term is written with, by how often it reads. */
        const char* written(const syntax::Term::Modifier modifier) {
            switch (modifier) {
                case syntax::Term::OPTIONAL: return "syntax::Term::OPTIONAL";
                case syntax::Term::ZERO_OR_N: return "syntax::Term::ZERO_OR_N";
                case syntax::Term::ONE_OR_N: return "syntax::Term::ONE_OR_N";
                case syntax::Term::ONCE: return "syntax::Term::ONCE";
            }
            return "syntax::Term::ONCE";
        }

        /** The tables a grammar was compiled into, as the code which writes them again. */
        struct Encoder {

            const syntax::Compiler& compiler;
            const syntax::Grammar& grammar;

            Encoder(const syntax::Compiler& compiler, const syntax::Grammar& grammar):
                compiler(compiler),
                grammar(grammar) {}

            std::ostringstream body = {};

            void ranges() {
                body << "    const syntax::Range GRAMMAR_RANGES[] = {\n";
                if (compiler.ranges.empty()) body << "        { .from = 0, .to = 0 },\n";
                for (const auto& range : compiler.ranges) {
                    body << "        { .from = " << (uint32_t) range.from << ", .to = " << (uint32_t) range.to << " },\n";
                }
                body << "    };\n\n";
            }

            void terms() {
                body << "    const syntax::Term GRAMMAR_TERMS[] = {\n";
                if (compiler.terms.empty()) body << "        { },\n";
                for (const auto& term : compiler.terms) {
                    // a charmap knows its ranges as a place in the list the code holds
                    std::ostringstream ranges;
                    if (term.ranges != nullptr) ranges << "GRAMMAR_RANGES + " << (size_t) (term.ranges - compiler.ranges.data());
                    else ranges << "nullptr";

                    body << "        { .kind = " << written(term.kind)
                         << ", .predicate = " << written(term.predicate)
                         << ", .modifier = " << written(term.modifier)
                         << ", .text = " << written(term.text)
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
                    body << "        { .name = " << written(rule.name)
                         << ", .from = " << rule.from
                         << ", .to = " << rule.to
                         << ", .is_macro = " << (rule.is_macro ? "true" : "false")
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

    const res_t write_syntax_parser(std::string name, std::string peg) {
        const PEG::res_t read = PEG::parse(peg);

        std::vector<err::Bundle::Error> errors = {};
        for (const auto& error : read.errors) {
            errors.push_back({ .code = err::Bundle::INVALID_GRAMMAR, .refs = { error.message() } });
        }
        if (!errors.empty()) {
            delete read.grammar;
            return { .ok = false, .parser = nullptr, .errors = std::move(errors) };
        }

        // the grammar is compiled as the parser of a grammar in memory compiles it, and the
        // tables it made are written again as the code of a parser
        syntax::Compiler compiler;
        const syntax::Grammar grammar = compiler.compile(*read.grammar);
        delete read.grammar;

        Encoder encoder(compiler, grammar);
        encoder.ranges();
        encoder.terms();
        encoder.rules();
        encoder.grammar_table();

        std::ostringstream body;
        body << "// The parser of a grammar, written by langmaker: do not edit.\n\n";
        body << "#include \"langmaker.h\"\n\n";
        body << "using namespace langmaker;\n\n";
        body << "namespace " << name << " {\n\n";
        body << "  namespace {\n\n";
        body << encoder.body.str();
        body << "  }\n";
        body << "  const syntax::res_t parse(std::string input, syntax::Context context = {}) {\n";
        body << "      return syntax::parse(GRAMMAR, std::move(input), std::move(context));\n";
        body << "  }\n";
        body << "}\n\n";

        Parser* parser = new Parser({ LANGMAKER_HEADER, body.str() });
        return { .ok = true, .parser = parser, .errors = {} };
    }

}
