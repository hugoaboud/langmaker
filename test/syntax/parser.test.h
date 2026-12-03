#pragma once
#include "syntax/parser.h"

#define ASSERT_RULES(RULES...) { \
    std::string rules[] = {RULES}; \
    qb_assert(res.schema->size() == sizeof(rules)/sizeof(std::string)) \
    for (const auto& rule : rules) { \
        qb_assert(res.schema->contains(rule)) \
        qb_assert(res.schema->at(rule).name == rule) \
    } \
}

qb_suite(test_syntax_parser, "syntax > parser", {

    qb_describe("Comment", {

        qb_test("a comment runs to the end of its line", {
            auto res = syntax::parse("// comment\ngrammar ::= 'a'\n");
            qb_assert(res.code == err::Code::OK);
            qb_assert(res.schema->size() == 1);
            qb_assert(res.schema->begin()->first == "grammar");
            delete res.schema;
        })

        qb_test("a comment after a rule", {
            auto res = syntax::parse("grammar ::= 'a' // trailing\n");
            qb_assert(res.code == err::Code::OK);
            qb_assert(res.schema->size() == 1);
            delete res.schema;
        })

        qb_test("  // indented comment", {
            auto res = syntax::parse("  // indented\ngrammar ::= 'a'\n");
            qb_assert(res.code == err::Code::OK);
            qb_assert(res.schema->size() == 1);
            delete res.schema;
        })

        qb_test("a lone slash is not a comment", {
            auto res = syntax::parse("grammar ::= '/' '/' 'x'\n");
            qb_assert(res.code == err::Code::OK);
            delete res.schema;
        })

        qb_test("a block comment is not a comment any more", {
            auto res = syntax::parse("/* comment */\n");
            qb_assert(res.code != err::Code::OK);
            delete res.schema;
        })
    })

    qb_describe("Rule", {
    
        qb_test("[UNEXPECTED_EOF] rule", {
            auto res = syntax::parse("rule");
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOF);
            delete res.schema;
        })
    
        qb_test("[UNEXPECTED_EOL] rule\\n", {
            auto res = syntax::parse("rule\n");
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOL);
            delete res.schema;
        })
    
        qb_test("[EMPTY_RULE] rule ::=", {
            auto res = syntax::parse("rule ::=");
            qb_assert(res.code == err::Code::EBNF_EMPTY_RULE);
            delete res.schema;
        })
    
        qb_test("[EMPTY_RULE] rule ::= \\n", {
            auto res = syntax::parse("rule ::= \n");
            qb_assert(res.code == err::Code::EBNF_EMPTY_RULE);
            delete res.schema;
        })
    
        qb_test("[UNEXPECTED_EOF] rule ::= 'lite", {
            auto res = syntax::parse("rule ::= 'lite");
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOF);
            delete res.schema;
        })

        qb_test("[UNEXPECTED_EOL] rule ::= 'lite\\n", {
            auto res = syntax::parse("rule ::= 'lite\n");
            LOG(err::name(res.code))
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOL);
            delete res.schema;
        })

        qb_test("[UNEXPECTED_EOF] rule1 ::= 'a' \\nrule2 ::= 'b'\\n rule3 ::= ", {
            auto res = syntax::parse("'rule1 ::= 'a' \nrule2 ::= 'b'\n rule3 ::= '");
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOF);
            qb_assert(res.schema->size() == 2);
            delete res.schema;
        })
        
        qb_test("[UNEXPECTED_EOL] rule1 ::= 'a' \\nrule2 ::= 'b'\\n rule3 ::= '\\n", {
            auto res = syntax::parse("'rule1 ::= 'a' \nrule2 ::= 'b'\n rule3 ::= '\n");
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOL);
            qb_assert(res.schema->size() == 2);
            delete res.schema;
        })

        qb_test("[EMPTY_RULE] rule1 ::= 'a' \\nrule2 ::= \\n rule3 ::= 'c", {
            auto res = syntax::parse("'rule1 ::= 'a' \nrule2 ::= \n rule3 ::= 'c'");
            qb_assert(res.code == err::Code::EBNF_EMPTY_RULE);
            qb_assert(res.schema->size() == 1);
            delete res.schema;
        })
        
        qb_test("rule ::= 'a' 'b' 'c'", {
            auto res = syntax::parse("'rule ::= 'a' 'b' 'c'");
            qb_assert(res.code == err::Code::OK);
            qb_assert(res.schema->size() == 1);
            qb_assert(res.schema->at("rule").terms.size() == 3);
            delete res.schema;
        })

        qb_test("rule1 ::= 'a' \\nrule2 ::= 'b'\\n rule3 ::= 'c'", {
            auto res = syntax::parse("'rule1 ::= 'a' \nrule2 ::= 'b'\n rule3 ::= 'c'");
            qb_assert(res.code == err::Code::OK);
            qb_assert(res.schema->size() == 3);
            qb_assert(res.schema->at("rule1").terms.size() == 1);
            qb_assert(res.schema->at("rule2").terms.size() == 1);
            qb_assert(res.schema->at("rule3").terms.size() == 1);
            delete res.schema;
        })
    })

    qb_describe("Literal", {
        
        qb_test("[EMPTY_LITERAL] rule ::= ''", {
            auto res = syntax::parse("rule ::= ''");
            qb_assert(res.code == err::Code::EBNF_EMPTY_LITERAL);
            delete res.schema;
        })

        qb_test("rule ::= 'literal'", {
            auto res = syntax::parse("rule ::= 'literal'");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "literal")
            delete res.schema;
        })
    
        qb_test("rule ::= '\\''", {
            auto res = syntax::parse("rule ::= '\\''");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "'")
            delete res.schema;
        })    
    })

    qb_describe("CharMap", {
        
        qb_test("[EMPTY_CHARMAP] rule ::= []", {
            auto res = syntax::parse("rule ::= []");
            qb_assert(res.code == err::Code::EBNF_EMPTY_CHARMAP);
            delete res.schema;
        })

        qb_test("rule ::= [abc]", {
            auto res = syntax::parse("rule ::= [abc]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','a'},
                {'b','b'},
                {'c','c'},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })

        qb_test("rule ::= [a-c]", {
            auto res = syntax::parse("rule ::= [a-c]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','c'}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })
        qb_test("rule ::= [-c]", {
            auto res = syntax::parse("rule ::= [-c]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'-','-'},
                {'c','c'}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })
        qb_test("rule ::= [a-]", {
            auto res = syntax::parse("rule ::= [a-]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','a'},
                {'-','-'},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })
        // a charmap that starts with `^` matches what it does not list
        qb_test("rule ::= [^a-c]", {
            auto res = syntax::parse("rule ::= [^a-c]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','c'}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            qb_assert(res.schema->at("rule").terms[0].negative)
            delete res.schema;
        })

        // a backslash writes one byte of a charmap, so a line ending is written
        // `\n` as well as `#x0A`
        qb_test("rule ::= [\\n\\t\\r\\0]", {
            auto res = syntax::parse("rule ::= [\\n\\t\\r\\0]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'\n','\n'},
                {'\t','\t'},
                {'\r','\r'},
                {'\0','\0'},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })

        // an escape of a character that has none writes the character itself
        qb_test("rule ::= [\\a]", {
            auto res = syntax::parse("rule ::= [\\a]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','a'},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })

        // and the brackets it writes are bytes of the charmap, not the ends of it
        qb_test("rule ::= [\\\\]", {
            auto res = syntax::parse("rule ::= [\\\\]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'\\','\\'}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })

        qb_test("rule ::= [\\[]", {
            auto res = syntax::parse("rule ::= [\\[]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'[','['}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })

        qb_test("rule ::= [\\]]", {
            auto res = syntax::parse("rule ::= [\\]]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {']',']'}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })

        // a quote is a byte of a charmap like any other
        qb_test("rule ::= [']", {
            auto res = syntax::parse("rule ::= [']");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'\'','\''}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })

        // a negative charmap lists what it refuses and nothing else: a line
        // ending is not refused unless it is written
        qb_test("rule ::= [^ ]", {
            auto res = syntax::parse("rule ::= [^ ]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {' ',' '}
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            qb_assert(res.schema->at("rule").terms[0].negative)
            delete res.schema;
        })

        // and one that holds it anywhere else lists the caret itself
        qb_test("rule ::= [a^]", {
            auto res = syntax::parse("rule ::= [a^]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','a'},
                {'^','^'},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            qb_assert(!res.schema->at("rule").terms[0].negative)
            delete res.schema;
        })

        qb_test("rule ::= [a-c0-4]", {
            auto res = syntax::parse("rule ::= [a-c0-4]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','c'},
                {'0','4'},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })
        qb_test("rule ::= [#x20]", {
            auto res = syntax::parse("rule ::= [#x20]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {' ',' '},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })
        qb_test("rule ::= [#x20#x09]", {
            auto res = syntax::parse("rule ::= [#x20#x09]");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {' ',' '},
                {'\t','\t'},
            };
            qb_assert(res.schema->at("rule").terms[0].charmap == expected)
            delete res.schema;
        })
    })

    qb_describe("Group", {
        
        qb_test("rule ::= ('a')", {
            auto res = syntax::parse("rule ::= ('a')");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule").terms[0].children.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].children[0].content == "a")
            delete res.schema;
        })
        qb_test("rule ::= ('a' 'b' 'c')", {
            auto res = syntax::parse("rule ::= ('a' 'b' 'c')");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 1)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule").terms[0].children.size() == 3)
            qb_assert(res.schema->at("rule").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].children[1].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].children[1].content == "b")
            qb_assert(res.schema->at("rule").terms[0].children[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].children[2].content == "c")
            delete res.schema;
        })
        qb_test("rule ::= ('a' 'b') 'c' 'd'", {
            auto res = syntax::parse("rule ::= ('a' 'b') 'c' 'd'");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 3)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule").terms[0].children.size() == 2)
            qb_assert(res.schema->at("rule").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].children[1].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].children[1].content == "b")
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[1].content == "c")
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[2].content == "d")
            delete res.schema;
        })
     
    })

    qb_describe("Identifier", {
        
        qb_test("rule1 ::= rule2", {
            auto res = syntax::parse("rule1 ::= rule2");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule1")
            qb_assert(res.schema->at("rule1").terms.size() == 1)
            qb_assert(res.schema->at("rule1").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule1").terms[0].content == "rule2")
            delete res.schema;
        })
        
        qb_test("rule1 ::= rule2   ", {
            auto res = syntax::parse("rule1 ::= rule2   ");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule1")
            qb_assert(res.schema->at("rule1").terms.size() == 1)
            qb_assert(res.schema->at("rule1").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule1").terms[0].content == "rule2")
            delete res.schema;
        })

        qb_test("rule1 ::= rule2\\n", {
            auto res = syntax::parse("rule1 ::= rule2\n");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule1")
            qb_assert(res.schema->at("rule1").terms.size() == 1)
            qb_assert(res.schema->at("rule1").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule1").terms[0].content == "rule2")
            delete res.schema;
        })
     
        qb_test("rule1 ::= rule2 rule3", {
            auto res = syntax::parse("rule1 ::= rule2 rule3");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule1")
            qb_assert(res.schema->at("rule1").terms.size() == 2)
            qb_assert(res.schema->at("rule1").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule1").terms[0].content == "rule2")
            qb_assert(res.schema->at("rule1").terms[1].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule1").terms[1].content == "rule3")
            delete res.schema;
        })
    })

    qb_describe("Or", {
        
        qb_test("rule ::= 'a' | 'b'", {
            auto res = syntax::parse("rule ::= 'a' | 'b'");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 3)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::OR)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[2].content == "b")
            delete res.schema;
        })
        
    })

    qb_describe("Complex", {
        
        qb_test("rule ::= 'a' | [b] | ('c'|'d') | e", {
            auto res = syntax::parse("rule ::= 'a' | [b] | ('c'|'d') | e");
            qb_assert(res.code == err::Code::OK);
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms.size() == 7)
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::OR)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::CHARMAP)
            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'b','b'}
            };
            qb_assert(res.schema->at("rule").terms[2].charmap == expected)
            qb_assert(res.schema->at("rule").terms[3].type == syntax::Term::Type::OR)
            qb_assert(res.schema->at("rule").terms[4].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule").terms[4].children.size() == 3)
            qb_assert(res.schema->at("rule").terms[4].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[4].children[0].content == "c")
            qb_assert(res.schema->at("rule").terms[4].children[1].type == syntax::Term::Type::OR)
            qb_assert(res.schema->at("rule").terms[4].children[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[4].children[2].content == "d")
            qb_assert(res.schema->at("rule").terms[5].type == syntax::Term::Type::OR)
            qb_assert(res.schema->at("rule").terms[6].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule").terms[6].content == "e")
            delete res.schema;
        })
        
    })

    qb_describe("Modifier (Literal)", {
        
        qb_test("rule ::= 'a'?", {
            auto res = syntax::parse("rule ::= 'a'?");
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
        
        qb_test("rule ::= 'a'? 'b' 'c'?", {
            auto res = syntax::parse("rule ::= 'a'? 'b' 'c'?");
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[1].content == "b")
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[2].content == "c")
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
        
        qb_test("rule ::= 'a'*", {
            auto res = syntax::parse("rule ::= 'a'*");
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })
        
        qb_test("rule ::= 'a'* 'b' 'c'*", {
            auto res = syntax::parse("rule ::= 'a'* 'b' 'c'*");
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[1].content == "b")
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[2].content == "c")
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })
        
        qb_test("rule ::= 'a'+", {
            auto res = syntax::parse("rule ::= 'a'+");
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
        
        qb_test("rule ::= 'a'+ 'b' 'c'+", {
            auto res = syntax::parse("rule ::= 'a'+ 'b' 'c'+");
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[1].content == "b")
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[2].content == "c")
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })

        qb_test("rule ::= 'a'? 'b'* 'c'+", {
            auto res = syntax::parse("rule ::= 'a'? 'b'* 'c'+");
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[0].content == "a")
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[1].content == "b")
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule").terms[2].content == "c")
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
    })

    qb_describe("Modifier (CharMap)", {
        
        qb_test("rule ::= [abc]?", {
            auto res = syntax::parse("rule ::= [abc]?");
            const syntax::charmap_t charmap = {{'a', 'a'}, {'b', 'b'}, {'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[0].charmap == charmap)
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
        
        qb_test("rule ::= [a]? [b] [c]?", {
            auto res = syntax::parse("rule ::= [a]? [b] [c]?");
            const syntax::charmap_t charmap_0 = {{'a', 'a'}};
            const syntax::charmap_t charmap_1 = {{'b', 'b'}};
            const syntax::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[0].charmap == charmap_0)
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[1].charmap == charmap_1)
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[2].charmap == charmap_2)
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
                
        qb_test("rule ::= [abc]*", {
            auto res = syntax::parse("rule ::= [abc]*");
            const syntax::charmap_t charmap = {{'a', 'a'}, {'b', 'b'}, {'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[0].charmap == charmap)
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })
        
        qb_test("rule ::= [a]* [b] [c]*", {
            auto res = syntax::parse("rule ::= [a]* [b] [c]*");
            const syntax::charmap_t charmap_0 = {{'a', 'a'}};
            const syntax::charmap_t charmap_1 = {{'b', 'b'}};
            const syntax::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[0].charmap == charmap_0)
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[1].charmap == charmap_1)
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[2].charmap == charmap_2)
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })
                
        qb_test("rule ::= [abc]+", {
            auto res = syntax::parse("rule ::= [abc]+");
            const syntax::charmap_t charmap = {{'a', 'a'}, {'b', 'b'}, {'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[0].charmap == charmap)
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
        
        qb_test("rule ::= [a]+ [b] [c]+", {
            auto res = syntax::parse("rule ::= [a]+ [b] [c]+");
            const syntax::charmap_t charmap_0 = {{'a', 'a'}};
            const syntax::charmap_t charmap_1 = {{'b', 'b'}};
            const syntax::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[0].charmap == charmap_0)
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[1].charmap == charmap_1)
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[2].charmap == charmap_2)
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
        
        qb_test("rule ::= [a]? [b]* [c]+", {
            auto res = syntax::parse("rule ::= [a]? [b]* [c]+");
            const syntax::charmap_t charmap_0 = {{'a', 'a'}};
            const syntax::charmap_t charmap_1 = {{'b', 'b'}};
            const syntax::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.schema->at("rule").terms[0].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[0].charmap == charmap_0)
            qb_assert(res.schema->at("rule").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule").terms[1].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[1].charmap == charmap_1)
            qb_assert(res.schema->at("rule").terms[1].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule").terms[2].type == syntax::Term::Type::CHARMAP)
            qb_assert(res.schema->at("rule").terms[2].charmap == charmap_2)
            qb_assert(res.schema->at("rule").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
    })

    qb_describe("Modifier (Identifier)", {
        
        qb_test("rule0 ::= rule1?", {
            auto res = syntax::parse("rule0 ::= rule1?");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
        
        qb_test("rule0 ::= rule1? rule2 rule3?", {
            auto res = syntax::parse("rule0 ::= rule1? rule2 rule3?");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[1].content == "rule2")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[2].content == "rule3")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
        
        qb_test("rule0 ::= rule1*", {
            auto res = syntax::parse("rule0 ::= rule1*");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })
        
        qb_test("rule0 ::= rule1* rule2 rule3*", {
            auto res = syntax::parse("rule0 ::= rule1* rule2 rule3*");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[1].content == "rule2")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[2].content == "rule3")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })
        
        qb_test("rule0 ::= rule1+", {
            auto res = syntax::parse("rule0 ::= rule1+");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
        
        qb_test("rule0 ::= rule1+ rule2 rule3+", {
            auto res = syntax::parse("rule0 ::= rule1+ rule2 rule3+");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[1].content == "rule2")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[2].content == "rule3")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
          
        qb_test("rule0 ::= rule1? rule2* rule3+", {
            auto res = syntax::parse("rule0 ::= rule1? rule2* rule3+");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[1].content == "rule2")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[2].content == "rule3")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
    })

    qb_describe("Modifier (Group)", {
        
        qb_test("rule0 ::= ('a')", {
            auto res = syntax::parse("rule0 ::= ('a')");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::NONE)
            delete res.schema;
        })
        
        qb_test("rule0 ::= ('a')?", {
            auto res = syntax::parse("rule0 ::= ('a')?");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
        
        qb_test("rule0 ::= ('a')? ('b') ('c')?", {
            auto res = syntax::parse("rule0 ::= ('a')? ('b') ('c')?");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 3)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[1].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[1].children[0].content == "b")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[2].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[2].children[0].content == "c")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })

        qb_test("rule0 ::= ('a')*", {
            auto res = syntax::parse("rule0 ::= ('a')*");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })

        qb_test("rule0 ::= ('a')* ('b') ('c')*", {
            auto res = syntax::parse("rule0 ::= ('a')* ('b') ('c')*");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 3)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[1].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[1].children[0].content == "b")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[2].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[2].children[0].content == "c")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })

        qb_test("rule0 ::= ('a')+", {
            auto res = syntax::parse("rule0 ::= ('a')+");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })

        qb_test("rule0 ::= ('a')+ ('b') ('c')+", {
            auto res = syntax::parse("rule0 ::= ('a')+ ('b') ('c')+");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 3)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "a")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[1].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[1].children[0].content == "b")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[2].children[0].type == syntax::Term::Type::LITERAL)
            qb_assert(res.schema->at("rule0").terms[2].children[0].content == "c")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
    })

    qb_describe("Modifier (Group + Identifier)", {
        
        qb_test("rule0 ::= (rule1)", {
            auto res = syntax::parse("rule0 ::= (rule1)");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::NONE)
            delete res.schema;
        })
        
        qb_test("rule0 ::= (rule1)?", {
            auto res = syntax::parse("rule0 ::= (rule1)?");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })

        qb_test("rule0 ::= (rule1)? (rule2) (rule3)?", {
            auto res = syntax::parse("rule0 ::= (rule1)? (rule2) (rule3)?");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 3)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::OPTIONAL)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[1].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[1].children[0].content == "rule2")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[2].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[2].children[0].content == "rule3")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::OPTIONAL)
            delete res.schema;
        })
        
        qb_test("rule0 ::= (rule1)*", {
            auto res = syntax::parse("rule0 ::= (rule1)*");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })

        qb_test("rule0 ::= (rule1)* (rule2) (rule3)*", {
            auto res = syntax::parse("rule0 ::= (rule1)* (rule2) (rule3)*");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 3)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ZERO_OR_N)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[1].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[1].children[0].content == "rule2")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[2].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[2].children[0].content == "rule3")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::ZERO_OR_N)
            delete res.schema;
        })
        
        qb_test("rule0 ::= (rule1)+", {
            auto res = syntax::parse("rule0 ::= (rule1)+");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 1)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })

        qb_test("rule0 ::= (rule1)+ (rule2) (rule3)+", {
            auto res = syntax::parse("rule0 ::= (rule1)+ (rule2) (rule3)+");
            ASSERT_RULES("rule0")
            qb_assert(res.schema->at("rule0").terms.size() == 3)
            qb_assert(res.schema->at("rule0").terms[0].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[0].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[0].children[0].content == "rule1")
            qb_assert(res.schema->at("rule0").terms[0].modifier == syntax::Term::Modifier::ONE_OR_N)
            qb_assert(res.schema->at("rule0").terms[1].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[1].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[1].children[0].content == "rule2")
            qb_assert(res.schema->at("rule0").terms[1].modifier == syntax::Term::Modifier::NONE)
            qb_assert(res.schema->at("rule0").terms[2].type == syntax::Term::Type::GROUP)
            qb_assert(res.schema->at("rule0").terms[2].children[0].type == syntax::Term::Type::IDENTIFIER)
            qb_assert(res.schema->at("rule0").terms[2].children[0].content == "rule3")
            qb_assert(res.schema->at("rule0").terms[2].modifier == syntax::Term::Modifier::ONE_OR_N)
            delete res.schema;
        })
    })
    qb_describe("Errors", {

        qb_test("empty literal", {
            const std::string def = "grammar ::= a+\na ::= letter+\nletter ::= [a-z]\nb ::= ''\n";
            auto res = syntax::parse(def);
            qb_assert(res.code == err::Code::EBNF_EMPTY_LITERAL)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::CST)
            qb_assert(res.errors[0].message() == "Empty literal")
            qb_assert(res.errors[0].pos != diag::NO_POSITION)

            const auto location = diag::locate(def, res.errors[0].pos);
            qb_assert(location.line == 4)
            qb_assert(diag::line_text(def, location.line) == "b ::= ''")

            delete res.schema;
        })

        qb_test("empty character map", {
            const std::string def = "grammar ::= []\n";
            auto res = syntax::parse(def);
            qb_assert(res.code == err::Code::EBNF_EMPTY_CHARMAP)
            qb_assert(res.errors[0].message() == "Empty character map")
            qb_assert(diag::locate(def, res.errors[0].pos).line == 1)
            delete res.schema;
        })

        qb_test("empty rule", {
            const std::string def = "grammar ::= \na ::= 'x'\n";
            auto res = syntax::parse(def);
            qb_assert(res.code == err::Code::EBNF_EMPTY_RULE)
            qb_assert(res.errors[0].message() == "Rule without terms")
            delete res.schema;
        })

        qb_test("unexpected end of line", {
            const std::string def = "grammar ::= 'x\ny ::= 'z'\n";
            auto res = syntax::parse(def);
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOL)
            qb_assert(res.errors[0].message() == "Unexpected end of line, expected a rule")
            qb_assert(diag::locate(def, res.errors[0].pos).line == 1)
            delete res.schema;
        })

        qb_test("unexpected end of file", {
            const std::string def = "grammar ::= 'x";
            auto res = syntax::parse(def);
            qb_assert(res.code == err::Code::EBNF_UNEXPECTED_EOF)
            qb_assert(res.errors[0].message() == "Unexpected end of file, the last rule is incomplete")
            delete res.schema;
        })
    })
})
