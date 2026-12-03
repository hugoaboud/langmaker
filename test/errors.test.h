#pragma once
#include <string>
#include "errors.h"
#include "diag.h"

/*
    Every error of every parser is declared in `include/errors.h`: a code, its
    name, and the template of its message with the refs it interpolates.
*/

qb_suite(test_errors, "errors", {

    qb_describe("Codes", {

        qb_test("every code has a name and a template", {
            for (uint16_t i = 0; i < (uint16_t) err::Code::COUNT; i++) {
                const auto code = (err::Code) i;
                qb_assert(err::name(code)[0] != '\0')
                qb_assert(err::def(code).tmpl != nullptr)
            }
        })

        qb_test("the table and the codes agree", {
            qb_assert(std::string(err::name(err::Code::OK)) == "OK")
            qb_assert(std::string(err::name(err::Code::CST_REQUIRED_TERM)) == "CST_REQUIRED_TERM")
            qb_assert(std::string(err::name(err::Code::LSS_MISSING_TYPE)) == "LSS_MISSING_TYPE")
            qb_assert(std::string(err::name(err::Code::LMNFT_NO_LANGUAGE)) == "LMNFT_NO_LANGUAGE")
        })

        qb_test("a message interpolates the refs of its code", {
            qb_assert(err::ref_count(err::Code::LMNFT_NO_LANGUAGE) == 0)
            qb_assert(err::ref_count(err::Code::LSS_MISSING_TYPE) == 2)
        })
    })

    qb_describe("Messages", {

        qb_test("no ref", {
            qb_assert(err::format(err::Code::LMNFT_NO_LANGUAGE) == "The manifest declares no language")
            qb_assert(err::format(err::Code::AST_REQUIRED_PROPS, { "Config" }) == "Config: required props did not resolve")
        })

        qb_test("one ref", {
            qb_assert(err::format(err::Code::CST_REQUIRED_TERM, { "eol" }) == "eol is required")
            qb_assert(err::format(err::Code::GSF_INVALID_CST_RULE, { "cat" }) == "Invalid CST rule 'cat'")
            qb_assert(err::format(err::Code::CST_PARSING_STOPPED, { "GSF" }) == "Parsing stopped here, the GSF is incomplete")
        })

        qb_test("two refs", {
            qb_assert(err::format(err::Code::LSS_MISSING_TYPE, { "cat", "semantics cat: bad" }) == "Missing LSS type '#cat' referenced by 'semantics cat: bad'")
            qb_assert(err::format(err::Code::AST_MISSING_PROP, { "Config", "raw" }) == "Config.raw: no match")
        })

        qb_test("a ref the error did not carry is left empty", {
            qb_assert(err::format(err::Code::LSS_MISSING_TYPE, { "cat" }) == "Missing LSS type '#cat' referenced by ''")
            qb_assert(err::format(err::Code::LSS_MISSING_TYPE) == "Missing LSS type '#' referenced by ''")
        })
    })

    qb_describe("Reported errors", {

        qb_test("a cst error carries its code and position", {
            const auto error = diag::cst_error(err::Code::CST_REQUIRED_TERM, 12, { "eol" });
            qb_assert(error.kind == diag::Error::Kind::CST)
            qb_assert(error.code_str() == std::string("CST_REQUIRED_TERM"))
            qb_assert(error.pos == 12)
            qb_assert(error.message() == "eol is required")
            qb_assert(error.located())
        })

        qb_test("an ast error carries no position", {
            const auto error = diag::ast_error(err::Code::GSF_NO_ROOT_RULE);
            qb_assert(error.kind == diag::Error::Kind::AST)
            qb_assert(!error.located())
            qb_assert(error.message() == "Missing root rule, mark one with [brackets]")
        })
    })

    qb_describe("Locations", {

        // a column is what an editor shows a position as: a character written as a
        // surrogate pair is two of them, whatever its bytes are
        qb_test("a column counts the code units an editor counts", {
            qb_assert(diag::locate("abc", 0).column == 1)
            qb_assert(diag::locate("abc", 2).column == 3)
            qb_assert(diag::locate("abc", 3).column == 4)
            qb_assert(diag::locate("λ∀c", 2).column == 2)
            qb_assert(diag::locate("𝐏𝐓c", 8).column == 5)
        })

        qb_test("a line ends where the text does", {
            const auto loc = diag::locate("a\n𝐏\nc", 6);
            qb_assert(loc.line == 2)
            qb_assert(loc.column == 3)
        })
    })
});
