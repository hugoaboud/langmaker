// langmaker wasm: the parser of a language, written out as the module a wasm host reads.
//
// A module is the parser of the language it is written of, and the code which a host calls:
// the tables of the language are the ones the header of it holds, so a module reads exactly
// the language the cli read, and the core it reads is the one the header was written with.
//
// The ast of a language with a gsf is what the module says of a text, and the cst of it is
// what a language of syntax only says: either one is said as json, as the parser of the
// project says it, and the typings a command writes name the types of it.

#include "cli/wasm.h"

#include <sstream>

namespace langmaker::cli {

        /** The text of a module: the parser of the language, and what a host calls of it. */
    std::string module_of(const std::string& name, const std::string& parser, const std::string& root, const bool ast, const bool embed) {
            std::ostringstream out;

            out << "// " << name << ": the parser of a language, as the wasm module of it, written by"
                << " langmaker: do not edit.\n";
            out << "//\n"
                << "// A host writes the text of a document into the memory of the module with\n"
                << "// `langmaker_alloc`, and reads the answer of `langmaker_parse`: the ast of the"
                << " document\n"
                << "// as json, or what the parser could not read of it. `langmaker_free` gives the\n"
                << "// memory of an answer back, and one document is read at a time. A text written\n"
                << "// with its terminator reads as the text before it.\n\n";

            // the parser of the language is the header of it, which the module reads, or holds
            if (embed) {
                out << parser << "\n\n";
            } else {
                out << "// the parser of the language, as the header of it\n#include \"" << name << ".h\"\n\n";
            }

            out << R"(#include <string>
#include <vector>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define LANGMAKER_EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define LANGMAKER_EXPORT extern "C"
#endif

namespace {

    /** The text a host wrote into the module, and the answer it reads back. */
    std::string input = {};
    std::string answer = {};

    /** Says the errors of a document, as a host reads them. */
    template <typename Errors>
    std::string errors_of(const Errors& errors) {
        std::string out = "{\"ok\":false,\"errors\":[";
        size_t at = 0;
        for (const auto& one : errors) out += (at++ == 0 ? "" : ",") + one.to_json();
        return out + "]}";
    }

    /** The answer to the text of a document: the tree of it as json, or its errors. */
    std::string answer_of(const std::string& text) {
        const syntax::res_t read = )" << name << R"(::parse(text);

        // a text which is not one of the language is said as far as it was read
        if (!read.ok || read.cst == nullptr) {
            std::string out = errors_of(read.errors);
            delete read.cst;
            return out;
        }
)";

            if (ast) {
                out << "\n        // the ast of the document, as the semantics of the language builds it\n"
                    << "        const " << name << "::" << root << "* ast = " << name << "::build(*read.cst, text);\n"
                    << "\n        // the cst a document was read as is the caller's to free\n"
                    << "        if (ast == nullptr) {\n"
                    << "            delete read.cst;\n"
                    << "            return \"{\\\"ok\\\":false,\\\"errors\\\":[\\\"the ast of the document was not built\\\"]}\";\n"
                    << "        }\n\n"
                    << "        std::vector<err::AST::Error> errors = {};\n"
                    << "        ast->collect_errors(errors);\n"
                    << "        if (!errors.empty()) {\n"
                    << "            const std::string out = errors_of(errors);\n"
                    << "            delete read.cst;\n"
                    << "            ast->destroy();\n"
                    << "            return out;\n"
                    << "        }\n\n"
                    << "        const std::string out = \"{\\\"ok\\\":true,\\\"ast\\\":\" + ast->to_json(text) + \"}\";\n"
                    << "        delete read.cst;\n"
                    << "        // a tree of nodes is destroyed at its root, which owns the nodes below it\n"
                    << "        ast->destroy();\n"
                    << "        return out;\n";
            } else {
                out << "\n        // a language with no gsf holds no ast, so the cst of the document is said\n"
                    << "        const std::string out = \"{\\\"ok\\\":true,\\\"cst\\\":\" + read.cst->to_json(text) + \"}\";\n"
                    << "        delete read.cst;\n"
                    << "        return out;\n";
            }

            out << R"(    }
}

// What a host calls of the module, one entry point to each step of a reading

LANGMAKER_EXPORT char* langmaker_alloc(const int size) {
    input.assign((size_t) size, '\0');
    return input.data();
}

LANGMAKER_EXPORT const char* langmaker_parse() {
    // a host which writes a text as a C string writes the terminator of it as well, and a
    // document ends before that: the grammar of a language reads the end of a text as a
    // term of its own, so the terminator of the memory of a module is not a term of it
    const std::string text = (!input.empty() && input.back() == '\0') ? input.substr(0, input.size() - 1) : input;
    answer = answer_of(text);
    return answer.c_str();
}

LANGMAKER_EXPORT void langmaker_free() {
    std::string empty = {};
    input.swap(empty);
    answer.swap(empty);
}
)";

            return out.str();
        }

        /** The type a ts file names a prop of an ast rule by, out of what fills it. */
        std::string type_of(const semantics::Grammar& grammar, const semantics::Prop& prop) {
            for (uint32_t at = prop.from; at < prop.to; at++) {
                const semantics::Transform& transform = grammar.transforms[at];
                switch (transform.kind) {
                    case semantics::Transform::TEXT_OF:
                    case semantics::Transform::VALUE_OF:
                        // a value says what it is, where it was read, and the text of it
                        return "Text";
                    case semantics::Transform::CHOICE:
                        return "string";
                    case semantics::Transform::EXISTS:
                        return "boolean";
                    case semantics::Transform::RULE:
                        // a prop which holds a node names the interface of the ast rule it
                        // builds, and not the rule of the cst it is read out of
                        if (transform.name_from < transform.name_to) return grammar.names[transform.name_from];
                        break;
                    case semantics::Transform::REF:
                        // a reference names a node of the ast, and says the text of the name
                        return "Ref";
                }
            }
            return "unknown";
        }

        /** The text of the typings of an ast: a type to each rule of it, as the module of the
            language says it, and what a host calls of the module. */
    std::string typings_of(const std::string& name, const semantics::Grammar& grammar, const std::string& root, const bool ast) {
            std::ostringstream out;

            out << "// " << name << ": the tree a document of the language is read as, written by"
                << " langmaker: do not edit.\n";

            if (!ast) {
                out << "//\n// The language holds no gsf, so the module says the cst of a document, which\n"
                    << "// holds the nodes of the notation of it.\n";
            } else {
                out << "//\n// A rule of the gsf is an interface of this file, and a prop of it is a field:\n"
                    << "// a prop of text, of a value or of a choice is a string, one of an exists is a\n"
                    << "// boolean, and one of a node names the interface of that node.\n";

                for (uint32_t at = 0; at < grammar.ruleset_count; at++) {
                    const semantics::Ruleset& ruleset = grammar.rulesets[at];

                    out << "\nexport type " << ruleset.name << " =";
                    for (uint32_t case_at = ruleset.from; case_at < ruleset.to; case_at++) {
                        out << (case_at == ruleset.from ? " " : " | ") << grammar.cases[case_at].name;
                    }
                    out << ";\n";
                }

                for (uint32_t at = 0; at < grammar.rule_count; at++) {
                    const semantics::Rule& rule = grammar.rules[at];

                    out << "\nexport interface " << rule.name << " {\n";
                    for (uint32_t prop_at = rule.from; prop_at < rule.to; prop_at++) {
                        const semantics::Prop& prop = grammar.props[prop_at];
                        const std::string type = type_of(grammar, prop);

                        out << "    " << prop.key << (prop.optional ? "?" : "") << ": ";
                        switch (prop.cardinality) {
                            case semantics::Prop::LIST: out << type << "[]"; break;
                            case semantics::Prop::MAP: out << "Record<string, " << type << ">"; break;
                            default: out << type; break;
                        }
                        out << ";\n";
                    }
                    out << "}\n";
                }
            }

            if (ast) {
                out << "\n/** A value a prop holds: what it is, where it was read, and the text of it. */\n"
                    << "export interface Text {\n"
                    << "    kind: \"text\";\n"
                    << "    start: number;\n"
                    << "    end: number;\n"
                    << "    text: string;\n"
                    << "}\n\n"
                    << "/** A reference: the name of a node of the ast, and the text of it. */\n"
                    << "export interface Ref {\n"
                    << "    kind: \"ref\";\n"
                    << "    start: number;\n"
                    << "    end: number;\n"
                    << "    text: string;\n"
                    << "}\n";
            }

            // what a host calls of the module, and what it reads of an answer
            out << "\nexport interface Error {\n"
                << "    code: string;\n"
                << "    message: string;\n"
                << "    start?: number;\n"
                << "    end?: number;\n"
                << "}\n\n"
                << "export type Result =\n"
                << "    | { ok: true; " << (ast ? "ast" : "cst") << ": " << (ast ? root : "CstNode") << " }\n"
                << "    | { ok: false; errors: Error[] };\n\n"
                << "export interface Module {\n"
                << "    /** The memory a host writes the text of a document into. */\n"
                << "    _malloc(size: number): number;\n"
                << "    _free(pointer: number): void;\n"
                << "    /** The answer to the document in that memory, as json. */\n"
                << "    _langmaker_parse(): number;\n"
                << "    _langmaker_free(): void;\n"
                << "    UTF8ToString(pointer: number): string;\n"
                << "    stringToUTF8(text: string, pointer: number, size: number): void;\n"
                << "    lengthBytesUTF8(text: string): number;\n"
                << "}\n";

            if (!ast) {
                out << "\n/** The node of a cst, as the parser of the notation says it. */\n"
                    << "export interface CstNode {\n"
                    << "    kind: string;\n"
                    << "    rule?: string;\n"
                    << "    term?: number;\n"
                    << "    start: number;\n"
                    << "    end: number;\n"
                    << "    children?: CstNode[];\n"
                    << "}\n";
            }

            return out.str();
        }

    int run_wasm(const Args& args) {
        if (args.words.size() != 1) {
            return fail("wasm reads the peg of a language, and the gsf of it when it holds one: see `langmaker wasm -h`");
        }

        const std::string peg_path = args.words[0];
        const std::string name = name_of(peg_path);

        // the tables of the language, read the way the module of it reads them
        const Read language = read_language(peg_path, args.gsf);
        if (!language.ok()) return fail(language.error, language.errors);

        // the parser of the language, as the header the module includes, and the core it
        // reads inside of it, so that what is written reads what it is written with
        const bundler::res_t written = language.semantics != nullptr
            ? bundler::bundle(name, *language.syntax, *language.semantics, true)
            : bundler::bundle(name, *language.syntax, true);
        if (!written.ok) return fail("the parser of " + name + " was not written", written.errors);

        const bool ast = language.semantics != nullptr;
        const semantics::Grammar& grammar = ast ? language.semantics->grammar : semantics::Grammar();
        const std::string root = ast && grammar.root != nullptr ? grammar.root->name : "";

        if (ast && root.empty()) return fail(args.gsf + " names no root rule, so no module of it is written");

        // the module a wasm host reads, and the typings of what it says
        const std::string module = module_of(name, written.parser, root, ast, args.embed);
        const std::string typings = typings_of(name, grammar, root, ast);

        const std::string folder = folder_of(args, peg_path);
        const std::string header_path = (std::filesystem::path(folder) / (name + ".h")).string();
        const std::string module_path = (std::filesystem::path(folder) / (name + ".wasm.cpp")).string();
        const std::string typings_path = names_file(args.output)
            ? args.output
            : (std::filesystem::path(folder) / (name + ".ts")).string();

        // a module reads the header of its language, unless it is asked to hold it
        if (!args.embed) {
            if (!save(header_path, written.parser)) return fail("cannot write " + header_path);
            std::cout << header_path << std::endl;
        }
        if (!save(module_path, module)) return fail("cannot write " + module_path);
        if (!save(typings_path, typings)) return fail("cannot write " + typings_path);

        std::cout << module_path << std::endl;
        std::cout << typings_path << std::endl;
        return 0;
    }
}
