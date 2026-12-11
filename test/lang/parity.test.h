#pragma once

#include <fstream>
#include <sstream>
#include <string>

#include "test.h"

#include "cfgt.h"
#include "gsf.h"
#include "lspec.h"
#include "lss.h"
#include "peg.h"

using namespace langmaker;

/*
    Lang : Parity

    A grammar is read by the code the bundler wrote for it, and by the terms of it: a rule of
    a grammar written as code is read by the function of the rule, and a grammar compiled at
    run time is read by the terms of the rules. The two readings of a text say the same of it,
    which is what these cases say: the tree of a document and what could not be read of it are
    the same, whether the code of the language or the terms of it read the text.

    Every language of the project is a case of its own, and so is every document of it: what a
    parser says of a text is a tree, and a tree is compared as the json of it.
*/

namespace lang_parity_test {

    /** The text of a file, or nothing when it cannot be read. */
    inline std::string read(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) return "";

        std::ostringstream text;
        text << file.rdbuf();
        return text.str();
    }

    /** What a parser said of a text, as one string: the tree of it, and what it could not
        read of the text. */
    template <typename Result>
    std::string said(const Result& read, const std::string& text) {
        std::string out = read.ok ? "ok" : "not ok";
        out += "\n";
        if (read.cst != nullptr) out += read.cst->to_json(text);
        for (const auto& one : read.errors) out += "\n" + one.to_json();
        return out;
    }

    /** What a parser of a language says of a text, and what the terms of it say. */
    typedef const syntax::res_t (*Parse)(std::string, syntax::Context);

    /** The case of a document of a language, read by the code of it and by its terms. */
    inline void parity(const std::string& path, const Parse parse, const Parse interpret) {
        const std::string text = read(path);

        qb_test("the code and the terms of the language read " << path, {
            qb_assert(!text.empty());

            const syntax::res_t codes = parse(text, {});
            const syntax::res_t terms = interpret(text, {});

            const std::string one = said(codes, text);
            const std::string other = said(terms, text);
            qb_assert_or(one == other, {
                size_t at = 0;
                while (at < one.size() && at < other.size() && one[at] == other[at]) at++;
                std::cout << "    - at " << at << ": " << one.substr(at > 40 ? at - 40 : 0, 120) << std::endl;
                std::cout << "    - against: " << other.substr(at > 40 ? at - 40 : 0, 120) << std::endl;
            });

            delete codes.cst;
            delete terms.cst;
        })
    }
}

qb_suite(lang_parity, "lang > parity", {
    qb_describe("The peg of the languages", {
        lang_parity_test::parity("langs/peg/peg.lspec.md", peg::parse, peg::interpret);
        lang_parity_test::parity("langs/gsf/gsf.peg", peg::parse, peg::interpret);
        lang_parity_test::parity("langs/lss/lss.peg", peg::parse, peg::interpret);
        lang_parity_test::parity("langs/lspec/lspec.peg", peg::parse, peg::interpret);
    })

    qb_describe("The gsf of the languages", {
        lang_parity_test::parity("langs/gsf/gsf.gsf", gsf::parse, gsf::interpret);
        lang_parity_test::parity("langs/lss/lss.gsf", gsf::parse, gsf::interpret);
        lang_parity_test::parity("langs/cfgt/cfgt.gsf", gsf::parse, gsf::interpret);
    })

    qb_describe("The style sheets and the tests of the languages", {
        lang_parity_test::parity("langs/lss/lss.lss", lss::parse, lss::interpret);
        lang_parity_test::parity("langs/gsf/gsf.lss", lss::parse, lss::interpret);
        lang_parity_test::parity("langs/gsf/gsf.lspec.md", lspec::parse, lspec::interpret);
        lang_parity_test::parity("langs/peg/peg.lspec.md", lspec::parse, lspec::interpret);
        lang_parity_test::parity("langs/cfgt/cfgt.lspec.md", lspec::parse, lspec::interpret);
    })

    qb_describe("Texts which are not of the language", {
        // a text which is not read is read as far as it could be, which is a tree with what
        // the grammar wanted where it stopped: both readings of it say the same
        lang_parity_test::parity("langs/lss/lss.peg", lss::parse, lss::interpret);
        lang_parity_test::parity("langs/gsf/gsf.gsf", lspec::parse, lspec::interpret);
        lang_parity_test::parity("langs/lss/lss.lss", peg::parse, peg::interpret);
    })
})
