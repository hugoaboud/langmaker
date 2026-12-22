#pragma once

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

/*
    Cli : Commands

    A command is a header of this folder: what it is called, what it says of itself, and what
    it does with a language, which is one function of the words the command line gave it.

    Every command reads a language the same way, and writes the files of it the same way: the
    peg of a language is read with the parser of PEG, and the gsf of it, when it is given,
    with the parser of GSF, so a command which writes the parser of a language writes it out
    of the very tables the cli reads the language with at run time. The name of a language is
    the name of the file of its peg, and what a command writes is written beside it, unless
    the command line says where.

    A language is a peg, and a gsf when its ast is asked for: every command reads either one,
    so a language of syntax only is one command line away from a language with an ast.
*/

namespace langmaker::cli {

    /** What a command line says: the words of it, the flags, and what is wrong with it. */
    struct Args {
        std::vector<std::string> words = {};
        /** The folders which hold the custom features of an extension, which `-i, --impl` names. */
        std::vector<std::string> impl = {};
        std::string gsf = {};
        std::string output = {};
        bool embed = false;
        bool json = false;
        bool live = false;
        bool help = false;
        std::string error = {};
    };

    /** A command of the cli: what it is called, what it says of itself, and what it does.
        `words` is the least number of words the command reads, which is what says whether
        the second of them names the gsf of the language. */
    struct Command {
        const char* name;
        const char* usage;
        const char* about;
        size_t words;
        int (*run)(const Args& args);
    };

    /** Says what went wrong, and answers with the code the cli exits by. */
    inline int fail(const std::string& message) {
        std::cerr << "langmaker: " << message << std::endl;
        return 1;
    }

    /** Says what went wrong, and what the parser of a document said of it: the first errors
        are the ones worth reading, and a text which is not one repeats them by the hundred. */
    inline int fail(const std::string& message, const std::vector<std::string>& errors) {
        std::cerr << "langmaker: " << message << std::endl;

        const size_t shown = 10;
        size_t at = 0;
        for (const auto& one : errors) {
            if (at++ == shown) {
                std::cerr << "    and " << (errors.size() - shown) << " more" << std::endl;
                break;
            }
            std::cerr << "    " << one << std::endl;
        }
        return 1;
    }

    /** Says what went wrong, and what the parser of a document holds as the errors of it. */
    template <typename Errors>
    inline int fail(const std::string& message, const Errors& errors) {
        std::vector<std::string> lines = {};
        for (const auto& one : errors) lines.push_back(one.message());
        return fail(message, lines);
    }

    /** The text of a file, or nothing when it cannot be read. */
    inline std::string load(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return "";

        std::ostringstream text;
        text << file.rdbuf();
        return text.str();
    }

    /** Writes a file, and says whether it could: the folder of it is made as it goes. */
    inline bool save(const std::string& path, const std::string& text) {
        const std::filesystem::path folder = std::filesystem::path(path).parent_path();
        std::error_code none;
        if (!folder.empty()) std::filesystem::create_directories(folder, none);

        std::ofstream file(path, std::ios::binary);
        if (!file.is_open()) return false;

        file << text;
        return file.good();
    }

    /** The name of the language a peg writes: the name of the file of it, with no extension,
        which a header it is written as names its tables and its ast by. */
    inline std::string name_of(const std::string& peg_path) {
        return std::filesystem::path(peg_path).stem().string();
    }

    /** Whether the output a command line asks for names the file itself, and not the folder
        the files of a language are written into: a path of an extension names a file. */
    inline bool names_file(const std::string& output) {
        return !output.empty() && !std::filesystem::path(output).extension().empty();
    }

    /** The folder a command writes the files of a language into: the output of the command
        line when it asks for one, which is made as it goes, and the folder of the peg of the
        language otherwise. */
    inline std::string folder_of(const Args& args, const std::string& peg_path) {
        if (args.output.empty()) return std::filesystem::path(peg_path).parent_path().string();
        if (names_file(args.output)) return std::filesystem::path(args.output).parent_path().string();
        return args.output;
    }

    /** The path a command writes a file of a language at: the output when it names the file
        itself, and the file of that extension in the output folder otherwise. */
    inline std::string file_of(const Args& args, const std::string& peg_path, const std::string& extension) {
        if (names_file(args.output)) return args.output;

        const std::filesystem::path folder = folder_of(args, peg_path);
        return (folder / (name_of(peg_path) + extension)).string();
    }

    /** What reading a language said: the tables of it, and what went wrong when it could not
        be read. Nothing is written out: a language is read as the tables of it. */
    struct Read {
        std::unique_ptr<syntax::Compiled> syntax = nullptr;
        std::unique_ptr<semantics::Compiled> semantics = nullptr;
        std::string error = {};
        std::vector<std::string> errors = {};

        bool ok() const { return this->error.empty(); }
    };

    /** Reads the tables of a language: the syntax of its peg, and the semantics of its gsf
        when one is given. */
    inline Read read_language(const std::string& peg_path, const std::string& gsf_path) {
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
            return out;
        }

        const peg::Grammar* peg_ast = peg::build(*read_peg.cst, peg_text);

        // a node of an ast owns the nodes it holds, so a tree is deleted at its root
        out.syntax.reset(new syntax::Compiled(syntax::compile(*peg_ast, peg_text)));
        delete peg_ast;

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
            return out;
        }

        const gsf::Grammar* gsf_ast = gsf::build(*read_gsf.cst, gsf_text);

        // the ast of the gsf is read as the tables of it, which hold nothing of it
        out.semantics.reset(new semantics::Compiled(*gsf_ast, gsf_text));
        delete gsf_ast;

        return out;
    }

}
