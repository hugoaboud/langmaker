#pragma once
#include "test.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <vector>

/*
    Cli : The cases of a command

    The cli is a program, so a case of it is the one of a program: the command line it wants
    is written into a shell, and what the command said and what it wrote are read back. What
    a command wrote is a parser, or a module, or the tree of a document: the cases read it
    with a program of their own, which is the only way to say that what the cli wrote reads
    what it should.

    Nothing is written into the project: the headers, the modules, the documents and the
    programs of the cases live in one folder of the temporary ones, made once and left behind.
*/

namespace cli_case {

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

    /** A file of the cases, written, and where it was written. */
    inline std::string written(const std::string& name, const std::string& text) {
        const std::string path = (std::filesystem::temp_directory_path() / "langmaker_cli" / name).string();
        save(path, text);
        return path;
    }

    /** What a program wrote, without the colours a report of a case writes: a case says
        what a command said of a language, and not how it says it. */
    inline std::string plain(const std::string& text) {
        std::string out = {};
        for (size_t at = 0; at < text.size(); at++) {
            // a colour is written `\033[<n>m`, and says nothing of the text around it
            if (text[at] == '\033' && at + 1 < text.size() && text[at + 1] == '[') {
                const size_t end = text.find('m', at);
                if (end != std::string::npos) { at = end; continue; }
            }
            out += text[at];
        }
        return out;
    }

    /** Whether what a command said holds a text, in either of the streams it writes. */
    inline bool says(const std::string& text, const std::string& what) {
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
            const std::filesystem::path path = std::filesystem::temp_directory_path() / "langmaker_cli";
            std::error_code none;
            std::filesystem::remove_all(path, none);
            std::filesystem::create_directories(path, none);
            return path;
        }();
        return held;
    }

    /** The command of the cli, as a shell runs it: the name of the program of the project. */
    inline std::string command() {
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
        out.out = plain(load(out_path));
        out.err = plain(load(err_path));
        return out;
    }

    /**
        Valgrind, when it is here: the cases which write what the cli writes, and the ones
        which read a document with it, run the program of the project through valgrind, so a
        leak of the cli or of a parser is a case which fails, and not one to be found by hand.
        The cases which refuse a command line do not: they exit before a document is read, and
        every one of the paths they take is read by a case which is checked.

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

    /** The path of a folder of the cases, emptied of what a former run wrote there. */
    inline std::string folder_of(const std::string& name) {
        const std::filesystem::path path = scratch() / name;
        std::error_code none;
        std::filesystem::remove_all(path, none);
        return path.string();
    }

    /** Builds a program of the cases: the source it is written as, and where it is built. */
    inline Run build(const std::string& source, const std::string& exe, const std::string& with) {
        const std::string line = std::string(compiler()) + " -std=c++20"
            + " -I " + quote((root() / "build").string())
            + " -o " + quote(exe)
            + " " + quote(source)
            + (with.empty() ? "" : " " + with);

        return shell(line);
    }

    /** The program which reads a document with the header the cli wrote, and says what it
        read of it. */
    const char* const READER = R"ZOO(#include <fstream>
#include <map>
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

    /** The program which reads a document with the module the cli wrote, and says the answer
        of it: the host of a wasm module calls the same three entry points a browser does. */
    const char* const HOST = R"ZOO(#include <cstring>
#include <fstream>
#include <map>
#include <iostream>
#include <sstream>
#include <string>

extern "C" {
    char* langmaker_alloc(int size);
    const char* langmaker_parse();
    const char* langmaker_cst();
    void langmaker_free();
}

int main(int argc, char* argv[]) {
    std::ifstream file(argv[1], std::ios::binary);
    std::ostringstream held;
    held << file.rdbuf();
    const std::string text = held.str();

    // a host writes the text of a document into the memory of the module, and reads the
    // answer of it: one document is read at a time
    std::memcpy(langmaker_alloc((int) text.size()), text.data(), text.size());

    // the answer to a document is the ast of it, and the cst the ast of it was read out of is
    // what a host which asks for it reads
    if (argc > 2 && std::string(argv[2]) == "cst") {
        langmaker_parse();
        std::cout << langmaker_cst() << std::endl;
    } else {
        std::cout << langmaker_parse() << std::endl;
    }

    langmaker_free();
    return 0;
}
)ZOO";

    /**
        The program which compiles a language with the runtime compiler of the extension, and
        says the tree of a document it reads with what it compiled, and the style sheet and the
        tests of the language: `live <peg> <gsf|-> [<doc|->] [<lss|->] [<lspec|->]`.

        A word of `-` names no file: a document which is not named is not read, and a style
        sheet or a spec which is not named is not read as one either.
    */
    const char* const LIVE = R"LIVE(#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

extern "C" {
    char* langmaker_syntax(int size);
    char* langmaker_semantics(int size);
    char* langmaker_lss(int size);
    char* langmaker_alloc(int size);
    const char* langmaker_compile();
    const char* langmaker_style();
    const char* langmaker_parse();
    const char* langmaker_spec();
    void langmaker_free();
}

/** The text of a file, or nothing when it is not one. */
static std::string text_of(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

/** The text of a file, written into a memory of the module. */
static void write(char* memory, const std::string& text) {
    std::memcpy(memory, text.data(), text.size());
}

/** Whether a word of the command line names a file, and not the absence of one. */
static bool named(int argc, char* argv[], const int at) {
    return argc > at && std::string(argv[at]) != "-";
}

int main(int argc, char* argv[]) {
    if (argc < 3) return 2;

    const std::string peg = text_of(argv[1]);
    // a language of no gsf holds no ast, and the document of it is read as its cst
    const std::string gsf = named(argc, argv, 2) ? text_of(argv[2]) : "";

    write(langmaker_syntax((int) peg.size() + 1), peg);
    write(langmaker_semantics((int) gsf.size() + 1), gsf);
    std::cout << "compile: " << langmaker_compile() << std::endl;

    if (named(argc, argv, 3)) {
        const std::string document = text_of(argv[3]);
        write(langmaker_alloc((int) document.size() + 1), document);
        std::cout << "parse: " << langmaker_parse() << std::endl;
    }

    // the style sheet of a language is what a document of it is drawn with
    if (named(argc, argv, 4)) {
        const std::string lss = text_of(argv[4]);
        write(langmaker_lss((int) lss.size() + 1), lss);
        std::cout << "style: " << langmaker_style() << std::endl;
    }

    // the tests of a language are the spec of it, which is read as an lspec
    if (named(argc, argv, 5)) {
        const std::string spec = text_of(argv[5]);
        write(langmaker_alloc((int) spec.size() + 1), spec);
        std::cout << "spec: " << langmaker_spec() << std::endl;
    }

    langmaker_free();
    return 0;
}
)LIVE";

    /** A program of the cases, built once: where it is, or what went wrong building it. */
    struct Program {
        std::string path = {};
        std::string error = {};
    };

    /** The program every case reads a document with: the header the cli wrote, and what it
        read of the document it was given. It is built once, the first time it is asked for. */
    inline const Program& reader(const bool embedded) {
        static Program held[2] = {};
        Program& out = held[embedded ? 1 : 0];
        if (!out.path.empty() || !out.error.empty()) return out;

        const std::string folder = (scratch() / (embedded ? "embedded" : "plain")).string();
        const std::string source = (scratch() / "reader.cpp").string();
        if (!std::filesystem::exists(source)) save(source, READER);

        const std::string exe = (scratch() / (embedded ? "reader_embedded" : "reader_plain")).string();
        std::string with = "-I " + quote(folder);

        // a header which holds no core of its own reads the one written beside the project
        if (!embedded) with += " -I " + quote((root() / "include").string()) + " -I " + quote((root() / "langs").string());

        const Run run = build(source, exe, with);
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
        std::string line = command() + " header " + quote(example("zoo.peg"));
        if (!syntax_only) line += " " + quote(example("zoo.gsf"));
        line += " -o " + quote((std::filesystem::path(folder_of(folder)) / "zoo.h").string());
        if (embed) line += " -e";
        return checked(line);
    }

    /** Runs the cli over a text, with the tables of the example: the gsf of it is read as
        well, unless the language is asked for by its syntax alone. */
    inline Run parsed(const std::string& text, const bool gsf = true, const bool json = false) {
        std::string line = command() + " parse " + quote(example("zoo.peg"));
        if (gsf) line += " " + quote(example("zoo.gsf"));
        if (json) line += " --json";
        line += " " + quote(text);
        return checked(line);
    }

    /** Runs the tests of an lspec with the tables of the example, the gsf of which is read as
        well unless the language is asked for by its syntax alone. */
    inline Run tested(const std::string& lspec, const bool gsf = true) {
        std::string line = command() + " test " + quote(example("zoo.peg"));
        if (gsf) line += " " + quote(example("zoo.gsf"));
        line += " " + quote(lspec);
        return checked(line);
    }

    /** The module the cli writes for the example, into a folder of the cases, and the typings
        of it. A module holds the parser of the language whole, so it is written whole. */
    inline Run write_module(const std::string& folder, const bool embed = false, const bool syntax_only = false) {
        std::string line = command() + " wasm " + quote(example("zoo.peg"));
        if (!syntax_only) line += " " + quote(example("zoo.gsf"));
        line += " -o " + quote(folder_of(folder));
        if (embed) line += " -e";
        return checked(line);
    }

    /** The program which reads a document with the module of a folder of the cases: the
        module, the host which calls it, and what they said when they could not be built. */
    inline const Program& host(const std::string& folder) {
        static std::map<std::string, Program> held = {};
        Program& out = held[folder];
        if (!out.path.empty() || !out.error.empty()) return out;

        const std::string source = (scratch() / "host.cpp").string();
        if (!std::filesystem::exists(source)) save(source, HOST);

        const std::string exe = (scratch() / ("host_" + folder)).string();
        const std::string module = (std::filesystem::path(scratch() / folder) / "zoo.wasm.cpp").string();
        std::string with = "-I " + quote((root() / "include").string()) + " -I " + quote((root() / "build").string());

        const Run run = build(source, exe, with + " " + quote(module));
        if (run.code != 0) {
            out.error = run.err;
            return out;
        }
        out.path = exe;
        return out;
    }

    /** The program which compiles a language with the runtime compiler of an extension of the
        cases, which the live server of the extension reads a language with. */
    inline const Program& live(const std::string& folder) {
        static std::map<std::string, Program> held = {};
        Program& out = held[folder];
        if (!out.path.empty() || !out.error.empty()) return out;

        const std::string source = (scratch() / "live.cpp").string();
        if (!std::filesystem::exists(source)) save(source, LIVE);

        const std::filesystem::path wasm = std::filesystem::path(scratch() / folder) / "wasm" / "live";
        const std::string exe = (scratch() / ("live_" + folder)).string();
        const std::string with = "-I " + quote(wasm.string());

        const Run run = build(source, exe, with + " " + quote((wasm / "compiler.wasm.cpp").string()));
        if (run.code != 0) {
            out.error = run.err;
            return out;
        }
        out.path = exe;
        return out;
    }

    /** Runs a program of the cases over the texts it reads. */
    inline Run run(const std::string& exe, const std::vector<std::string>& words) {
        std::string line = quote(exe);
        for (const auto& one : words) line += " " + quote(one);
        return shell(line);
    }
}
