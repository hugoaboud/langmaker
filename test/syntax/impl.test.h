#pragma once
#include "cst.h"
#include "syntax/impl.h"

#define PARSE_RULE(INPUT, FN, GUARD) \
    std::string input = INPUT; \
    const uint32_t n = input.size(); \
    uint32_t i = 0; \
    std::vector<CSTNode> children; \
    std::vector<CSTError> errors; \
    bool errors_below = false; \
    bool matched = false; \
    bool failed = false; \
    const uint32_t start = 0; \
    uint32_t fail_end = 0; \
    uint8_t ti = 0; \
    [[maybe_unused]] uint64_t seen = 0; \
    [[maybe_unused]] std::vector<CSTError> alternative_errors; \
    [[maybe_unused]] uint32_t alternative_end = 0; \
    syntax::Context ctx; \
    while (!failed && i < n) { \
        FN \
    } \
    GUARD \

_STX_RULE(rule0_fail, RULE,
    if (ti == 0) _STX_TERM_LITERAL(0, "abc", 3,
        _STX__AFTER_REQUIRED,
        _STX__ELSE_REQUIRED_FAIL()
    )
    else break;,
    if (ti <= 0) _STX__ERROR_REQUIRED("'abc'")
)

_STX_RULE(rule0_stop, RULE,
    if (ti == 0) _STX_TERM_LITERAL(0, "abc", 3,
        _STX__AFTER_REQUIRED,
        _STX__ELSE_REQUIRED_STOP("'abc'", "rule0_stop")
    )
    else break;,
    if (ti <= 0) _STX__ERROR_REQUIRED("'abc'")
)

_STX_RULE(rule0_continue, RULE,
    if (ti == 0) _STX_TERM_LITERAL(0, "abc", 3,
        _STX__AFTER_REQUIRED,
        _STX__ELSE_REQUIRED_CONTINUE("term")
    )
    else break;,
    if (ti <= 0) _STX__ERROR_REQUIRED("'abc'")
)

qb_suite(test_syntax_impl, "syntax > implementation", {

    qb_describe("Check Literal", {
    
        qb_test("check_literal('test','test') == true", {
            bool match = syntax::check_literal("test", 4, 0, "test");
            qb_assert(match == true)
        })

        qb_test("check_literal('test','te') == true", {
            bool match = syntax::check_literal("test", 4, 0, "te");
            qb_assert(match == true)
        })

        qb_test("check_literal('te','test') == false", {
            bool match = syntax::check_literal("te", 2, 0, "test");
            qb_assert(match == false)
        })

        qb_test("check_literal('abc test def','test') == false", {
            bool match = syntax::check_literal("abc test def", 12, 0, "test");
            qb_assert(match == false)
        })

        qb_test("check_literal('abc test def','test') == true", {
            bool match = syntax::check_literal("abc test def", 12, 4, "test");
            qb_assert(match == true)
        })
        
    })

    qb_describe("Parse Literal", {
    
        qb_test("'test' <-> 'test'", {
            PARSE_RULE(
                "test",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_REQUIRED,
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 4)
            // qb_assert(children[0].text == "test")
        })
    
        qb_test("'te' <-> 'test'", {
            PARSE_RULE(
                "te",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_REQUIRED,
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 1)
            qb_assert(errors[0].code == err::Code::CST_REQUIRED_TERM)
            qb_assert(errors[0].pos == 0)
        })
    })

    qb_describe("Parse CharMap", {
    
        qb_test("'x' <-> [abc]", {
            PARSE_RULE(
                "x",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_REQUIRED,
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("[abc]")
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 1)
            qb_assert(errors[0].code == err::Code::CST_REQUIRED_TERM)
            qb_assert(errors[0].pos == 0)
        })

        qb_test("'a' <-> [abc]", {
            PARSE_RULE(
                "a",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_REQUIRED,
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("[abc]")
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
        })
    
        qb_test("'aaa' <-> [abc]", {
            PARSE_RULE(
                "aaa",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_REQUIRED,
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("[abc]")
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
        })
    
    })

    qb_describe("Parse Rule", {
    
        qb_test("'a' <-> rule0_fail", {
            syntax::Context ctx;
            auto out = parse_rule0_fail("a", 1, 0, 0, ctx);
            qb_assert(out == nullptr)
        })

        qb_test("'a' <-> rule0_stop", {
            syntax::Context ctx;
            auto out = parse_rule0_stop("a", 1, 0, 0, ctx);
            qb_assert(out != nullptr)
            qb_assert(out->children.size() == 0)
            qb_assert(out->errors.size() == 1)
            delete out;
        })

        qb_test("'a' <-> rule0_continue", {
            syntax::Context ctx;
            auto out = parse_rule0_continue("a", 1, 0, 0, ctx);
            qb_assert(out != nullptr)
            qb_assert(out->children.size() == 0)
            qb_assert(out->errors.size() == 1)
            delete out;
        })

        qb_test("'abc' <-> rule0", {
            PARSE_RULE(
                "abc",
                if (ti == 0) _STX_TERM_RULE(rule0_continue, 0,
                    ,
                    _STX__AFTER_REQUIRED,
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("rule0")
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
        })
        
        qb_test("'a' <-> rule0 (continue)", {
            PARSE_RULE(
                "a",
                if (ti == 0) _STX_TERM_RULE(rule0_continue, 0,
                    ,
                    _STX__AFTER_REQUIRED,
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("rule0")
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 1)
            qb_assert(errors[0].code == err::Code::CST_REQUIRED_TERM)
            qb_assert(errors[0].pos == 0)
        })

    })

    qb_describe("Modifiers (Literal)", {
    
        qb_test("'test' <-> 'test'?", {
            PARSE_RULE(
                "test",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_OPTIONAL,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 4)
            // qb_assert(children[0].text == "test")
        })
    
        qb_test("'te' <-> 'test'?", {
            PARSE_RULE(
                "te",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_OPTIONAL,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 0)
        })
    
        qb_test("'testtest' <-> 'test'?", {
            PARSE_RULE(
                "testtest",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_OPTIONAL,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 4)
            // qb_assert(children[0].text == "test")
        })

        qb_test("'test' <-> 'test'*", {
            PARSE_RULE(
                "test",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_ZERO_OR_N_CONTINUE,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 4)
            // qb_assert(children[0].text == "test")
        })
    
        qb_test("'te' <-> 'test'*", {
            PARSE_RULE(
                "te",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_ZERO_OR_N_CONTINUE,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 0)
        })

        qb_test("'testtest' <-> 'test'*", {
            PARSE_RULE(
                "testtest",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_ZERO_OR_N_CONTINUE,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 2)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 4)
            // qb_assert(children[0].text == "test")
            qb_assert(children[1].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[1].term == 0)
            qb_assert(children[1].start == 4)
            qb_assert(children[1].end == 8)
            // qb_assert(children[1].text == "test")
        })

        qb_test("'test' <-> 'test'+", {
            PARSE_RULE(
                "test",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_ONE_OR_N(0),
                    _STX__ELSE_MANY(0)
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 4)
            // qb_assert(children[0].text == "test")
        })

        qb_test("'te' <-> 'test'+", {
            PARSE_RULE(
                "te",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_ONE_OR_N(0),
                    _STX__ELSE_MANY(0)
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 1)
            qb_assert(errors[0].code == err::Code::CST_REQUIRED_TERM)
            qb_assert(errors[0].pos == 0)
        })

        qb_test("'testtest' <-> 'test'+", {
            PARSE_RULE(
                "testtest",
                if (ti == 0) _STX_TERM_LITERAL(0, "test", 4,
                    _STX__AFTER_ONE_OR_N(0),
                    _STX__ELSE_MANY(0)
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 2)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 4)
            // qb_assert(children[0].text == "test")
            qb_assert(children[1].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[1].term == 0)
            qb_assert(children[1].start == 4)
            qb_assert(children[1].end == 8)
            // qb_assert(children[1].text == "test")
        })
        
    })

    qb_describe("Modifiers (CharMap)", {
    
        qb_test("'x' <-> [abc]?", {
            PARSE_RULE(
                "x",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_OPTIONAL,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 0)
        })

        qb_test("'a' <-> [abc]?", {
            PARSE_RULE(
                "a",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_OPTIONAL,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
        })
    
        qb_test("'aaa' <-> [abc]?", {
            PARSE_RULE(
                "aaa",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_OPTIONAL,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
        })
    
        qb_test("'x' <-> [abc]*", {
            PARSE_RULE(
                "x",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_ZERO_OR_N_CONTINUE,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 0)
        })
    
        qb_test("'a' <-> [abc]*", {
            PARSE_RULE(
                "a",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_ZERO_OR_N_CONTINUE,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
        })
    
        qb_test("'aaa' <-> [abc]*", {
            PARSE_RULE(
                "aaa",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_ZERO_OR_N_CONTINUE,
                    _STX__ELSE_OPTIONAL()
                )
                else break;,
            )
            qb_assert(children.size() == 3)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
            qb_assert(children[1].term == 0)
            qb_assert(children[1].start == 1)
            qb_assert(children[1].end == 2)
            // qb_assert(children[1].text == "a")
            qb_assert(children[2].term == 0)
            qb_assert(children[2].start == 2)
            qb_assert(children[2].end == 3)
            // qb_assert(children[2].text == "a")
        })
    
        qb_test("'x' <-> [abc]+", {
            PARSE_RULE(
                "x",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_ONE_OR_N(0),
                    _STX__ELSE_MANY(0)
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 0)
            qb_assert(errors.size() == 1)
            qb_assert(errors[0].code == err::Code::CST_REQUIRED_TERM)
            qb_assert(errors[0].pos == 0)
        })
    
        qb_test("'a' <-> [abc]+", {
            PARSE_RULE(
                "a",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_ONE_OR_N(0),
                    _STX__ELSE_MANY(0)
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 1)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].kind == CSTNode::Kind::LITERAL)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
        })
    
        qb_test("'aaa' <-> [abc]+", {
            PARSE_RULE(
                "aaa",
                if (ti == 0) _STX_TERM_CHARMAP(0,
                    ch == 'a' || ch == 'b' || ch == 'c', 
                    _STX__AFTER_ONE_OR_N(0),
                    _STX__ELSE_MANY(0)
                    _STX__ELSE_REQUIRED_CONTINUE("term")
                )
                else break;,
                if (ti <= 0) _STX__ERROR_REQUIRED("'test'")
            )
            qb_assert(children.size() == 3)
            qb_assert(errors.size() == 0)
            qb_assert(children[0].term == 0)
            qb_assert(children[0].start == 0)
            qb_assert(children[0].end == 1)
            // qb_assert(children[0].text == "a")
            qb_assert(children[1].term == 0)
            qb_assert(children[1].start == 1)
            qb_assert(children[1].end == 2)
            // qb_assert(children[1].text == "a")
            qb_assert(children[2].term == 0)
            qb_assert(children[2].start == 2)
            qb_assert(children[2].end == 3)
            // qb_assert(children[2].text == "a")
        })
   
    })
})