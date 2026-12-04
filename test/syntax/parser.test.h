#pragma once
#include "../lib/test.h"
#include "syntax/parser.h"

qb_suite(syntax_parser, "syntax > parser", {

    qb_describe("Simple grammar", {

        qb_test("grammar <- 'a', with 'a'", {
            auto peg_res = PEG::parse("grammar <- 'a'");
            qb_assert(peg_res.ok == true);
            auto res = syntax::parse(*peg_res.grammar, "a");
            qb_assert(res.cst->kind == CST::Node::GRAMMAR);
            qb_assert(res.cst->children.size() == 1);
            qb_assert(res.cst->children[0].kind == CST::Node::LITERAL);
            qb_assert(res.cst->children[0].text("a") == "a");
            
            delete peg_res.grammar;
            delete res.cst;
        })

    })

})
