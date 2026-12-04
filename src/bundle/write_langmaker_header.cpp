/*
    Bundles the headers a generated parser is written against into one file.

    Every `#include "name"` of the root header is replaced by the contents of the header
    it names, and so are the includes of that header, and so on. The includes inside an
    `#ifdef RUNTIME_GRAMMAR` are kept as they are written: they are the ones a parser of
    a grammar in memory needs, which a generated parser does not have.

    The namespaces a generated parser has no use for are left out of the bundle: the
    errors of the grammar notation, and of the bundling itself, name things a generated
    parser never holds. A namespace is added to that list by naming it in REMOVED.

    usage: write_langmaker_header <root header> <include dir> <header out> <asset out>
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

/** The namespaces the bundle leaves out, by name. Add one here to leave it out. */
const char* const REMOVED[] = { "PEG", "Bundle" };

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

    /** Whether the line opens the guard of the includes a generated parser does without. */
    bool runtime_grammar(const std::string& line) {
        return line.find("#ifdef RUNTIME_GRAMMAR") != std::string::npos;
    }

    /** Whether the line opens any other conditional of the preprocessor. */
    bool conditional(const std::string& line) {
        return line.find("#ifdef") != std::string::npos
            || line.find("#ifndef") != std::string::npos
            || (line.find("#if") != std::string::npos && line.find("#endif") == std::string::npos);
    }

    /** A line without the blanks around it. */
    std::string trimmed(const std::string& line) {
        const size_t from = line.find_first_not_of(" \t");
        if (from == std::string::npos) return "";
        const size_t to = line.find_last_not_of(" \t");
        return line.substr(from, to - from + 1);
    }

    /** What the bundle does with a block of the preprocessor it is inside of. */
    struct Block {

        /** Whether the lines of the block are written: the ones after an `#else` are. */
        bool keeping = false;

        /** How deep the conditionals written inside the block go. */
        int depth = 0;
    };

    struct Bundler {

        /** The bundle as it is written: the includes of the standard library, once each,
            then the headers, under the namespace a parser is written in. */
        std::string text() const {
            std::string text = "";
            for (const auto& include : this->includes) text += include + "\n";
            text += "\nnamespace langmaker {\n\n";
            text += this->out;
            text += "\n}\n";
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

        Bundler(const std::string& root): root(root) {}

        /** Writes a header and the headers it includes. */
        bool add(const std::string& path) {
            for (const auto& it : this->writing) {
                if (it == path) {
                    std::cerr << "write_langmaker_header: " << path << " includes itself" << std::endl;
                    return false;
                }
            }
            for (const auto& it : this->written) {
                if (it == path) return true;
            }

            const std::string text = read(path);
            if (text.empty()) {
                std::cerr << "write_langmaker_header: cannot read " << path << std::endl;
                return false;
            }

            this->written.push_back(path);
            this->writing.push_back(path);

            if (!this->lines(text, path)) return false;

            this->writing.pop_back();
            return true;
        }

        /** Writes the lines of a header, bundling the includes of it that are not guarded. */
        bool lines(const std::string& text, const std::string& path) {
            std::istringstream stream(text);
            std::string line;

            /* How deep inside a namespace the bundle leaves out the reader is: -1 while the
               brace of it is still to come, 0 when it is not inside one. */
            int removed = 0;
            bool comment = false;

            /** The block of a parser of a grammar in memory the reader is inside of, if any. */
            std::vector<Block> blocks = {};

            while (std::getline(stream, line)) {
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

                // a block of a parser of a grammar in memory is not written, but for what
                // an `#else` of it holds
                if (!blocks.empty()) {
                    Block& block = blocks.back();
                    if (runtime_grammar(line) || conditional(line)) block.depth++;
                    else if (line.find("#endif") != std::string::npos) {
                        if (block.depth > 0) block.depth--;
                        else { blocks.pop_back(); continue; }
                    }
                    else if (line.find("#else") != std::string::npos && block.depth == 0) {
                        block.keeping = !block.keeping;
                        continue;
                    }
                    if (!block.keeping) continue;
                }
                else if (runtime_grammar(line)) {
                    blocks.push_back({});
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
                        std::cerr << "write_langmaker_header: " << path << " includes " << name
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
        std::cerr << "usage: write_langmaker_header <root header> <include dir> <header out> <asset out>" << std::endl;
        return 1;
    }

    Bundler bundler(argv[2]);
    if (!bundler.add(argv[1])) return 1;

    std::ofstream header(argv[3]);
    if (!header.is_open()) {
        std::cerr << "write_langmaker_header: cannot write " << argv[3] << std::endl;
        return 1;
    }
    const std::string text = LANGMAKER_BANNER + bundler.text();

    header << text;
    header.close();

    // the same text, as the asset a runtime function writes a parser header from
    const std::string delimiter = ")LANGMAKER\"";
    if (text.find(delimiter) != std::string::npos) {
        std::cerr << "write_langmaker_header: the bundled headers hold " << delimiter << std::endl;
        return 1;
    }

    std::ofstream asset(argv[4]);
    if (!asset.is_open()) {
        std::cerr << "write_langmaker_header: cannot write " << argv[4] << std::endl;
        return 1;
    }
    asset << "// Written by write_langmaker_header: do not edit.\n\n"
          << "#include \"bundle/lib.h\"\n\n"
          << "const char* const bundle::LANGMAKER_HEADER = R\"LANGMAKER(\n";
    asset << text;
    asset << ")LANGMAKER\";\n";
    asset.close();

    return 0;
}
