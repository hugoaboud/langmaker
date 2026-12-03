#pragma once
#include "../lib/test.h"
#include "lang/peg.h"

#define ASSERT_RULES(RULES...) { \
    std::string rules[] = {RULES}; \
    qb_assert(res.grammar->size() == sizeof(rules)/sizeof(std::string)) \
    for (const auto& rule : rules) { \
        qb_assert(res.grammar->contains(rule)) \
        qb_assert(res.grammar->at(rule).name == rule) \
    } \
}

// Where an error points: the line a position is on, and the text of that line.
static uint32_t line_at(const std::string& def, const uint32_t pos) {
    uint32_t line = 1;
    for (uint32_t i = 0; i < pos && i < def.size(); i++) {
        if (def[i] == '\n') line++;
    }
    return line;
}

static std::string line_text(const std::string& def, const uint32_t pos) {
    size_t start = 0;
    for (uint32_t line = 1; line < line_at(def, pos); line++) {
        const size_t nl = def.find('\n', start);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    const size_t end = def.find('\n', start);
    return def.substr(start, (end == std::string::npos ? def.size() : end) - start);
}

qb_suite(lang_peg, "syntax > parser", {

    qb_describe("Comment", {

        qb_test("a full line comment", {
            auto res = PEG::parse("// comment\ngrammar <- 'a'\n");
            qb_assert(res.ok == true);
            qb_assert(res.grammar->size() == 1);
            qb_assert(res.grammar->begin()->first == "grammar");
            delete res.grammar;
        })

        qb_test("a block comment", {
            auto res = PEG::parse("/* comment */\n");
            qb_assert(res.ok == false);
            delete res.grammar;
        })

        qb_test("a comment after a rule", {
            auto res = PEG::parse("grammar <- 'a' // trailing\n");
            qb_assert(res.ok == true);
            qb_assert(res.grammar->size() == 1);
            delete res.grammar;
        })

        qb_test("indented comment", {
            auto res = PEG::parse("  // indented\ngrammar <- 'a'\n");
            qb_assert(res.ok == true);
            qb_assert(res.grammar->size() == 1);
            delete res.grammar;
        })

        qb_test("a lone slash '/' is not a comment", {
            auto res = PEG::parse("grammar <- '/' '/' 'x'\n");
            qb_assert(res.ok == true);
            delete res.grammar;
        })
    })

    qb_describe("Rule", {
    
        qb_test("[UNEXPECTED_EOF] grammar", {
            auto res = PEG::parse("grammar");
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOF);
            delete res.grammar;
        })
    
        qb_test("[UNEXPECTED_EOL] grammar\\n", {
            auto res = PEG::parse("grammar\n");
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOL);
            delete res.grammar;
        })
    
        qb_test("[EMPTY_RULE] grammar <-", {
            auto res = PEG::parse("grammar <-");
            qb_assert(res.errors[0].code == err::PEG::EMPTY_RULE);
            delete res.grammar;
        })
    
        qb_test("[EMPTY_RULE] grammar <- \\n", {
            auto res = PEG::parse("grammar <- \n");
            qb_assert(res.errors[0].code == err::PEG::EMPTY_RULE);
            delete res.grammar;
        })
    
        qb_test("[UNEXPECTED_EOF] grammar <- 'lite", {
            auto res = PEG::parse("grammar <- 'lite");
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOF);
            delete res.grammar;
        })

        qb_test("[UNEXPECTED_EOL] grammar <- 'lite\\n", {
            auto res = PEG::parse("grammar <- 'lite\n");
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOL);
            delete res.grammar;
        })

        qb_test("[UNEXPECTED_EOF] grammar <- 'a' \\nrule2 <- 'b'\\n rule3 <- ", {
            auto res = PEG::parse("grammar <- 'a' \nrule2 <- 'b'\n rule3 <- '");
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOF);
            qb_assert(res.grammar->size() == 2);
            delete res.grammar;
        })
        
        qb_test("[UNEXPECTED_EOL] grammar <- 'a' \\nrule2 <- 'b'\\n rule3 <- '\\n", {
            auto res = PEG::parse("grammar <- 'a' \nrule2 <- 'b'\n rule3 <- '\n");
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOL);
            qb_assert(res.grammar->size() == 2);
            delete res.grammar;
        })

        qb_test("[EMPTY_RULE] grammar <- 'a' \\nrule2 <- \\n rule3 <- 'c", {
            auto res = PEG::parse("grammar <- 'a' \nrule2 <- \n rule3 <- 'c'");
            qb_assert(res.errors[0].code == err::PEG::EMPTY_RULE);
            qb_assert(res.grammar->size() == 2);
            delete res.grammar;
        })
        
        qb_test("grammar <- 'a' 'b' 'c'", {
            auto res = PEG::parse("grammar <- 'a' 'b' 'c'");
            qb_assert(res.ok == true);
            qb_assert(res.grammar->size() == 1);
            qb_assert(res.grammar->at("grammar").terms.size() == 3);
            delete res.grammar;
        })

        qb_test("grammar <- 'a' \\nrule1 <- 'b'\\n rule1 <- 'c'", {
            auto res = PEG::parse("grammar <- 'a' \nrule1 <- 'b'\n rule1 <- 'c'");
            qb_assert(res.ok == true);
            qb_assert(res.grammar->size() == 2);
            qb_assert(res.grammar->at("grammar").terms.size() == 1);
            qb_assert(res.grammar->at("grammar").terms.size() == 1);
            qb_assert(res.grammar->at("rule1").terms.size() == 1);
            delete res.grammar;
        })
    })

    qb_describe("Literal", {
        
        qb_test("[EMPTY_LITERAL] grammar <- ''", {
            auto res = PEG::parse("grammar <- ''");
            qb_assert(res.errors[0].code == err::PEG::EMPTY_LITERAL);
            delete res.grammar;
        })

        qb_test("grammar <- 'literal'", {
            auto res = PEG::parse("grammar <- 'literal'");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "literal")
            delete res.grammar;
        })
    
        qb_test("grammar <- '\\''", {
            auto res = PEG::parse("grammar <- '\\''");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "'")
            delete res.grammar;
        })    
    })

    qb_describe("CharMap", {
        
        qb_test("[EMPTY_CHARMAP] grammar <- []", {
            auto res = PEG::parse("grammar <- []");
            qb_assert(res.errors[0].code == err::PEG::EMPTY_CHARMAP);
            delete res.grammar;
        })

        qb_test("grammar <- [abc]", {
            auto res = PEG::parse("grammar <- [abc]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','a'},
                {'b','b'},
                {'c','c'},
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        qb_test("grammar <- [a-c]", {
            auto res = PEG::parse("grammar <- [a-c]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','c'}
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })
        qb_test("grammar <- [-c]", {
            auto res = PEG::parse("grammar <- [-c]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'-','-'},
                {'c','c'}
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })
        qb_test("grammar <- [a-]", {
            auto res = PEG::parse("grammar <- [a-]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','a'},
                {'-','-'},
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        // a backslash writes one byte of a charmap, so a line ending is written
        // `\n` as well as `#x0A`
        qb_test("grammar <- [\\n\\t\\r\\0]", {
            auto res = PEG::parse("grammar <- [\\n\\t\\r\\0]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'\n','\n'},
                {'\t','\t'},
                {'\r','\r'},
                {'\0','\0'},
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        // an escape of a character that has none writes the character itself
        qb_test("grammar <- [\\a]", {
            auto res = PEG::parse("grammar <- [\\a]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','a'},
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        // and the brackets it writes are bytes of the charmap, not the ends of it
        qb_test("grammar <- [\\\\]", {
            auto res = PEG::parse("grammar <- [\\\\]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'\\','\\'}
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        qb_test("grammar <- [\\[]", {
            auto res = PEG::parse("grammar <- [\\[]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'[','['}
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        qb_test("grammar <- [\\]]", {
            auto res = PEG::parse("grammar <- [\\]]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {']',']'}
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        // a quote is a byte of a charmap like any other
        qb_test("grammar <- [']", {
            auto res = PEG::parse("grammar <- [']");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'\'','\''}
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })

        qb_test("grammar <- [a-c0-4]", {
            auto res = PEG::parse("grammar <- [a-c0-4]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'a','c'},
                {'0','4'},
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })
        qb_test("grammar <- [#x20]", {
            auto res = PEG::parse("grammar <- [#x20]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {' ',' '},
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })
        qb_test("grammar <- [#x20#x09]", {
            auto res = PEG::parse("grammar <- [#x20#x09]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)

            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {' ',' '},
                {'\t','\t'},
            };
            qb_assert(res.grammar->at("grammar").terms[0].content.charmap == expected)
            delete res.grammar;
        })
    })

    qb_describe("Group", {
        
        qb_test("grammar <- ('a')", {
            auto res = PEG::parse("grammar <- ('a')");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("grammar").terms[0].content.children.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].content.str == "a")
            delete res.grammar;
        })
        qb_test("grammar <- ('a' 'b' 'c')", {
            auto res = PEG::parse("grammar <- ('a' 'b' 'c')");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("grammar").terms[0].content.children.size() == 3)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("grammar").terms[0].content.children[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[1].content.str == "b")
            qb_assert(res.grammar->at("grammar").terms[0].content.children[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[2].content.str == "c")
            delete res.grammar;
        })
        qb_test("grammar <- ('a' 'b') 'c' 'd'", {
            auto res = PEG::parse("grammar <- ('a' 'b') 'c' 'd'");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 3)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("grammar").terms[0].content.children.size() == 2)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("grammar").terms[0].content.children[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[1].content.str == "b")
            qb_assert(res.grammar->at("grammar").terms[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[1].content.str == "c")
            qb_assert(res.grammar->at("grammar").terms[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[2].content.str == "d")
            delete res.grammar;
        })
     
    })

    qb_describe("Identifier", {
        
        qb_test("grammar <- rule1", {
            auto res = PEG::parse("grammar <- rule1");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "rule1")
            delete res.grammar;
        })
        
        qb_test("grammar <- rule1   ", {
            auto res = PEG::parse("grammar <- rule1   ");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "rule1")
            delete res.grammar;
        })

        qb_test("grammar <- rule1\\n", {
            auto res = PEG::parse("grammar <- rule1\n");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "rule1")
            delete res.grammar;
        })
     
        qb_test("grammar <- rule1 rule3", {
            auto res = PEG::parse("grammar <- rule1 rule3");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 2)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "rule1")
            qb_assert(res.grammar->at("grammar").terms[1].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("grammar").terms[1].content.str == "rule3")
            delete res.grammar;
        })
    })

    qb_describe("Or", {
        
        qb_test("grammar <- 'a' / 'b'", {
            auto res = PEG::parse("grammar <- 'a' / 'b'");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 3)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "a")
            qb_assert(res.grammar->at("grammar").terms[1].type == PEG::Term::Type::CHOICE)
            qb_assert(res.grammar->at("grammar").terms[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[2].content.str == "b")
            delete res.grammar;
        })
        
    })

    qb_describe("Macro", {

        qb_test("@grammar <- [a-z]+", {
            auto res = PEG::parse("@grammar <- [a-z]+");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").is_macro)
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::CHARMAP)
            delete res.grammar;
        })

        qb_test("a rule written without the sign is no macro", {
            auto res = PEG::parse("grammar <- [a-z]+");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(!res.grammar->at("grammar").is_macro)
            delete res.grammar;
        })

        qb_test("grammar <- @verb", {
            auto res = PEG::parse("grammar <- @verb");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::MACRO)
            qb_assert(res.grammar->at("grammar").terms[0].content.macro.first == "verb")
            qb_assert(res.grammar->at("grammar").terms[0].content.macro.second.size() == 0)
            delete res.grammar;
        })

        qb_test("grammar <- @verb ' ' [a-z]+", {
            auto res = PEG::parse("grammar <- @verb ' ' [a-z]+");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 3)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::MACRO)
            qb_assert(res.grammar->at("grammar").terms[0].content.macro.first == "verb")
            qb_assert(res.grammar->at("grammar").terms[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[2].type == PEG::Term::Type::CHARMAP)
            delete res.grammar;
        })

        qb_test("grammar <- @verb\n", {
            auto res = PEG::parse("grammar <- @verb\nrule <- [a-z]+\n");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar", "grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::MACRO)
            qb_assert(res.grammar->at("grammar").terms[0].content.macro.first == "verb")
            delete res.grammar;
        })

        // a parameter is a group written with braces, whose text an expansion passes
        qb_test("grammar <- {'A'} [ -~] {'B'}", {
            auto res = PEG::parse("@grammar <- {'A'} [ -~] {'B'}");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").is_macro)
            qb_assert(res.grammar->at("grammar").terms.size() == 3)

            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::GROUP_MACRO)
            qb_assert(res.grammar->at("grammar").terms[0].content.children.size() == 1)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.children[0].content.str == "A")

            qb_assert(res.grammar->at("grammar").terms[1].type == PEG::Term::Type::CHARMAP)

            qb_assert(res.grammar->at("grammar").terms[2].type == PEG::Term::Type::GROUP_MACRO)
            qb_assert(res.grammar->at("grammar").terms[2].content.children[0].content.str == "B")
            delete res.grammar;
        })

        // and a group of a rule that is no macro is simply a group
        qb_test("grammar <- {'A'}", {
            auto res = PEG::parse("grammar <- {'A'}");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::GROUP_MACRO)
            delete res.grammar;
        })

        // the braces after an expansion hold one argument per term
        qb_test("grammar <- @op{[a-z] [a-z]}", {
            auto res = PEG::parse("grammar <- @op{[a-z] [a-z]} [\\n]");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 2)

            auto expansion = res.grammar->at("grammar").terms[0];
            qb_assert(expansion.type == PEG::Term::Type::MACRO)
            qb_assert(expansion.content.macro.first == "op")
            qb_assert(expansion.content.macro.second.size() == 2)
            qb_assert(expansion.content.macro.second[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(expansion.content.macro.second[1].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("grammar").terms[1].type == PEG::Term::Type::CHARMAP)
            delete res.grammar;
        })

        // an argument name ends where the braces around the arguments do
        qb_test("grammar <- @op{verb verb}", {
            auto res = PEG::parse("grammar <- @op{verb verb}");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            auto expansion = res.grammar->at("grammar").terms[0];
            qb_assert(expansion.type == PEG::Term::Type::MACRO)
            qb_assert(expansion.content.macro.second.size() == 2)
            qb_assert(expansion.content.macro.second[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(expansion.content.macro.second[0].content.str == "verb")
            qb_assert(expansion.content.macro.second[1].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(expansion.content.macro.second[1].content.str == "verb")
            delete res.grammar;
        })

        // a group inside the braces is one argument, made of several terms
        qb_test("grammar <- @op{{[a-z] [0-9]} [x]}", {
            auto res = PEG::parse("grammar <- @op{{[a-z] [0-9]} [x]}");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            auto expansion = res.grammar->at("grammar").terms[0];
            qb_assert(expansion.type == PEG::Term::Type::MACRO)
            qb_assert(expansion.content.macro.second.size() == 2)
            qb_assert(expansion.content.macro.second[0].type == PEG::Term::Type::GROUP_MACRO)
            qb_assert(expansion.content.macro.second[0].content.children.size() == 2)
            qb_assert(expansion.content.macro.second[1].type == PEG::Term::Type::CHARMAP)
            delete res.grammar;
        })

    })

    qb_describe("Complex", {
        
        qb_test("grammar <- 'a' / [b] / ('c'/'d') / e", {
            auto res = PEG::parse("grammar <- 'a' / [b] / ('c'/'d') / e");
            qb_assert(res.ok == true);
            ASSERT_RULES("grammar")
            qb_assert(res.grammar->at("grammar").terms.size() == 7)
            qb_assert(res.grammar->at("grammar").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[0].content.str == "a")
            qb_assert(res.grammar->at("grammar").terms[1].type == PEG::Term::Type::CHOICE)
            qb_assert(res.grammar->at("grammar").terms[2].type == PEG::Term::Type::CHARMAP)
            std::vector<std::pair<uint8_t, uint8_t>> expected = {
                {'b','b'}
            };
            qb_assert(res.grammar->at("grammar").terms[2].content.charmap == expected)
            qb_assert(res.grammar->at("grammar").terms[3].type == PEG::Term::Type::CHOICE)
            qb_assert(res.grammar->at("grammar").terms[4].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("grammar").terms[4].content.children.size() == 3)
            qb_assert(res.grammar->at("grammar").terms[4].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[4].content.children[0].content.str == "c")
            qb_assert(res.grammar->at("grammar").terms[4].content.children[1].type == PEG::Term::Type::CHOICE)
            qb_assert(res.grammar->at("grammar").terms[4].content.children[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("grammar").terms[4].content.children[2].content.str == "d")
            qb_assert(res.grammar->at("grammar").terms[5].type == PEG::Term::Type::CHOICE)
            qb_assert(res.grammar->at("grammar").terms[6].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("grammar").terms[6].content.str == "e")
            delete res.grammar;
        })
        
    })

    qb_describe("Modifier (Literal)", {
        
        qb_test("rule <- 'a'?", {
            auto res = PEG::parse("rule <- 'a'?");
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[0].content.str == "a")
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
        
        qb_test("rule <- 'a'? 'b' 'c'?", {
            auto res = PEG::parse("rule <- 'a'? 'b' 'c'?");
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[0].content.str == "a")
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[1].content.str == "b")
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[2].content.str == "c")
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
        
        qb_test("rule <- 'a'*", {
            auto res = PEG::parse("rule <- 'a'*");
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[0].content.str == "a")
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule <- 'a'* 'b' 'c'*", {
            auto res = PEG::parse("rule <- 'a'* 'b' 'c'*");
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[0].content.str == "a")
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[1].content.str == "b")
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[2].content.str == "c")
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule <- 'a'+", {
            auto res = PEG::parse("rule <- 'a'+");
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[0].content.str == "a")
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule <- 'a'+ 'b' 'c'+", {
            auto res = PEG::parse("rule <- 'a'+ 'b' 'c'+");
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[0].content.str == "a")
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[1].content.str == "b")
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[2].content.str == "c")
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })

        qb_test("rule <- 'a'? 'b'* 'c'+", {
            auto res = PEG::parse("rule <- 'a'? 'b'* 'c'+");
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[0].content.str == "a")
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[1].content.str == "b")
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule").terms[2].content.str == "c")
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
    })

    qb_describe("Modifier (CharMap)", {
        
        qb_test("rule <- [abc]?", {
            auto res = PEG::parse("rule <- [abc]?");
            const PEG::charmap_t charmap = {{'a', 'a'}, {'b', 'b'}, {'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[0].content.charmap == charmap)
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
        
        qb_test("rule <- [a]? [b] [c]?", {
            auto res = PEG::parse("rule <- [a]? [b] [c]?");
            const PEG::charmap_t charmap_0 = {{'a', 'a'}};
            const PEG::charmap_t charmap_1 = {{'b', 'b'}};
            const PEG::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[0].content.charmap == charmap_0)
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[1].content.charmap == charmap_1)
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[2].content.charmap == charmap_2)
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
                
        qb_test("rule <- [abc]*", {
            auto res = PEG::parse("rule <- [abc]*");
            const PEG::charmap_t charmap = {{'a', 'a'}, {'b', 'b'}, {'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[0].content.charmap == charmap)
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule <- [a]* [b] [c]*", {
            auto res = PEG::parse("rule <- [a]* [b] [c]*");
            const PEG::charmap_t charmap_0 = {{'a', 'a'}};
            const PEG::charmap_t charmap_1 = {{'b', 'b'}};
            const PEG::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[0].content.charmap == charmap_0)
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[1].content.charmap == charmap_1)
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[2].content.charmap == charmap_2)
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })
                
        qb_test("rule <- [abc]+", {
            auto res = PEG::parse("rule <- [abc]+");
            const PEG::charmap_t charmap = {{'a', 'a'}, {'b', 'b'}, {'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[0].content.charmap == charmap)
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule <- [a]+ [b] [c]+", {
            auto res = PEG::parse("rule <- [a]+ [b] [c]+");
            const PEG::charmap_t charmap_0 = {{'a', 'a'}};
            const PEG::charmap_t charmap_1 = {{'b', 'b'}};
            const PEG::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[0].content.charmap == charmap_0)
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[1].content.charmap == charmap_1)
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[2].content.charmap == charmap_2)
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule <- [a]? [b]* [c]+", {
            auto res = PEG::parse("rule <- [a]? [b]* [c]+");
            const PEG::charmap_t charmap_0 = {{'a', 'a'}};
            const PEG::charmap_t charmap_1 = {{'b', 'b'}};
            const PEG::charmap_t charmap_2 = {{'c', 'c'}};
            ASSERT_RULES("rule")
            qb_assert(res.grammar->at("rule").terms[0].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[0].content.charmap == charmap_0)
            qb_assert(res.grammar->at("rule").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule").terms[1].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[1].content.charmap == charmap_1)
            qb_assert(res.grammar->at("rule").terms[1].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule").terms[2].type == PEG::Term::Type::CHARMAP)
            qb_assert(res.grammar->at("rule").terms[2].content.charmap == charmap_2)
            qb_assert(res.grammar->at("rule").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
    })

    qb_describe("Modifier (Identifier)", {
        
        qb_test("rule0 <- grammar?", {
            auto res = PEG::parse("rule0 <- grammar?");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
        
        qb_test("rule0 <- grammar? rule1 rule3?", {
            auto res = PEG::parse("rule0 <- grammar? rule1 rule3?");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[1].content.str == "rule1")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[2].content.str == "rule3")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
        
        qb_test("rule0 <- grammar*", {
            auto res = PEG::parse("rule0 <- grammar*");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule0 <- grammar* rule1 rule3*", {
            auto res = PEG::parse("rule0 <- grammar* rule1 rule3*");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[1].content.str == "rule1")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[2].content.str == "rule3")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule0 <- grammar+", {
            auto res = PEG::parse("rule0 <- grammar+");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule0 <- grammar+ rule1 rule3+", {
            auto res = PEG::parse("rule0 <- grammar+ rule1 rule3+");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[1].content.str == "rule1")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[2].content.str == "rule3")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
          
        qb_test("rule0 <- grammar? rule1* rule3+", {
            auto res = PEG::parse("rule0 <- grammar? rule1* rule3+");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[1].content.str == "rule1")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[2].content.str == "rule3")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
    })

    qb_describe("Modifier (Group)", {
        
        qb_test("rule0 <- ('a')", {
            auto res = PEG::parse("rule0 <- ('a')");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::NONE)
            delete res.grammar;
        })
        
        qb_test("rule0 <- ('a')?", {
            auto res = PEG::parse("rule0 <- ('a')?");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
        
        qb_test("rule0 <- ('a')? ('b') ('c')?", {
            auto res = PEG::parse("rule0 <- ('a')? ('b') ('c')?");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 3)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].content.str == "b")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].content.str == "c")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })

        qb_test("rule0 <- ('a')*", {
            auto res = PEG::parse("rule0 <- ('a')*");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })

        qb_test("rule0 <- ('a')* ('b') ('c')*", {
            auto res = PEG::parse("rule0 <- ('a')* ('b') ('c')*");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 3)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].content.str == "b")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].content.str == "c")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })

        qb_test("rule0 <- ('a')+", {
            auto res = PEG::parse("rule0 <- ('a')+");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })

        qb_test("rule0 <- ('a')+ ('b') ('c')+", {
            auto res = PEG::parse("rule0 <- ('a')+ ('b') ('c')+");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 3)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "a")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].content.str == "b")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].type == PEG::Term::Type::LITERAL)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].content.str == "c")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
    })

    qb_describe("Modifier (Group + Identifier)", {
        
        qb_test("rule0 <- (grammar)", {
            auto res = PEG::parse("rule0 <- (grammar)");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::NONE)
            delete res.grammar;
        })
        
        qb_test("rule0 <- (grammar)?", {
            auto res = PEG::parse("rule0 <- (grammar)?");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })

        qb_test("rule0 <- (grammar)? (rule1) (rule3)?", {
            auto res = PEG::parse("rule0 <- (grammar)? (rule1) (rule3)?");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 3)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::OPTIONAL)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].content.str == "rule1")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].content.str == "rule3")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::OPTIONAL)
            delete res.grammar;
        })
        
        qb_test("rule0 <- (grammar)*", {
            auto res = PEG::parse("rule0 <- (grammar)*");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })

        qb_test("rule0 <- (grammar)* (rule1) (rule3)*", {
            auto res = PEG::parse("rule0 <- (grammar)* (rule1) (rule3)*");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 3)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ZERO_OR_N)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].content.str == "rule1")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].content.str == "rule3")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::ZERO_OR_N)
            delete res.grammar;
        })
        
        qb_test("rule0 <- (grammar)+", {
            auto res = PEG::parse("rule0 <- (grammar)+");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 1)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })

        qb_test("rule0 <- (grammar)+ (rule1) (rule3)+", {
            auto res = PEG::parse("rule0 <- (grammar)+ (rule1) (rule3)+");
            ASSERT_RULES("rule0")
            qb_assert(res.grammar->at("rule0").terms.size() == 3)
            qb_assert(res.grammar->at("rule0").terms[0].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[0].content.children[0].content.str == "grammar")
            qb_assert(res.grammar->at("rule0").terms[0].modifier == PEG::Term::Modifier::ONE_OR_N)
            qb_assert(res.grammar->at("rule0").terms[1].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[1].content.children[0].content.str == "rule1")
            qb_assert(res.grammar->at("rule0").terms[1].modifier == PEG::Term::Modifier::NONE)
            qb_assert(res.grammar->at("rule0").terms[2].type == PEG::Term::Type::GROUP)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].type == PEG::Term::Type::IDENTIFIER)
            qb_assert(res.grammar->at("rule0").terms[2].content.children[0].content.str == "rule3")
            qb_assert(res.grammar->at("rule0").terms[2].modifier == PEG::Term::Modifier::ONE_OR_N)
            delete res.grammar;
        })
    })

    qb_describe("Errors", {

        qb_test("empty literal", {
            const std::string def = "grammar <- a+\na <- letter+\nletter <- [a-z]\nb <- ''\n";
            auto res = PEG::parse(def);
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::PEG::EMPTY_LITERAL)
            qb_assert(res.errors[0].message() == "Empty literal")
            qb_assert(res.errors[0].has_position())
            qb_assert(line_at(def, res.errors[0].start) == 4)
            qb_assert(line_text(def, res.errors[0].start) == "b <- ''")
            delete res.grammar;
        })

        qb_test("empty character map", {
            const std::string def = "grammar <- []\n";
            auto res = PEG::parse(def);
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::PEG::EMPTY_CHARMAP)
            qb_assert(res.errors[0].message() == "Empty character map")
            qb_assert(line_at(def, res.errors[0].start) == 1)
            qb_assert(line_text(def, res.errors[0].start) == "grammar <- []")
            delete res.grammar;
        })

        qb_test("empty rule", {
            const std::string def = "grammar <- \na <- 'x'\n";
            auto res = PEG::parse(def);
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::PEG::EMPTY_RULE)
            qb_assert(res.errors[0].message() == "Rule without terms")
            qb_assert(line_at(def, res.errors[0].start) == 1)
            qb_assert(line_text(def, res.errors[0].start) == "grammar <- ")
            delete res.grammar;
        })

        qb_test("unexpected end of line", {
            const std::string def = "grammar <- 'x\ny <- 'z'\n";
            auto res = PEG::parse(def);
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOL)
            qb_assert(res.errors[0].message() == "Unexpected end of line, expected a rule")
            qb_assert(line_at(def, res.errors[0].start) == 1)
            qb_assert(line_text(def, res.errors[0].start) == "grammar <- 'x")
            delete res.grammar;
        })

        // a line the reader cannot make a rule of is an error, not a crash: it stops at
        // the sign it finds where the `<-` of the rule belongs
        qb_test("a rule written with '=' after a complete rule", {
            const std::string def = "grammar <- 'x'\nrule = 'y'\n";
            auto res = PEG::parse(def);
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::PEG::INVALID_SYNTAX)
            qb_assert(res.errors[0].message() == "The PEG contains invalid syntax")
            qb_assert(line_at(def, res.errors[0].start) == 2)
            qb_assert(line_text(def, res.errors[0].start) == "rule = 'y'")
            delete res.grammar;
        })

        qb_test("unexpected end of file", {
            const std::string def = "grammar <- 'x";
            auto res = PEG::parse(def);
            qb_assert(res.ok == false)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].code == err::PEG::UNEXPECTED_EOF)
            qb_assert(res.errors[0].message() == "Unexpected end of file, the last rule is incomplete")
            qb_assert(line_at(def, res.errors[0].start) == 1)
            qb_assert(line_text(def, res.errors[0].start) == "grammar <- 'x")
            delete res.grammar;
        })
    })
})
