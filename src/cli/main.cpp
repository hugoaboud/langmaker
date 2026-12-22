// langmaker: the parser of a language, written out of the notation it is written in.
//
// The cli reads a language as the parser of the notation reads it, and every command of it
// holds what it does with a language in a header of its own: what this file does is route a
// command line to the command it names, and say the commands there are when it names none.
//
// A language is read at run time, and not bundled: the tables of a peg are compiled, and a
// text is read with them as it is, so the cli is built with RUNTIME_MODE. A command which
// writes the code of a parser writes it out of the very same tables.

#include <iostream>
#include <string>

#include "cli/header.h"
#include "cli/parse.h"
#include "cli/vscode.h"
#include "cli/test.h"
#include "cli/wasm.h"

using namespace langmaker;
using namespace langmaker::cli;

namespace {

    /** The commands of the cli, in the order the help says them. */
    const Command* const commands[] = {
        &header_command,
        &wasm_command,
        &vscode_command,
        &test_command,
        &parse_command
    };

    /** What the cli says of itself, or of one of the commands of it. */
    void help(const Command* command) {
        if (command != nullptr) {
            std::cout << "usage: " << command->usage << "\n\n        " << command->about << '\n';
            return;
        }

        std::cout << "langmaker: write the parser of a language out of the notation it is written in\n\n";
        std::cout << "usage: langmaker <command> [arguments] [-h]\n\n";
        for (const auto* one : commands) std::cout << "    " << one->usage << "\n        " << one->about << "\n\n";
        std::cout << "    langmaker -h, --help\n        Show this help.\n";
    }

    /** The arguments of a command line: `argv[1]` names the command, and what follows it is
        what the command reads. The word which names the gsf of a language is read by the
        caller, which is what knows how many words the command reads. */
    Args args_of(int argc, char* argv[]) {
        Args out = {};

        for (int at = 2; at < argc; at++) {
            const std::string arg = argv[at];

            if (arg == "-h" || arg == "--help") { out.help = true; continue; }
            if (arg == "-e" || arg == "--embed") { out.embed = true; continue; }
            if (arg == "-j" || arg == "--json") { out.json = true; continue; }
            if (arg == "-l" || arg == "--live") { out.live = true; continue; }
            if (arg == "-o" || arg == "--output") {
                if (at + 1 == argc) out.error = "no path after " + arg;
                else out.output = argv[++at];
                continue;
            }
            // a feature of an extension is a folder of a name of its own, and the flag reads
            // every word after it which is no option of its own: the words of a command line
            // which name the folders of an extension come after the ones which name a project
            if (arg == "-i" || arg == "--impl") {
                const size_t first = out.impl.size();
                while (at + 1 < argc && argv[at + 1][0] != '-') out.impl.push_back(argv[++at]);
                if (out.impl.size() == first) out.error = "no folder after " + arg;
                continue;
            }
            if (arg.size() > 1 && arg.front() == '-') { out.error = "no option " + arg; continue; }
            out.words.push_back(arg);
        }

        return out;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) { help(nullptr); return 1; }

    const std::string name = argv[1];
    if (name == "-h" || name == "--help") { help(nullptr); return 0; }

    for (const auto* command : commands) {
        if (name != command->name) continue;

        Args args = args_of(argc, argv);
        if (args.help) { help(command); return 0; }
        if (!args.error.empty()) return fail(args.error);

        // the second word of a command line names the gsf of the language when the command
        // reads one word more than the least it reads
        if (args.words.size() == command->words + 1) {
            args.gsf = args.words[1];
            args.words.erase(args.words.begin() + 1);
        }

        return command->run(args);
    }

    return fail("no command " + name + ": see `langmaker -h`");
}
