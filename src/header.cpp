/*
    Writes the assets a generated parser is written against: the headers of it, bundled
    into one file, and the same text as the asset a runtime function writes a parser from.

    Every `#include "name"` of the root header is replaced by the contents of the header
    it names, and so are the includes of that header, and so on. Every include is bundled,
    the ones a parser of a grammar in memory needs as well: the `#ifdef RUNTIME_MODE`
    blocks of the headers are kept, so a parser which reads a grammar at run time is had by
    defining RUNTIME_MODE before the header.

    The asset a language header is written with is the same text without the blocks of
    RUNTIME_MODE: a generated parser is written to be embedded, which is the opposite of
    reading a grammar at run time.

    The namespaces a generated parser has no use for are left out of the bundle: the errors
    of the bundling itself name things a generated parser never holds. A namespace is added
    to that list by naming it in REMOVED.

    A header the bundle does not hold is one which is written beside it, such as the parser
    of a notation, which is written by the bundle itself: the include of it is kept, and the
    folders it is written in are the ones the command line names after the include directory.

    usage: amalgamate_header <root header> <include dir> <header out> <asset out> [<external dir>...]
*/

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

/** What the bundle says of itself, before the headers it is made of. */
const char* const LANGMAKER_BANNER = R"(/**

    Langmaker
    A single-header C++ tool for building language parsers from meta-grammars.

    Author: Hugo Aboud
    License: MIT

    - Syntax is declared with PEG, parser is heavily based on https://arxiv.org/html/2601.05012v1
    - Semantics is declared with GSF, custom parser

**/

)";

/**
    The headers the bundle writes before the rest, once each, by name. Add one here to
    write it first: the errors of the notation are the base of every other header.
*/
const char* const FIRST[] = { "errors.h" };

/**
    The namespaces the bundle leaves out, by name. Add one here to leave it out.

    The errors of the grammar notation stay: the last of the headers, which a parser of a
    grammar in memory reads, holds the errors of the notation it reports.
*/
const char* const REMOVED[] = { "Bundle" };

/** The folders of the headers the bundle names but does not hold. */
std::vector<std::string> external = {};

namespace {

    typedef std::vector<std::string> Guard;

    /** Whether a line opens a namespace the bundle leaves out. */
    bool removed_namespace(const std::string& line) {
        const std::string opens = "namespace ";
        const size_t at = line.find("namespace ");
        if (at == std::string::npos) return false;

        for (const char* held : REMOVED) {
            const size_t from = at + opens.size();
            const size_t size = std::strlen(held);
            if (line.compare(from, size, held) != 0) continue;
            // the name must be the whole of it: `namespace PEG {`, not `namespace PEGGY {`
            const size_t after = from + size;
            const size_t rest = line.find_first_not_of(" \t", after);
            if (rest == std::string::npos || line[rest] == '{') return true;
        }
        return false;
    }

    /** How the braces of a line change the depth: the ones written in a string, a char or a
        comment do not, which is why this is not a count of characters. */
    int depth_of(const std::string& line, bool& comment) {
        int depth = 0;

        for (size_t i = 0; i < line.size(); i++) {
            const char ch = line[i];

            if (comment) {
                if (ch == '*' && i + 1 < line.size() && line[i + 1] == '/') { comment = false; i++; }
                continue;
            }
            if (ch == '/' && i + 1 < line.size()) {
                if (line[i + 1] == '/') break;
                if (line[i + 1] == '*') { comment = true; i++; continue; }
            }
            if (ch == '"' || ch == '\'') {
                const char quote = ch;
                for (i++; i < line.size(); i++) {
                    if (line[i] == '\\') { i++; continue; }
                    if (line[i] == quote) break;
                }
                continue;
            }
            if (ch == '{') depth++;
            if (ch == '}') depth--;
        }

        return depth;
    }

    /** The text of a file, as it is written, or nothing when it cannot be read. */
    std::string read(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) return "";
        std::ostringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    /** The path of the header an include names, looked for beside the including file and
        then under the include directory of the project. */
    std::string resolve(const std::string& from, const std::string& name, const std::string& root) {
        const std::filesystem::path beside = std::filesystem::path(from).parent_path() / name;
        if (std::filesystem::exists(beside)) return beside.string();

        const std::filesystem::path under = std::filesystem::path(root) / name;
        if (std::filesystem::exists(under)) return under.string();

        return "";
    }

    /** Whether an include names a header which is written beside the bundle, and not by it. */
    bool held_elsewhere(const std::string& name) {
        for (const auto& folder : external) {
            if (std::filesystem::exists(std::filesystem::path(folder) / name)) return true;
        }
        return false;
    }

    /** The name an include writes a header with, and the line it is written on. */
    bool included(const std::string& line, std::string& name) {
        const size_t start = line.find('"');
        if (start == std::string::npos) return false;
        const size_t end = line.find('"', start + 1);
        if (end == std::string::npos) return false;
        name = line.substr(start + 1, end - start - 1);
        return true;
    }

    /** Whether the line writes an include of the C++ library, which the bundle keeps. */
    bool system_include(const std::string& line) {
        return line.find("#include <") != std::string::npos;
    }

    /** A line without the blanks around it. */
    std::string trimmed(const std::string& line) {
        const size_t from = line.find_first_not_of(" \t");
        if (from == std::string::npos) return "";
        const size_t to = line.find_last_not_of(" \t");
        return line.substr(from, to - from + 1);
    }


    struct Bundler {

        /** The bundle as it is written: the includes of the standard library, once each,
            then the headers, each in the namespace it declares. */
        std::string text() const {
            std::string text = "";
            for (const auto& include : this->includes) text += include + "\n";
            text += "\n";
            text += this->out;
            return text;
        }

        const std::string root;
        std::string out;

        /** The headers already written, as a bundle writes each of them once. */
        std::vector<std::string> written = {};

        /** The headers of the standard library, which the bundle writes first. */
        std::vector<std::string> includes = {};

        /** The headers being written, which a header may not include again. */
        Guard writing = {};

        /** Whether the blocks of RUNTIME_MODE are kept: the asset of a header is embedded,
            which is the opposite of reading a grammar at run time. */
        const bool runtime;

        Bundler(const std::string& root, const bool runtime = true): root(root), runtime(runtime) {}

        /** Writes a header and the headers it includes. */
        bool add(const std::string& path) {
            for (const auto& it : this->writing) {
                if (it == path) {
                    std::cerr << "amalgamate_header: " << path << " includes itself" << std::endl;
                    return false;
                }
            }
            for (const auto& it : this->written) {
                if (it == path) return true;
            }

            const std::string text = read(path);
            if (text.empty()) {
                std::cerr << "amalgamate_header: cannot read " << path << std::endl;
                return false;
            }

            this->written.push_back(path);
            this->writing.push_back(path);

            if (!this->lines(text, path)) return false;
            this->out += "\n";

            this->writing.pop_back();
            return true;
        }

        /** Writes the lines of a header, bundling every include of it where it stands. */
        bool lines(const std::string& text, const std::string& path) {
            std::istringstream stream(text);
            std::string line;

            /* How deep inside a namespace the bundle leaves out the reader is: -1 while the
               brace of it is still to come, 0 when it is not inside one. */
            int removed = 0;
            bool comment = false;

            /** The conditionals being read, and how many of them are of RUNTIME_MODE. */
            std::vector<bool> conditions = {};
            uint32_t guarded = 0;

            while (std::getline(stream, line)) {
                const std::string held = trimmed(line);
                const bool opening = held.rfind("#if", 0) == 0;
                const bool closing = held.rfind("#endif", 0) == 0;

                // an embedded bundle holds no block of the mode it is not in
                if (opening) {
                    const bool mode = held.find("RUNTIME_MODE") != std::string::npos;
                    conditions.push_back(mode);
                    if (mode) guarded++;
                    if (!this->runtime && guarded > 0) continue;
                }
                else if (closing) {
                    const bool mode = !conditions.empty() && conditions.back();
                    if (!conditions.empty()) conditions.pop_back();
                    if (mode) guarded--;
                    if (!this->runtime && (mode || guarded > 0)) continue;
                }
                else if (!this->runtime && guarded > 0) continue;

                if (removed > 0 || removed == -1) {
                    const int depth = depth_of(line, comment);
                    if (removed == -1) {
                        if (depth > 0) removed = depth;
                    }
                    else removed += depth;
                    continue;
                }

                if (removed_namespace(line)) {
                    removed = depth_of(line, comment);
                    if (removed <= 0) removed = -1;
                    continue;
                }

                const bool pragma = line.find("#pragma once") != std::string::npos;
                const bool include = line.find("#include") != std::string::npos;
                std::string name;

                // a header of the standard library is written at the top of the bundle
                if (system_include(line)) {
                    bool held = false;
                    const std::string held_line = trimmed(line);
                    for (const auto& one : this->includes) held = held || one == held_line;
                    if (!held) this->includes.push_back(held_line);
                    continue;
                }

                if (!pragma && include && included(line, name)) {
                    const std::string found = resolve(path, name, this->root);
                    if (found.empty()) {
                        // a header which is written beside the bundle is kept as it is
                        // written: a parser of a notation reads the core it is bundled with
                        if (held_elsewhere(name)) {
                            this->out += line + "\n";
                            continue;
                        }
                        std::cerr << "amalgamate_header: " << path << " includes " << name
                                  << ", which is nowhere to be found" << std::endl;
                        return false;
                    }
                    if (!this->add(found)) return false;
                    continue;
                }

                if (!pragma) this->out += line + "\n";
            }

            return true;
        }
    };
}

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "usage: amalgamate_header <root header> <include dir> <header out> <asset out> [<external dir>...]" << std::endl;
        return 1;
    }

    // where the headers the bundle names but does not hold are written
    for (int at = 5; at < argc; at++) external.push_back(argv[at]);

    // the header of a build holds the parsers of the syntax and of the semantics of a
    // grammar, and the compilers of both, which a program in runtime mode reads one with
    Bundler held(argv[2], true);

    // the asset of it is embedded in the header of a language, which is never a program
    // reading a grammar: it holds no block of RUNTIME_MODE
    Bundler embedded(argv[2], false);

    for (const char* first : FIRST) {
        const std::string found = resolve(argv[1], first, argv[2]);
        if (found.empty()) {
            std::cerr << "amalgamate_header: " << first << " is nowhere to be found" << std::endl;
            return 1;
        }
        if (!held.add(found)) return 1;
        if (!embedded.add(found)) return 1;
    }
    if (!held.add(argv[1])) return 1;
    if (!embedded.add(argv[1])) return 1;

    // a bundle is read once, however many headers of a language read the core of it
    const std::string banner = LANGMAKER_BANNER + std::string("#pragma once\n\n");

    const std::string text = banner + held.text();
    const std::string asset_text = banner + std::string("#define RUNTIME_MODE\n") + embedded.text();

    std::ofstream header(argv[3]);
    if (!header.is_open()) {
        std::cerr << "amalgamate_header: cannot write " << argv[3] << std::endl;
        return 1;
    }
    header << text;
    header.close();

    // the same text, as the asset a language header is written from
    const std::string delimiter = ")LANGMAKER\"";
    if (asset_text.find(delimiter) != std::string::npos) {
        std::cerr << "amalgamate_header: the bundled headers hold " << delimiter << std::endl;
        return 1;
    }

    std::ofstream asset(argv[4]);
    if (!asset.is_open()) {
        std::cerr << "amalgamate_header: cannot write " << argv[4] << std::endl;
        return 1;
    }
    asset << "// Written by amalgamate_header: do not edit.\n\n"
          << "#include \"core/bundler.h\"\n\n";
    // what a language header embeds in place of the core it includes
    asset << "const char* const LANGMAKER_HEADER = R\"LANGMAKER(\n";
    asset << text;
    asset << ")LANGMAKER\";\n";
    // and the same text as the asset a parser written at run time is bundled from
    asset << "\nconst char* const LANGMAKER_ASSET = R\"LANGMAKER(\n";
    asset << asset_text;
    asset << ")LANGMAKER\";\n";
    asset.close();

    return 0;
}
