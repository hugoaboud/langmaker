#pragma once
#include "../test.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <vector>

/*
    The cli is a program, so a case of it is the one of a program: the command line it
    wants is written into a shell, and what the command said and what it wrote are read
    back. The header a language is written as is then read by a program of the case's own,
    which is the only way to say that the parser the cli wrote reads what it should.

    Nothing is written into the project: the headers, the documents and the programs of the
    cases live in one folder of the temporary ones, made once and left behind.
*/

namespace cli_parser_test {

    /** A path as a shell reads it, between quotes: a path may hold a space. */
    inline std::string quote(const std::string& text) {
        return "'" + text + "'";
    }

    /** The text of a file, or nothing when it cannot be read. */
    inline std::string load(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return "";

        std::ostringstream text;
        text << file.rdbuf();
        return text.str();
    }

    /** Writes a file, making the folder of it as it goes. */
    inline void save(const std::string& path, const std::string& text) {
        const std::filesystem::path folder = std::filesystem::path(path).parent_path();
        std::error_code none;
        if (!folder.empty()) std::filesystem::create_directories(folder, none);

        std::ofstream file(path, std::ios::binary);
        file << text;
    }

    /** Whether the text of a file holds a text. */
    inline bool holds(const std::string& text, const std::string& what) {
        return text.find(what) != std::string::npos;
    }

    /** The folder of the project: the one which holds `examples`, found above the one the
        tests are run from, or above the one the binary of them was written to. */
    inline const std::filesystem::path& root() {
        static const std::filesystem::path held = [] {
            std::vector<std::filesystem::path> starts = { std::filesystem::current_path() };

            std::error_code none;
            const std::filesystem::path binary = std::filesystem::read_symlink("/proc/self/exe", none);
            if (!none) starts.push_back(binary.parent_path());

            for (const auto& start : starts) {
                for (std::filesystem::path at = start; !at.empty(); at = at.parent_path()) {
                    if (std::filesystem::exists(at / "examples" / "zoo" / "zoo.peg")) return at;
                    if (at == at.parent_path()) break;
                }
            }
            return std::filesystem::current_path();
        }();
        return held;
    }

    /** Where the cases write what the cli wrote, and the programs which read it. */
    inline const std::filesystem::path& scratch() {
        static const std::filesystem::path held = [] {
            const std::filesystem::path path = std::filesystem::temp_directory_path() / "langmaker_cli_parser";
            std::error_code none;
            std::filesystem::remove_all(path, none);
            std::filesystem::create_directories(path, none);
            return path;
        }();
        return held;
    }

    /** The command of the cli, as a shell runs it. */
    inline std::string cli() {
        return quote((root() / "build" / "langmaker").string());
    }

    /** The compiler this build was made with, and the one the programs of the cases are. */
    inline const char* compiler() {
#ifdef LANGMAKER_CXX
        return LANGMAKER_CXX;
#else
        return "g++";
#endif
    }

    /** What a command said: the code it exited by, or -1 when it did not exit, and what it
        wrote where. */
    struct Run {
        int code = -1;
        std::string out = {};
        std::string err = {};
    };

    /** Runs a command line in a shell, and reads what it wrote on both of its streams. */
    inline Run shell(const std::string& command, const std::string& folder = "") {
        const std::string out_path = (scratch() / "stdout.txt").string();
        const std::string err_path = (scratch() / "stderr.txt").string();

        std::string line = {};
        if (!folder.empty()) line += "cd " + quote(folder) + " && ";
        line += command + " > " + quote(out_path) + " 2> " + quote(err_path);

        const int waited = std::system(line.c_str());

        Run out = {};
        out.code = WIFEXITED(waited) ? WEXITSTATUS(waited) : -1;
        out.out = load(out_path);
        out.err = load(err_path);
        return out;
    }

    /**
        Valgrind, when it is here: the cases which write the header of a language, and the
        ones which read a document with it, run the program of the project through valgrind,
        so a leak of the cli or of a parser is a case which fails, and not one to be found by
        hand. The cases which refuse a command line do not: they exit before a document is
        read, and every one of the paths they take is read by a case which is checked.

        The programs are checked one at a time, and not by tracing the children of the tests
        with `--trace-children`: the cases also run the compiler, which would then be read by
        valgrind as well, and its own reports would say nothing of this project.
    */
    inline const std::string& valgrind() {
        static const std::string held = [] {
            if (std::system("command -v valgrind > /dev/null 2>&1") != 0) return std::string("");

            // `-q` leaves the streams of the program as it writes them, and a leak it finds
            // is a code of its own, so a case tells a leak from the error it asked for
            return std::string("valgrind -q --leak-check=full --show-leak-kinds=definite,indirect"
                " --errors-for-leak-kinds=definite,indirect --error-exitcode=66");
        }();
        return held;
    }

    /** Runs a program of the project, and checks the memory of it. */
    inline Run checked(const std::string& command) {
        if (valgrind().empty()) return shell(command);
        return shell(valgrind() + " " + command);
    }

    /** The peg and the gsf of the example every case writes the parser of. */
    inline std::string example(const char* file) {
        return (root() / "examples" / "zoo" / file).string();
    }

    /** A document the cases read, written once where the cases live. */
    inline std::string document(const std::string& path, const std::string& text) {
        const std::string at = (scratch() / path).string();
        if (!std::filesystem::exists(at)) save(at, text);
        return at;
    }

    /** The program every case reads a document with: the header the cli wrote, and what it
        read of the document it was given. */
    const char* const READER = R"ZOO(#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "zoo.h"

int main(int argc, char* argv[]) {
    std::ifstream file(argv[1], std::ios::binary);
    std::ostringstream held;
    held << file.rdbuf();
    const std::string text = held.str();

    const syntax::res_t read = zoo::parse(text);
    if (!read.ok || read.cst == nullptr) {
        // what could be read of a document is the caller's to free, as the document was
        delete read.cst;
        std::cout << "invalid" << std::endl;
        return 1;
    }

    const zoo::Zoo* ast = zoo::build(*read.cst, text);
    delete read.cst;

    std::cout << "animals " << ast->animals.size() << std::endl;
    for (const auto* one : ast->animals) std::cout << one->type.text(text) << std::endl;

    // a tree of nodes is destroyed at its root, which owns the nodes below it
    ast->destroy();
    return 0;
}
)ZOO";

    /** The program which reads a document with a header the cli wrote, and what it said
        when it could not be built. It is built once, the first time it is asked for. */
    struct Reader {
        std::string path = {};
        std::string error = {};
    };

    /** The reader of a header: the one which reads the core of the project, or the one
        which reads the core the header holds. */
    inline const Reader& reader(const bool embedded) {
        static Reader held[2] = {};
        Reader& out = held[embedded ? 1 : 0];
        if (!out.path.empty() || !out.error.empty()) return out;

        const std::string folder = (scratch() / (embedded ? "embedded" : "plain")).string();
        const std::string source = (scratch() / "reader.cpp").string();
        if (!std::filesystem::exists(source)) save(source, READER);

        const std::string exe = (scratch() / (embedded ? "reader_embedded" : "reader_plain")).string();
        std::string line = std::string(compiler()) + " -std=c++20 -I " + quote(folder);

        // a header which holds no core of its own reads the one written beside the project
        if (!embedded) line += " -I " + quote((root() / "include").string()) + " -I " + quote((root() / "langs").string());
        line += " -o " + quote(exe) + " " + quote(source);

        const Run run = shell(line);
        if (run.code != 0) {
            out.error = run.err;
            return out;
        }
        out.path = exe;
        return out;
    }

    /** The header the cli writes for the example, into a folder of the cases: the one of the
        whole language, or the one of a language which holds no gsf. */
    inline Run write_header(const std::string& folder, const bool embed = false, const bool syntax_only = false) {
        std::string line = cli() + " write zoo " + quote(example("zoo.peg"));
        if (!syntax_only) line += " " + quote(example("zoo.gsf"));
        line += " -o " + quote((scratch() / folder / "zoo.h").string());
        if (embed) line += " -e";
        return checked(line);
    }

    /** Runs the cli over a text, with the tables of the example: the gsf of it is read as
        well, unless the language is asked for by its syntax alone. */
    inline Run parsed(const std::string& text, const bool gsf = true, const bool json = false) {
        std::string line = cli() + " parse " + quote(example("zoo.peg"));
        if (gsf) line += " --smt " + quote(example("zoo.gsf"));
        if (json) line += " --json";
        line += " " + quote(text);
        return checked(line);
    }

    qb_suite(cli_parser, "cli > parser", {

        qb_describe("The parser of a language", {

            qb_test("the header of a language is written where it is asked for", {
                const Run run = write_header("plain");

                qb_assert(run.code == 0)
                // a command which writes a parser says nothing, and writes one file
                qb_assert(run.err.empty())
                qb_assert(holds(run.out, "zoo.h"))

                const std::string code = load((scratch() / "plain" / "zoo.h").string());
                qb_assert(code.empty() == false)
                qb_assert(holds(code, "namespace zoo {"))
                qb_assert(holds(code, "struct Animal : Node {"))
                // a header which is not asked to hold the core reads the one of the project
                qb_assert(holds(code, "#include \"langmaker.h\""))
            })

            qb_test("a language with no gsf is written as a parser of its syntax only", {
                const Run run = write_header("syntax", false, true);

                qb_assert(run.code == 0)

                const std::string code = load((scratch() / "syntax" / "zoo.h").string());
                qb_assert(holds(code, "namespace zoo {"))
                // the syntax of a language holds no ast, so no node of a gsf is written of it
                qb_assert(holds(code, "struct Animal : Node {") == false)
            })

            qb_test("the core is written inside the header when it is asked to", {
                const Run run = write_header("embedded", true);

                qb_assert(run.code == 0)

                const std::string code = load((scratch() / "embedded" / "zoo.h").string());
                qb_assert(holds(code, "struct Animal : Node {"))
                // a header which holds the core includes nothing beside the standard library
                qb_assert(holds(code, "#include \"langmaker.h\"") == false)
                qb_assert(holds(code, "namespace langmaker {"))
            })

            qb_test("the folder of a header is made as it goes", {
                const Run run = shell(
                    cli() + " write zoo " + quote(example("zoo.peg")) + " " + quote(example("zoo.gsf"))
                    + " -o " + quote((scratch() / "deep" / "one" / "two" / "zoo.h").string())
                );

                qb_assert(run.code == 0)
                qb_assert(std::filesystem::exists(scratch() / "deep" / "one" / "two" / "zoo.h"))
            })
        })

        qb_describe("The ast of a text", {

            qb_test("reads a text into the ast of its gsf", {
                const Run run = parsed("catdog");

                qb_assert(run.code == 0)
                // the ast of `catdog` holds the two animals of the example, one after the other
                qb_assert(holds(run.out, "animals: 2 nodes"))
                qb_assert(holds(run.out, "type: 'cat'"))
                qb_assert(holds(run.out, "type: 'dog'"))
            })

            qb_test("says the ast as json when it is asked", {
                const Run run = parsed("catdog", true, true);

                qb_assert(run.code == 0)
                qb_assert(holds(run.out, "{\"kind\":"))
                qb_assert(holds(run.out, "\"animals\":["))
                qb_assert(holds(run.out, "\"type\":\"cat\""))
            })

            qb_test("says the cst of a language which holds no gsf", {
                const Run run = parsed("catdog", false);

                qb_assert(run.code == 0)
                // a language with no gsf has no ast, so what was read of the text is said
                qb_assert(holds(run.out, "GRAMMAR"))
                qb_assert(holds(run.out, "RULE(animal)"))
                qb_assert(holds(run.out, "animals") == false)
            })

            qb_test("says what it could not read of a text", {
                const Run run = parsed("bird");

                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "is not of the language of"))
                // a text which is not one is read as far as it could be, and no further
                qb_assert(holds(run.err, "no match"))
            })

            qb_test("a gsf of no root rule builds no ast", {
                const std::string gsf = (scratch() / "noroot-parse.gsf").string();
                save(gsf, "Animal:\n  type = text_of()\n");

                const Run run = checked(cli() + " parse " + quote(example("zoo.peg")) + " --smt " + quote(gsf) + " catdog");
                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "root rule"))
            })
        })

        qb_describe("The header the cli wrote", {

            qb_test("reads a document of its language", {
                qb_assert(write_header("plain").code == 0)

                const Reader& plain = reader(false);
                qb_assert_or(plain.path.empty() == false, std::cout << plain.error;)

                const Run run = checked(quote(plain.path) + " " + quote(document("catdog.txt", "catdog")));
                qb_assert(run.code == 0)
                // `catdog` holds the two animals of the example, one after the other
                qb_assert(holds(run.out, "animals 2"))
                qb_assert(holds(run.out, "cat"))
                qb_assert(holds(run.out, "dog"))
            })

            qb_test("reads it with the core inside it, and nothing beside it", {
                qb_assert(write_header("embedded", true).code == 0)

                const Reader& embedded = reader(true);
                qb_assert_or(embedded.path.empty() == false, std::cout << embedded.error;)

                const Run run = checked(quote(embedded.path) + " " + quote(document("catdog.txt", "catdog")));
                qb_assert(run.code == 0)
                qb_assert(holds(run.out, "animals 2"))
            })

            qb_test("refuses a document which is not of its language", {
                const Reader& plain = reader(false);
                qb_assert_or(plain.path.empty() == false, std::cout << plain.error;)

                const Run run = checked(quote(plain.path) + " " + quote(document("bird.txt", "bird")));
                // a parser says it read nothing, and says nothing of an ast it did not build
                qb_assert(run.code == 1)
                qb_assert(holds(run.out, "invalid"))
                qb_assert(holds(run.out, "animals") == false)
            })
        })

        qb_describe("A language which is not one", {

            qb_test("a peg which is not one is refused", {
                const std::string peg = (scratch() / "broken.peg").string();
                save(peg, "grammar <- (<-\n");

                const Run run = checked(cli() + " write zoo " + quote(peg) + " -o " + quote((scratch() / "broken" / "zoo.h").string()));
                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "is not a peg a parser is written of"))
                // nothing is written of a language which could not be read
                qb_assert(std::filesystem::exists(scratch() / "broken" / "zoo.h") == false)
            })

            qb_test("a peg of no grammar rule is refused", {
                const std::string peg = (scratch() / "norule.peg").string();
                save(peg, "animal <- 'cat' / 'dog'\n");

                const Run run = shell(cli() + " write zoo " + quote(peg) + " -o " + quote((scratch() / "norule" / "zoo.h").string()));
                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "was not written"))
                qb_assert(holds(run.err, "'grammar' rule"))
            })

            qb_test("a gsf which is not one is refused", {
                const std::string gsf = (scratch() / "broken.gsf").string();
                save(gsf, "Zoo:\n  animals[] = #Animal(animal\n");

                const Run run = checked(
                    cli() + " write zoo " + quote(example("zoo.peg")) + " " + quote(gsf)
                    + " -o " + quote((scratch() / "badgsf" / "zoo.h").string())
                );
                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "is not a gsf a parser is written of"))
                qb_assert(std::filesystem::exists(scratch() / "badgsf" / "zoo.h") == false)
            })

            qb_test("a gsf of no root rule is refused", {
                const std::string gsf = (scratch() / "noroot.gsf").string();
                save(gsf, "Animal:\n  type = text_of()\n");

                const Run run = checked(
                    cli() + " write zoo " + quote(example("zoo.peg")) + " " + quote(gsf)
                    + " -o " + quote((scratch() / "noroot" / "zoo.h").string())
                );
                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "was not written"))
                qb_assert(holds(run.err, "root rule"))
            })

            qb_test("a file which is not there is refused", {
                const Run run = shell(cli() + " write zoo " + quote((scratch() / "nowhere.peg").string()));

                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "cannot read"))
            })
        })

        qb_describe("The command line", {

            qb_test("the help says what the commands do", {
                const Run run = shell(cli() + " -h");

                qb_assert(run.code == 0)
                qb_assert(holds(run.out, "langmaker write <lang> <lang.peg>"))
                qb_assert(holds(run.out, "-e, --embed"))
                qb_assert(holds(run.out, "langmaker parse <lang.peg>"))
                qb_assert(holds(run.out, "--json"))
            })

            qb_test("the help of a command is the one of the command", {
                const Run run = shell(cli() + " write --help");

                qb_assert(run.code == 0)
                qb_assert(holds(run.out, "usage: langmaker write"))
                qb_assert(holds(run.out, "syntax only"))
            })

            qb_test("the help of parse is the one of parse", {
                const Run run = shell(cli() + " parse -h");

                qb_assert(run.code == 0)
                qb_assert(holds(run.out, "usage: langmaker parse"))
                qb_assert(holds(run.out, "--smt"))
                // a language with no gsf is read as its syntax only, so the gsf is no word
                qb_assert(holds(run.out, "cst"))
            })

            qb_test("a command which is not one is refused", {
                const Run run = shell(cli() + " zebra");

                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "no command zebra"))
            })

            qb_test("an option which is not one is refused", {
                const Run run = shell(cli() + " write zoo " + quote(example("zoo.peg")) + " -x");

                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "no option -x"))
            })

            qb_test("an option with no path after it is refused", {
                const Run run = shell(cli() + " write zoo " + quote(example("zoo.peg")) + " -o");

                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "no path after -o"))
            })

            qb_test("an smt with no path after it is refused", {
                const Run run = shell(cli() + " parse " + quote(example("zoo.peg")) + " --smt");

                qb_assert(run.code == 1)
                qb_assert(holds(run.err, "no path after --smt"))
            })
        })
    })
}

using cli_parser_test::test_cli_parser;
