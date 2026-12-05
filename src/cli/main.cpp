// langmaker: the parser of a language, written out of the notation it is written in.
//
// The cli reads the peg of a language with the parser of PEG, and the gsf of it with the
// parser of GSF: both are the parsers of the notations langmaker is built with, so the
// header of a language is written by the same code which writes the ones of this project.
//
// A command is a name, what it means to read, and what it does with it: the table below is
// what the help of the cli says of it, so a command is added to both at once.

#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "core/bundler.h"
#include "core/semantics/compiler.h"
#include "core/syntax/compiler.h"

using namespace langmaker;

namespace {

    /** What a command line says: the words of it, the flags, and what is wrong with it. */
    struct Args {
        std::vector<std::string> words = {};
        std::string output = {};
        bool embed = false;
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
    template <typename Errors>
    int fail(const std::string& message, const Errors& errors) {
        std::cerr << "langmaker: " << message << std::endl;

        const size_t shown = 10;
        for (size_t at = 0; at < errors.size() && at < shown; at++) std::cerr << "    " << errors[at].message() << std::endl;
        if (errors.size() > shown) std::cerr << "    and " << (errors.size() - shown) << " more" << std::endl;
        return 1;
    }

    // Commands

    struct Command;

    int parser(const Args& args);

    /** A command of the cli: what it is called, what it says of itself, and what it does. */
    struct Command {
        const char* name;
        const char* usage;
        const char* about;
        int (*run)(const Args& args);
    };

    const Command commands[] = {
        {
            "parser",
            "langmaker parser <lang> <lang.peg> [lang.gsf] [-o <path>] [-e]",
            "Write the parser of a language out of its peg, and out of its gsf.\n"
            "        A language with no gsf is written as the parser of its syntax only.\n"
            "        -o, --output <path>   where the header is written, `output/<lang>.h`\n"
            "        -e, --embed           write the core the header reads inside of it",
            parser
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

    // The parser of a language

    /** The arguments of a command line: `argv[1]` names the command, and what follows it is
        what the command reads. */
    Args args_of(int argc, char* argv[]) {
        Args out = {};

        for (int at = 2; at < argc; at++) {
            const std::string arg = argv[at];

            if (arg == "-h" || arg == "--help") { out.help = true; continue; }
            if (arg == "-e" || arg == "--embed") { out.embed = true; continue; }
            if (arg == "-o" || arg == "--output") {
                if (at + 1 == argc) out.error = "no path after " + arg;
                else out.output = argv[++at];
                continue;
            }
            if (arg.size() > 1 && arg.front() == '-') { out.error = "no option " + arg; continue; }
            out.words.push_back(arg);
        }

        return out;
    }

    int parser(const Args& args) {
        if (args.words.size() < 2 || args.words.size() > 3) {
            return fail("parser reads a language, its peg, and its gsf: see `langmaker parser -h`");
        }

        const std::string name = args.words[0];
        const std::string peg_path = args.words[1];
        const std::string gsf_path = args.words.size() == 3 ? args.words[2] : "";
        const std::string output = args.output.empty() ? "output/" + name + ".h" : args.output;

        // the peg of the language, as the parser of PEG reads it, and the tables of it
        const std::string peg_text = load(peg_path);
        if (peg_text.empty()) return fail("cannot read " + peg_path);

        const syntax::res_t read_peg = peg::parse(peg_text);
        if (!read_peg.ok || read_peg.cst == nullptr) {
            // a text which is not a peg was read as far as it could be, and that is the
            // caller's to free
            delete read_peg.cst;
            return fail(peg_path + " is not a peg a parser is written of", read_peg.errors);
        }

        const peg::Grammar* peg_ast = peg::build(*read_peg.cst, peg_text);
        delete read_peg.cst;

        // the tree of an ast is destroyed at its root, which owns the nodes below it
        const syntax::Compiled syntax = syntax::compile(*peg_ast, peg_text);
        peg_ast->destroy();

        if (!syntax.ok) return fail(peg_path + " is not a peg a parser is written of");

        // the gsf of the language, as the parser of GSF reads it, and the ast of it
        std::optional<semantics::Compiled> semantics = std::nullopt;

        if (!gsf_path.empty()) {
            const std::string gsf_text = load(gsf_path);
            if (gsf_text.empty()) return fail("cannot read " + gsf_path);

            const syntax::res_t read_gsf = gsf::parse(gsf_text);
            if (!read_gsf.ok || read_gsf.cst == nullptr) {
                delete read_gsf.cst;
                return fail(gsf_path + " is not a gsf a parser is written of", read_gsf.errors);
            }

            const gsf::Grammar* gsf_ast = gsf::build(*read_gsf.cst, gsf_text);
            delete read_gsf.cst;

            // the ast of the gsf is read as the tables of it, which hold nothing of it
            semantics.emplace(*gsf_ast, gsf_text);
            gsf_ast->destroy();
        }

        // the parser of the language, as one header
        const bundler::res_t written = semantics.has_value()
            ? bundler::bundle(name, syntax, *semantics, args.embed)
            : bundler::bundle(name, syntax, args.embed);
        if (!written.ok) return fail("the parser of " + name + " was not written", written.errors);

        if (!save(output, written.parser)) return fail("cannot write " + output);

        std::cout << output << std::endl;
        return 0;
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
