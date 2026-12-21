#pragma once

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#ifndef RUNTIME_MODE
#define RUNTIME_MODE
#endif

#include "core/semantics/compiler.h"
#include "core/semantics/parser.h"
#include "cli/command.h"
#include "core/syntax/compiler.h"
#include "core/syntax/parser.h"
#include "lspec.h"

// the header of the cases of a suite: `test.h` is the one above this folder, as the one of
// this folder is this header itself
#include "../test.h"

/*
    Cli : the tests of a language, out of the lspec of it

    An lspec is a document of tests: a section of it names a part of a language, and a test
    of a section holds the code of a document of the language, and what reading it says.

    The code of a test is read with the tables of the language, the ones a runtime parser is
    built out of: a test writes no parser, so a language is tested as it is read. Those
    tables are compiled out of the text of a peg, and out of the text of a gsf when the
    language holds one, or they are the ones the caller holds already: the tables of the
    notation the project is written with are read by a test as they are.

    What a test expects of its code is the tag of it. A test tagged `syntax error` fails when
    its code is read, and one tagged `semantics error` fails when the ast of its code is
    built. A test with no tag expects both, and holds a document of the language.

    Every test of an lspec is a case of the suite, under the section it is written in.
*/

namespace langmaker::cli {

    /** The text of a file, or nothing when it cannot be read. */
    inline std::string text_of_file(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return "";

        std::ostringstream text;
        text << file.rdbuf();
        return text.str();
    }

    /**
        The tables the code of the tests of a lspec is read with: the ones of the language,
        which are owned when they were compiled out of the text of it, and read as they are
        when they were handed that way.
    */
    struct Language {

        std::unique_ptr<syntax::Compiled> own_syntax = nullptr;
        std::unique_ptr<semantics::Compiled> own_semantics = nullptr;

        syntax::Grammar syntax = {};
        const semantics::Grammar* semantics = nullptr;

        /** Whether a gsf was given for the language, which may not be one. */
        bool gsf_given = false;

        bool ok() const { return this->syntax.rule_count > 0; }
    };

    /** The tables of a language, as the text of its gsf is read. */
    inline void read_gsf(Language& language, const std::string& gsf_text) {
        language.gsf_given = true;

        const syntax::res_t read = gsf::parse(gsf_text);
        if (!read.ok || read.cst == nullptr) {
            delete read.cst;
            return;
        }

        const gsf::Grammar* ast = gsf::build(*read.cst, gsf_text);
        delete read.cst;

        // the ast of the gsf is read as the tables of it, which hold nothing of it
        language.own_semantics.reset(new semantics::Compiled(*ast, gsf_text));
        delete ast;

        language.semantics = &language.own_semantics->grammar;
    }

    /** The tables of a language, as the text of its peg, and of its gsf when one is given. */
    inline Language language_of(const std::string& peg_text, const std::string& gsf_text = "") {
        Language out = {};
        if (peg_text.empty()) return out;

        const syntax::res_t read = peg::parse(peg_text);
        if (!read.ok || read.cst == nullptr) {
            delete read.cst;
            return out;
        }

        const peg::Grammar* ast = peg::build(*read.cst, peg_text);
        delete read.cst;

        // a node of an ast owns the nodes it holds, so a tree is deleted at its root
        out.own_syntax.reset(new syntax::Compiled(syntax::compile(*ast, peg_text)));
        delete ast;

        if (!out.own_syntax->ok) {
            out.own_syntax.reset();
            return out;
        }

        out.syntax = out.own_syntax->grammar;
        if (!gsf_text.empty()) read_gsf(out, gsf_text);

        return out;
    }

    /** The tables of a language the caller holds, and those of the text of its gsf. */
    inline Language language_of(const syntax::Grammar& syntax, const std::string& gsf_text) {
        Language out = {};
        out.syntax = syntax;

        read_gsf(out, gsf_text);
        return out;
    }

    /** The tables of a language the caller holds, and the ones of its gsf, if it holds one. */
    inline Language language_of(const syntax::Grammar& syntax, const semantics::Grammar* semantics) {
        Language out = {};
        out.syntax = syntax;
        out.semantics = semantics;
        out.gsf_given = semantics != nullptr;

        return out;
    }

    /** The ast of a lspec, or nothing when the document is not one. */
    inline const lspec::Spec* spec_of(const std::string& input) {
        if (input.empty()) return nullptr;

        const syntax::res_t read = lspec::parse(input);
        if (!read.ok || read.cst == nullptr) {
            delete read.cst;
            return nullptr;
        }

        const lspec::Spec* out = lspec::build(*read.cst, input);
        delete read.cst;
        return out;
    }

    /** The text of a name of a lspec, which ends where the whitespace of its line begins. */
    inline std::string trimmed(const std::string& text) {
        const size_t end = text.find_last_not_of(" \t");
        return end == std::string::npos ? "" : text.substr(0, end + 1);
    }

    /** Says what a parser said of a document: the first errors are the ones to read. */
    template <typename Errors>
    void said(const Errors& errors) {
        for (size_t at = 0; at < errors.size() && at < 3; at++) std::cout << "    - " << errors[at].message() << std::endl;
    }

    /** The code a test of a lspec reads, which is the document it expects something of. */
    inline std::string code_of(const lspec::Test& test, const std::string& input) {
        return test.code == nullptr ? "" : test.code->text.text(input);
    }

    /** One test of a lspec, as a case of the suite: the code of it is read with the tables
        of the language, and the tag of it says what that reading must say. */
    inline void case_of(const lspec::Test& test, const std::string& input, const syntax::Grammar& syntax, const semantics::Grammar* semantics) {
        const std::string code = code_of(test, input);
        const std::string tag = test.tag.text(input);

        qb_test(trimmed(test.name.text(input)), {

            // the code of a test is a document of the language, as the syntax of it reads it
            const syntax::res_t read = syntax::parse(syntax, code);
            const std::unique_ptr<const CST::Node> cst(read.cst);

            if (tag == "syntax error") {
                qb_assert_or(read.ok == false, said(read.errors); std::cout << "    - a syntax error was expected, and the code of the test was read" << std::endl;)
                break;
            }

            qb_assert_or(read.ok, said(read.errors);)

            // a language with no gsf holds no ast, so its syntax is all a test may say of it
            if (semantics == nullptr) {
                qb_assert_or(tag != "semantics error", std::cout << "    - the language of the test holds no gsf, so no ast of it is built" << std::endl;)
                break;
            }

            // the ast of the code, as the semantics of the language builds it out of the cst
            const semantics::res_t built = semantics::parse(*semantics, *cst, code);
            const std::unique_ptr<const AST::Node> ast(built.ast);

            if (tag == "semantics error") {
                qb_assert_or(built.ok == false, said(built.errors); std::cout << "    - a semantics error was expected, and the ast of the code was built" << std::endl;)
                break;
            }

            qb_assert_or(built.ok, said(built.errors);)
        })
    }

    /** The cases of a section of a lspec, and of the sections it holds. */
    inline void cases_of(const lspec::Section& section, const std::string& input, const syntax::Grammar& syntax, const semantics::Grammar* semantics) {
        qb_describe(trimmed(section.name.text(input)), {
            // a line of a section is a test of it, or a section of its own, which the
            // variant of the ruleset says at run time
            for (const auto& one : section.entries) {
                if (const auto* held = std::get_if<lspec::Section*>(&one)) {
                    if (*held != nullptr) cases_of(**held, input, syntax, semantics);
                }
                else if (const auto* held = std::get_if<lspec::Test*>(&one)) {
                    if (*held != nullptr) case_of(**held, input, syntax, semantics);
                }
            }
        })
    }

    /** Runs the tests of a lspec with the tables of a language, and says what they say of it
        as the cases of the suite: every test of the lspec is one of them. */
    inline void test(const Language& language, const std::string& lspec_path) {
        // the ast of the lspec, read as the cli reads it
        const std::string input = text_of_file(lspec_path);
        const lspec::Spec* spec = spec_of(input);

        qb_describe("The tests of " + lspec_path, {

            // what is read of the lspec, and of the language of it, is a case of its own
            qb_test("the lspec and the language of it are read", {
                qb_assert_or(!input.empty(), std::cout << "    - cannot read " << lspec_path << std::endl;)
                qb_assert_or(spec != nullptr, std::cout << "    - " << lspec_path << " is not an lspec" << std::endl;)
                qb_assert_or(language.ok(), std::cout << "    - the peg of the language is not one" << std::endl;)
                qb_assert_or(language.gsf_given == false || language.semantics != nullptr, std::cout << "    - the gsf of the language is not one" << std::endl;)
            })

            // every section of a lspec holds the tests of a part of the language
            if (spec != nullptr && spec->root != nullptr && language.ok())
                cases_of(*spec->root, input, language.syntax, language.semantics);
        })

        // a node of an ast owns the nodes it holds, so a tree is deleted at its root
        delete spec;
    }

    /** The tests of a lspec, read with the tables the text of a peg is compiled into. */
    inline void test(const std::string& peg_text, const std::string& lspec_path) {
        test(language_of(peg_text), lspec_path);
    }

    /** The tests of a lspec, read with the tables of a language the caller holds. */
    inline void test(const syntax::Grammar& syntax, const std::string& lspec_path) {
        test(language_of(syntax, nullptr), lspec_path);
    }

    /** The tests of a lspec, read with the tables the text of a peg and of a gsf are read into. */
    inline void test(const std::string& peg_text, const std::string& gsf_text, const std::string& lspec_path) {
        test(language_of(peg_text, gsf_text), lspec_path);
    }

    /** The tests of a lspec, read with the tables of a language the caller holds, and those
        the text of its gsf is read into. */
    inline void test(const syntax::Grammar& syntax, const std::string& gsf_text, const std::string& lspec_path) {
        test(language_of(syntax, gsf_text), lspec_path);
    }

    /** The tests of a lspec, read with the tables of a language the caller holds whole. */
    inline void test(const syntax::Grammar& syntax, const semantics::Grammar& semantics, const std::string& lspec_path) {
        test(language_of(syntax, &semantics), lspec_path);
    }

    // The command

    /** `langmaker test <peg> [gsf] <lspec>`: the tests of an lspec, run with the tables of a
        language, and said as the cases of the suite of it. */
    int run_test(const Args& args);

    /** What the cli says of the command. */
    inline const Command test_command = {
        "test",
        "langmaker test <lang.peg> [lang.gsf] <lang.lspec>",
        "Run the tests of an lspec with the tables of a language.\n"
        "        Every test of the lspec is a case of the suite, and a language with no gsf\n"
        "        is tested by its syntax only.",
        2,
        run_test
    };
}
