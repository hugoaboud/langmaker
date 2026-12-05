// langmaker: the parser of a language, written out of the notation it is written in.
//
// The cli reads the peg of a language with the parser of PEG, and the gsf of it with the
// parser of GSF: both are the parsers of the notations langmaker is built with, so the
// tables of a language are read by the same code which reads the ones of this project.
//
// A language is read at run time, and not bundled: the tables of a peg are compiled, and a
// text is read with them as it is, so the cli is built with RUNTIME_MODE. A command which
// writes the code of a parser writes it out of the very same tables.
//
// A command is a name, what it means to read, and what it does with it: the table below is
// what the help of the cli says of it, so a command is added to both at once.

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifndef RUNTIME_MODE
#define RUNTIME_MODE
#endif

#include "core/bundler.h"
#include "core/semantics/compiler.h"
#include "core/semantics/parser.h"
#include "core/syntax/compiler.h"
#include "core/syntax/parser.h"

using namespace langmaker;

namespace {

    /** What a command line says: the words of it, the flags, and what is wrong with it. */
    struct Args {
        std::vector<std::string> words = {};
        std::string output = {};
        std::string gsf = {};
        bool embed = false;
        bool json = false;
        bool help = false;
        std::string error = {};
    };

    /** The text of a file, or nothing when it cannot be read. */
    std::string load(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return "";

        std::ostringstream text;
        text << file.rdbuf();
        return text.str();
    }

    /** Writes a file, and says whether it could: the folder of it is made as it goes. */
    bool save(const std::string& path, const std::string& text) {
        const std::filesystem::path folder = std::filesystem::path(path).parent_path();
        if (!folder.empty()) std::filesystem::create_directories(folder);

        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return false;

        file << text;
        return file.good();
    }

    /** Says what went wrong, and answers with the code the cli exits by. */
    int fail(const std::string& message) {
        std::cerr << "langmaker: " << message << std::endl;
        return 1;
    }

    /** Says what went wrong, and what the parser of a document said of it: the first errors
        are the ones worth reading, and a text which is not one repeats them by the hundred. */
    int fail(const std::string& message, const std::vector<std::string>& errors) {
        std::cerr << "langmaker: " << message << std::endl;

        const size_t shown = 10;
        for (size_t at = 0; at < errors.size() && at < shown; at++) std::cerr << "    " << errors[at] << std::endl;
        if (errors.size() > shown) std::cerr << "    and " << (errors.size() - shown) << " more" << std::endl;
        return 1;
    }

    /** Says what went wrong, and what the parser of a document holds as the errors of it. */
    template <typename Errors>
    int fail(const std::string& message, const Errors& errors) {
        std::vector<std::string> lines = {};
        for (const auto& one : errors) lines.push_back(one.message());
        return fail(message, lines);
    }

    /** Says the tree of a document: as a string, or as json when it is asked. A tree as a
        string ends with a line of its own, and one as json does not. */
    template <typename Node>
    void say(const Node& node, const std::string& input, const bool json) {
        if (json) std::cout << node.to_json(input) << std::endl;
        else std::cout << node.to_str(input);
    }

    // Reading a language

    /** What reading a language said: the tables of it, and what went wrong when it could
        not be read. Nothing is written out: a language is read as the tables of it. */
    struct Read {
        std::unique_ptr<syntax::Compiled> syntax = nullptr;
        std::unique_ptr<semantics::Compiled> semantics = nullptr;
        std::string error = {};
        std::vector<std::string> errors = {};

        bool ok() const { return this->error.empty(); }
    };

    /** Reads the tables of a language: the syntax of its peg, and the semantics of its gsf
        when one is given. */
    Read language_of(const std::string& peg_path, const std::string& gsf_path) {
        Read out = {};

        // the peg of the language, as the parser of PEG reads it, and the tables of it
        const std::string peg_text = load(peg_path);
        if (peg_text.empty()) {
            out.error = "cannot read " + peg_path;
            return out;
        }

        const syntax::res_t read_peg = peg::parse(peg_text);
        if (!read_peg.ok || read_peg.cst == nullptr) {
            // a text which is not a peg was read as far as it could be, and that is the
            // caller's to free
            out.error = peg_path + " is not a peg a parser is written of";
            for (const auto& one : read_peg.errors) out.errors.push_back(one.message());
            delete read_peg.cst;
            return out;
        }

        const peg::Grammar* peg_ast = peg::build(*read_peg.cst, peg_text);
        delete read_peg.cst;

        // the tree of an ast is destroyed at its root, which owns the nodes below it
        out.syntax.reset(new syntax::Compiled(syntax::compile(*peg_ast, peg_text)));
        peg_ast->destroy();

        if (!out.syntax->ok) {
            out.error = peg_path + " is not a peg a parser is written of";
            return out;
        }

        if (gsf_path.empty()) return out;

        // the gsf of the language, as the parser of GSF reads it, and the ast of it
        const std::string gsf_text = load(gsf_path);
        if (gsf_text.empty()) {
            out.error = "cannot read " + gsf_path;
            return out;
        }

        const syntax::res_t read_gsf = gsf::parse(gsf_text);
        if (!read_gsf.ok || read_gsf.cst == nullptr) {
            out.error = gsf_path + " is not a gsf a parser is written of";
            for (const auto& one : read_gsf.errors) out.errors.push_back(one.message());
            delete read_gsf.cst;
            return out;
        }

        const gsf::Grammar* gsf_ast = gsf::build(*read_gsf.cst, gsf_text);
        delete read_gsf.cst;

        // the ast of the gsf is read as the tables of it, which hold nothing of it
        out.semantics.reset(new semantics::Compiled(*gsf_ast, gsf_text));
        gsf_ast->destroy();

        return out;
    }

    // Commands

    int write(const Args& args);
    int parse(const Args& args);

    /** A command of the cli: what it is called, what it says of itself, and what it does. */
    struct Command {
        const char* name;
        const char* usage;
        const char* about;
        int (*run)(const Args& args);
    };

    const Command commands[] = {
        {
            "write",
            "langmaker write <lang> <lang.peg> [lang.gsf] [-o <path>] [-e]",
            "Write the parser of a language out of its peg, and out of its gsf.\n"
            "        A language with no gsf is written as the parser of its syntax only.\n"
            "        -o, --output <path>   where the header is written, `output/<lang>.h`\n"
            "        -e, --embed           write the core the header reads inside of it",
            write
        },
        {
            "parse",
            "langmaker parse <lang.peg> [--smt <lang.gsf>] [--json] <input>",
            "Read a text with the tables the peg of a language is compiled into.\n"
            "        The ast of the text is said as a string, or as json when it is asked,\n"
            "        and the cst of it is said when the language holds no gsf.\n"
            "        --smt <path>   the gsf the ast of the text is built with\n"
            "        --json         say the ast as json",
            parse
        }
    };

    /** What the cli says of itself, or of one of the commands of it. */
    void help(const Command* command) {
        if (command != nullptr) {
            std::cout << "usage: " << command->usage << "\n\n        " << command->about << '\n';
            return;
        }

        std::cout << "langmaker: write the parser of a language out of the notation it is written in\n\n";
        std::cout << "usage: langmaker <command> [arguments] [-h]\n\n";
        for (const auto& one : commands) std::cout << "    " << one.usage << "\n        " << one.about << "\n\n";
        std::cout << "    langmaker -h, --help\n        Show this help.\n";
    }

    // The command line

    /** The arguments of a command line: `argv[1]` names the command, and what follows it is
        what the command reads. */
    Args args_of(int argc, char* argv[]) {
        Args out = {};

        for (int at = 2; at < argc; at++) {
            const std::string arg = argv[at];

            if (arg == "-h" || arg == "--help") { out.help = true; continue; }
            if (arg == "-e" || arg == "--embed") { out.embed = true; continue; }
            if (arg == "-j" || arg == "--json") { out.json = true; continue; }
            if (arg == "-o" || arg == "--output") {
                if (at + 1 == argc) out.error = "no path after " + arg;
                else out.output = argv[++at];
                continue;
            }
            if (arg == "-s" || arg == "--smt") {
                if (at + 1 == argc) out.error = "no path after " + arg;
                else out.gsf = argv[++at];
                continue;
            }
            if (arg.size() > 1 && arg.front() == '-') { out.error = "no option " + arg; continue; }
            out.words.push_back(arg);
        }

        return out;
    }

    // The parser of a language, written out as one header

    int write(const Args& args) {
        if (args.words.size() < 2 || args.words.size() > 3) {
            return fail("write reads a language, its peg, and its gsf: see `langmaker write -h`");
        }

        const std::string name = args.words[0];
        const std::string gsf_path = args.words.size() == 3 ? args.words[2] : "";
        const std::string output = args.output.empty() ? "output/" + name + ".h" : args.output;

        // the tables of the language, read the way a parser of it reads them at run time
        const Read language = language_of(args.words[1], gsf_path);
        if (!language.ok()) return fail(language.error, language.errors);

        // the parser of the language, as one header, written out of the tables of it
        const bundler::res_t written = language.semantics != nullptr
            ? bundler::bundle(name, *language.syntax, *language.semantics, args.embed)
            : bundler::bundle(name, *language.syntax, args.embed);
        if (!written.ok) return fail("the parser of " + name + " was not written", written.errors);

        if (!save(output, written.parser)) return fail("cannot write " + output);

        std::cout << output << std::endl;
        return 0;
    }

    // The ast of a text, read with the tables of a language

    int parse(const Args& args) {
        if (args.words.size() != 2) {
            return fail("parse reads the peg of a language and the text it reads: see `langmaker parse -h`");
        }

        const std::string peg_path = args.words[0];
        const std::string input = args.words[1];

        const Read language = language_of(peg_path, args.gsf);
        if (!language.ok()) return fail(language.error, language.errors);

        // the text of the document, as the syntax of the language reads it
        const syntax::res_t read = syntax::parse(*language.syntax, input);
        if (read.cst == nullptr) return fail("cannot read " + peg_path);

        // a language with no gsf has no ast, so the cst of the document is what is said of it
        if (language.semantics == nullptr) {
            say(*read.cst, input, args.json);

            const bool ok = read.ok;
            delete read.cst;
            return ok ? 0 : fail("the text is not of the language of " + peg_path, read.errors);
        }

        // the ast of the document, as the semantics of the language builds it out of the cst
        const semantics::res_t built = semantics::parse(*language.semantics, *read.cst, input);
        const bool ok = read.ok && built.ok;
        delete read.cst;

        if (built.ast == nullptr) return fail(args.gsf + " names no root rule, so no ast is built of the text");

        say(*built.ast, input, args.json);
        delete built.ast;

        return ok ? 0 : fail("the text is not of the language of " + peg_path, built.errors);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) { help(nullptr); return 1; }

    const std::string name = argv[1];
    if (name == "-h" || name == "--help") { help(nullptr); return 0; }

    for (const auto& one : commands) {
        if (name != one.name) continue;

        const Args args = args_of(argc, argv);
        if (args.help) { help(&one); return 0; }
        if (!args.error.empty()) return fail(args.error);
        return one.run(args);
    }

    return fail("no command " + name + ": see `langmaker -h`");
}
