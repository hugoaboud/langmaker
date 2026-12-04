#pragma once

/*
    What the bundling of a parser is, and no more: the parser of a grammar in memory and
    the parser written of it read with the same code, so testing every grammar twice says
    nothing the syntax tests do not. What is tested here is that a parser can be written,
    that it compiles against nothing but the bundled header, and that what it reads is the
    same the parser in memory reads — over a grammar of each shape, not over all of them.
*/

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

#include "../../lib/test.h"
#include "core/bundle.h"
#include "core/syntax/bundler.h"
#include "core/syntax/parser.h"

/** The lines a command prints, and whether it ended well. */
static std::string shell(const std::string& command, bool& ok) {
    std::string out;
    FILE* pipe = popen((command + " 2>&1").c_str(), "r");
    if (pipe == nullptr) { ok = false; return out; }

    char buf[4096];
    while (fgets(buf, sizeof(buf), pipe) != nullptr) out += buf;
    ok = pclose(pipe) == 0;
    return out;
}

/** What a parser read of a text: the tree of it, and the errors of the parse. */
static std::string read_as_text(const CST::Node* cst, const std::string& input, const std::vector<err::CST::Error>& errors) {
    std::ostringstream ss;
    if (cst != nullptr) ss << cst->to_str(input);
    for (const auto& error : errors) ss << error.code_str() << ": " << error.message() << "\n";
    return ss.str();
}

/** The header of every parser, written once for all of them. */
static bool header_written(std::string& path) {
    static bool written = false;
    static std::string held;
    if (written) { path = held; return true; }

    std::filesystem::create_directories("tmp/bundle");
    std::ofstream header("tmp/bundle/langmaker.h");
    header << bundle::LANGMAKER_HEADER;
    header.close();

    held = "tmp/bundle/langmaker.h";
    path = held;
    written = true;
    return true;
}

/**
    The program of a grammar, written for it and compiled, once for every test which reads
    with it: the parser langmaker writes, and a main which reads a text with it and prints
    what it read. The program is a file, so a test reads with it as a user would.
*/
static const std::string& program(const std::string& def, bool& ok, std::string& why) {
    static std::map<std::string, std::string> built;

    const auto found = built.find(def);
    if (found != built.end()) {
        ok = !found->second.empty();
        return found->second;
    }

    const std::string& empty = built[def];
    std::string header;
    header_written(header);

    const auto read = PEG::parse(def);
    const auto schema = syntax::compile(*read.grammar);
    const auto written = syntax::write_syntax_parser("test", schema);
    delete read.grammar;

    if (!written.ok || written.parser == nullptr) {
        why = "the grammar is not one a parser can be written of";
        delete written.parser;
        return empty;
    }

    std::ostringstream base;
    base << "tmp/bundle/parser" << built.size();

    std::ofstream source(base.str() + ".cpp");
    source << written.parser->body;
    source << "\n#include <fstream>\n#include <iostream>\n";
    source << "int main(int argc, char* argv[]) {\n";
    source << "    std::ifstream file(argv[1]);\n";
    source << "    std::ostringstream buf;\n";
    source << "    buf << file.rdbuf();\n";
    source << "    const std::string input = buf.str();\n";
    source << "    const langmaker::syntax::res_t res = test::parse(input);\n";
    source << "    std::cout << res.cst->to_str(input);\n";
    source << "    for (const auto& error : res.errors) std::cout << error.code_str() << \": \" << error.message() << \"\\n\";\n";
    source << "    delete res.cst;\n";
    source << "    return 0;\n";
    source << "}\n";
    source.close();
    delete written.parser;

    bool compiled = false;
    const std::string output = shell("g++ -std=c++20 -Iinclude -Itmp/bundle -o " + base.str() + " " + base.str() + ".cpp", compiled);
    ok = compiled;
    if (!compiled) why = "the parser does not compile:\n" + output;
    else built[def] = base.str();

    return built[def];
}

/** What the parser written of a grammar reads of a text. */
static std::string written_reading(const std::string& def, const std::string& input, bool& ok, std::string& why) {
    const std::string& path = program(def, ok, why);
    if (!ok) return "";

    std::ofstream file("tmp/bundle/input.txt");
    file << input;
    file.close();

    return shell(path + " tmp/bundle/input.txt", ok);
}

/** What the parser of a grammar in memory reads of a text. */
static std::string memory_reading(const std::string& def, const std::string& input) {
    const auto grammar = PEG::parse(def);

    syntax::Compiler compiler;
    const auto res = syntax::parse(compiler.compile(*grammar.grammar), input);
    const std::string text = read_as_text(res.cst, input, res.errors);
    delete res.cst;
    delete grammar.grammar;
    return text;
}

// A text read by the parser written for a grammar, and by the parser of it in memory,
// which must read the same
#define SAME_READING(DEF, INPUT) \
    { \
        bool read = true; \
        std::string why; \
        const std::string written = written_reading(DEF, INPUT, read, why); \
        qb_assert_or(read == true, std::cout << "      " << why;) \
        const std::string memory = memory_reading(DEF, INPUT); \
        qb_assert_or(written == memory, std::cout << "      written:\n" << written << "      in memory:\n" << memory;) \
    }

qb_suite(syntax_bundler, "syntax > bundler", {

    qb_describe("Header", {

        qb_test("the bundled header compiles on its own", {
            std::string path;
            header_written(path);

            bool compiled = false;
            const std::string output = shell("g++ -std=c++20 -Wall -Wextra -fsyntax-only " + path, compiled);
            qb_assert_or(compiled == true, std::cout << output;)
        })

        // the notation is bundled under the guard which turns it on, the bundling errors are not
        qb_test("the bundled header holds the grammar compiler, guarded", {
            const std::string header = bundle::LANGMAKER_HEADER;

            qb_assert(header.find("namespace langmaker") != std::string::npos)
            qb_assert(header.find("namespace syntax") != std::string::npos)
            qb_assert(header.find("namespace CST") != std::string::npos)
            qb_assert(header.find("namespace err") != std::string::npos)

            qb_assert(header.find("#ifdef RUNTIME_MODE") != std::string::npos)
            qb_assert(header.find("namespace Bundle") == std::string::npos)
        })

        // the same header declares a parser of a grammar read at run time, once the guard
        // is turned on: the notation, the compiler of it, and the parser of the tables
        qb_test("the bundled header can be read with RUNTIME_MODE", {
            std::string path;
            header_written(path);

            std::ofstream source("tmp/bundle/runtime.cpp");
            source << "#define RUNTIME_MODE\n";
            source << "#include \"langmaker.h\"\n";
            source << "int main() {\n";
            source << "    const auto grammar = langmaker::PEG::parse(\"grammar <- 'a'\");\n";
            source << "    langmaker::syntax::Compiler compiler;\n";
            source << "    const auto res = langmaker::syntax::parse(compiler.compile(*grammar.grammar), \"a\");\n";
            source << "    delete res.cst;\n";
            source << "    delete grammar.grammar;\n";
            source << "    return 0;\n";
            source << "}\n";
            source.close();

            bool compiled = false;
            const std::string output = shell("g++ -std=c++20 -Wall -Wextra -Iinclude -Itmp/bundle -fsyntax-only tmp/bundle/runtime.cpp", compiled);
            qb_assert_or(compiled == true, std::cout << output;)
        })

    })

    qb_describe("Written parser", {

        // the shortest a grammar can be: one literal, and the node of it
        qb_test("a parser is written of a grammar and reads with it", {
            const std::string def = "grammar <- 'a'";

            bool read = true;
            std::string why;
            const std::string written = written_reading(def, "a", read, why);
            qb_assert_or(read == true, std::cout << "      " << why;)
            qb_assert(written == memory_reading(def, "a"))
            qb_assert(written.find("LITERAL") != std::string::npos)

            // the text it cannot read is the error the parser of it in memory reports
            SAME_READING(def, "b")
        })

        // a language of rules, groups, choices, modifiers and a macro of its own
        qb_test("a parser of a larger grammar reads a document", {
            const std::string def =
                "grammar <- (declaration / usage)+\n"
                "declaration <- '@' name ' ' body ['\\n']\n"
                "usage <- name (' ' name)* ['\\n']\n"
                "name <- [a-z]+\n"
                "body <- [ -~]+\n";

            SAME_READING(def, "@verb hello world\nalpha beta gamma\n")
            SAME_READING(def, "@verb hello world\nALPHA\n")
        })

        // the rules of a parser are the ones of the grammar, left recursion included
        qb_test("a parser keeps the left recursion of its grammar", {
            const std::string def = "grammar <- grammar '+' 'n' / 'n'";

            SAME_READING(def, "n+n+n")
            SAME_READING(def, "n+n+x")
        })

        // an expansion reads the text a macro of its grammar kept, as the parser in memory does
        qb_test("a parser keeps the macros of its grammar", {
            const std::string def = "grammar <- verb '\\n' @verb\n@verb <- [a-z]+";

            SAME_READING(def, "ab\nab")
            SAME_READING(def, "ab\ncd")
        })

        // the errors of a text nothing reads are the ones the parser in memory reports
        qb_test("a parser keeps the error recovery of a text it cannot read", {
            const std::string def = "grammar <- item ':' item\nitem <- [a-z]+";

            SAME_READING(def, "ab:1")
            SAME_READING(def, "x")
        })

    })

    qb_describe("Grammar", {

        // a parser reads a document from its `grammar` rule, so a schema without one says so
        qb_test("a schema that names no grammar rule is not bundled", {
            const auto read = PEG::parse("rule <- 'a'");
            const auto schema = syntax::compile(*read.grammar);
            const auto res = syntax::write_syntax_parser("test", schema);
            delete read.grammar;

            qb_assert(res.ok == false)
            qb_assert(res.parser == nullptr)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::Bundle::NO_GRAMMAR_RULE)
            qb_assert(res.errors[0].message() == "The grammar names no 'grammar' rule, so there is no document to parse")
        })

    })

})
