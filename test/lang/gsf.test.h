#pragma once

#include "cli/test.h"
#include "test.h"

using namespace langmaker;

qb_suite(lang_gsf, "lang > gsf", {
    cli::test(
        gsf::GRAMMAR,
        cli::text_of_file("langs/gsf/gsf.gsf"),
        "langs/gsf/gsf.lspec.md"
    );

    qb_describe("The errors of a document", {

        qb_test("a document which is one character wrong is one error, where it is", {
            // one character which says nothing: the `:` which ends the name of the rule
            const std::string text = "Grammar\n  name = text_of()\n";

            const syntax::res_t read = gsf::parse(text);
            qb_assert(read.ok == false)
            // the error is the one character, and not the rule, the props and the document
            // around it: a reader is told one thing about one place
            qb_assert(read.errors.size() == 1)
            qb_assert(read.errors.front().code == err::CST::UNEXPECTED_TEXT)
            qb_assert(read.errors.front().start == 7)
            qb_assert(read.errors.front().end == 8)
            qb_assert(read.errors.front().message() == "Unexpected text, ':' is required")
            delete read.cst;
        })

        qb_test("a document which stops inside a prop is one error where it stopped", {
            const std::string text = "Grammar:\n  name = text_of()\nRule:\n  name = text_of\n";

            const syntax::res_t read = gsf::parse(text);
            qb_assert(read.ok == false)
            qb_assert(read.errors.size() == 1)
            qb_assert(read.errors.front().start == 50)
            qb_assert(read.errors.front().message() == "Unexpected text, '(' is required")
            delete read.cst;
        })

        qb_test("a document which is read is no error at all", {
            const syntax::res_t read = gsf::parse("Grammar:\n  name = text_of()\n");
            qb_assert(read.ok == true)
            qb_assert(read.errors.size() == 0)
            delete read.cst;
        })
    })
})
