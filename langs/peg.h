
#include "langmaker.h"

// The parser of a grammar, written by langmaker: do not edit.


using namespace langmaker;

namespace peg {

  namespace {

    const syntax::Range GRAMMAR_RANGES[] = {
        { .from = 9, .to = 9 },
        { .from = 32, .to = 32 },
        { .from = 9, .to = 9 },
        { .from = 32, .to = 126 },
        { .from = 32, .to = 32 },
        { .from = 45, .to = 45 },
        { .from = 41, .to = 41 },
        { .from = 43, .to = 43 },
        { .from = 45, .to = 45 },
        { .from = 126, .to = 126 },
        { .from = 97, .to = 122 },
        { .from = 65, .to = 90 },
        { .from = 48, .to = 57 },
        { .from = 9, .to = 9 },
        { .from = 32, .to = 126 },
        { .from = 32, .to = 38 },
        { .from = 40, .to = 126 },
        { .from = 32, .to = 90 },
        { .from = 94, .to = 126 },
    };

    const syntax::Term GRAMMAR_TERMS[] = {
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "\r", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "\n", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "\r", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 0, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "comment", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "//", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = GRAMMAR_RANGES + 2, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "/*", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = GRAMMAR_RANGES + 4, .range_count = 6, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "*/", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "sequence", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 15, .to = 19 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "/", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "sequence", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 21, .to = 23 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONE_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 10, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "@", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "<-", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "alternatives", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "&", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "!", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 12, .range_count = 1, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 38, .to = 41 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 41, .to = 43 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "rule", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 43, .to = 46 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "?", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "*", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "+", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "predicate", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 54, .to = 63 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "modifier", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "literal", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "charmap", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "group", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "macro", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "\\", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 13, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "'", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 68, .to = 71 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "'", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "escape", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 15, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "[", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 74, .to = 77 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "]", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "escape", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 17, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 79, .to = 84 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 84, .to = 89 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "letter", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "_", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "digit", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "letter", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "_", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "digit", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "(", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "alternatives", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ")", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "@", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "{", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "", .ranges = nullptr, .range_count = 0, .from = 102, .to = 104 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "}", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "alternatives", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 104, .to = 108 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ",", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "alternatives", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
    };

    const syntax::Rule GRAMMAR_RULES[] = {
        { .name = "eol", .from = 0, .to = 4, .is_macro = false },
        { .name = "blank", .from = 4, .to = 7, .is_macro = false },
        { .name = "comment", .from = 7, .to = 13, .is_macro = false },
        { .name = "alternatives", .from = 13, .to = 15, .is_macro = false },
        { .name = "sequence", .from = 19, .to = 21, .is_macro = false },
        { .name = "letter", .from = 23, .to = 24, .is_macro = false },
        { .name = "rule", .from = 24, .to = 32, .is_macro = false },
        { .name = "predicate", .from = 32, .to = 35, .is_macro = false },
        { .name = "digit", .from = 35, .to = 36, .is_macro = false },
        { .name = "grammar", .from = 36, .to = 38, .is_macro = false },
        { .name = "modifier", .from = 46, .to = 51, .is_macro = false },
        { .name = "term", .from = 51, .to = 54, .is_macro = false },
        { .name = "escape", .from = 63, .to = 65, .is_macro = false },
        { .name = "literal", .from = 65, .to = 68, .is_macro = false },
        { .name = "charmap", .from = 71, .to = 74, .is_macro = false },
        { .name = "name", .from = 77, .to = 79, .is_macro = false },
        { .name = "group", .from = 89, .to = 94, .is_macro = false },
        { .name = "macro", .from = 94, .to = 102, .is_macro = false },
    };

    const syntax::Grammar GRAMMAR = {
        .terms = GRAMMAR_TERMS,
        .rules = GRAMMAR_RULES,
        .rule_count = 18u,
    };

  }
  /** The tables of the syntax of this parser, which a grammar of it is read with. */
  inline const syntax::Grammar& grammar() { return GRAMMAR; }
  inline const syntax::res_t parse(std::string input, syntax::Context context = {}) {
      return syntax::parse(GRAMMAR, std::move(input), std::move(context));
  }
}

// The ast of a document, written by langmaker: do not edit.


using namespace langmaker;

namespace peg {

    /** The base of every node of this ast. */
    struct Node : AST::node_t {
        virtual ~Node() = default;
        virtual const char* kind_str() const = 0;
        virtual void collect_errors(std::vector<err::AST::Error>& out) const = 0;
        virtual std::string to_str(std::string file, uint16_t depth = 0) const = 0;
        virtual std::string to_json(std::string file) const = 0;
    };

    struct Grammar;
    struct Rule;
    struct Term;

    /** The rule `Grammar` of the gsf. */
    struct Grammar : Node {

        std::vector<Rule*> rules = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Rule` of the gsf. */
    struct Rule : Node {

        AST::Data name = {};
        AST::Data is_macro = {};
        std::vector<Term*> terms = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Term` of the gsf. */
    struct Term : Node {

        AST::Data kind = {};
        AST::Data literal = {};
        AST::Data charmap = {};
        AST::Data predicate = {};
        AST::Data modifier = {};
        std::vector<Term*> terms = {};
        AST::Data macro = {};
        AST::Data rule = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    inline const char* Grammar::kind_str() const { return "Grammar"; }

    inline void Grammar::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->rules) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string Grammar::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Grammar" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "rules" << ": " << this->rules.size() << " nodes\n";
            for (const auto* it : this->rules) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Grammar::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Grammar" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "rules" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->rules.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->rules[i] == nullptr ? "null" : this->rules[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Rule::kind_str() const { return "Rule"; }

    inline void Rule::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->terms) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string Rule::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Rule" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "name" << ": ";
            switch (this->name.kind) {
                case AST::Data::NUMBER: ss << this->name.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->name.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->name.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "is_macro" << ": ";
            switch (this->is_macro.kind) {
                case AST::Data::NUMBER: ss << this->is_macro.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->is_macro.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->is_macro.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "terms" << ": " << this->terms.size() << " nodes\n";
            for (const auto* it : this->terms) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Rule::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Rule" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "name" << "\":";
            ss << '"' << json_escape(this->name.text(file)) << '"';
            ss << "," << "is_macro" << "\":";
            ss << '"' << json_escape(this->is_macro.text(file)) << '"';
            ss << "," << "terms" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->terms.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->terms[i] == nullptr ? "null" : this->terms[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Term::kind_str() const { return "Term"; }

    inline void Term::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->terms) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string Term::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Term" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "kind" << ": ";
            switch (this->kind.kind) {
                case AST::Data::NUMBER: ss << this->kind.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->kind.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->kind.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "literal" << ": ";
            switch (this->literal.kind) {
                case AST::Data::NUMBER: ss << this->literal.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->literal.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->literal.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "charmap" << ": ";
            switch (this->charmap.kind) {
                case AST::Data::NUMBER: ss << this->charmap.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->charmap.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->charmap.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "predicate" << ": ";
            switch (this->predicate.kind) {
                case AST::Data::NUMBER: ss << this->predicate.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->predicate.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->predicate.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "modifier" << ": ";
            switch (this->modifier.kind) {
                case AST::Data::NUMBER: ss << this->modifier.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->modifier.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->modifier.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "terms" << ": " << this->terms.size() << " nodes\n";
            for (const auto* it : this->terms) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "macro" << ": ";
            switch (this->macro.kind) {
                case AST::Data::NUMBER: ss << this->macro.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->macro.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->macro.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "rule" << ": ";
            switch (this->rule.kind) {
                case AST::Data::NUMBER: ss << this->rule.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->rule.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->rule.text(file) << '"'; break;
            }
            ss << "\n";
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Term::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Term" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "kind" << "\":";
            ss << '"' << json_escape(this->kind.text(file)) << '"';
            ss << "," << "literal" << "\":";
            ss << '"' << json_escape(this->literal.text(file)) << '"';
            ss << "," << "charmap" << "\":";
            ss << '"' << json_escape(this->charmap.text(file)) << '"';
            ss << "," << "predicate" << "\":";
            ss << '"' << json_escape(this->predicate.text(file)) << '"';
            ss << "," << "modifier" << "\":";
            ss << '"' << json_escape(this->modifier.text(file)) << '"';
            ss << "," << "terms" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->terms.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->terms[i] == nullptr ? "null" : this->terms[i]->to_json(file));
            }
            ss << ']';
            ss << "," << "macro" << "\":";
            ss << '"' << json_escape(this->macro.text(file)) << '"';
            ss << "," << "rule" << "\":";
            ss << '"' << json_escape(this->rule.text(file)) << '"';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    namespace {

        using Nodes = std::vector<const CST::Node*>;

        /** The nodes which are the rule, the n-th of them when one is named. */
        Nodes by_rule(Nodes from, const char* rule, const uint16_t index) {
            Nodes out = {};
            for (const auto* node : from) {
                uint16_t occurrence = index;
                for (const auto& it : node->children) {
                    if (it.rule != rule) continue;
                    if (index == 0) { out.push_back(&it); continue; }
                    if (occurrence-- > 0) continue;
                    out.push_back(&it);
                    break;
                }
            }
            return out;
        }

        /** The nodes of the group a rule writes as its n-th term. */
        Nodes by_group(Nodes from, const char* rule, const uint16_t term) {
            Nodes out = {};
            for (const auto* node : from) {
                if (node->rule != rule) continue;
                for (const auto& it : node->children) {
                    if (it.kind == CST::Node::Kind::GROUP && it.term == term) out.push_back(&it);
                }
            }
            return out;
        }

        /** The children of the nodes which are the n-th term of their rule. */
        Nodes by_index(Nodes from, const uint16_t term) {
            Nodes out = {};
            for (const auto* node : from) {
                for (const auto& it : node->children) {
                    if (it.term == term) out.push_back(&it);
                }
            }
            return out;
        }

        /** The parent of each node, which `^` names. */
        Nodes by_parent(Nodes from) {
            Nodes out = {};
            for (const auto* node : from) {
                if (node->parent != nullptr) out.push_back(node->parent);
            }
            return out;
        }

        /** What the text of a node reads as a value. */
        AST::Data as_text(const CST::Node& node) {
            AST::Data out = {};
            out.kind = AST::Data::STRING;
            out.start = node.start;
            out.end = node.end;
            return out;
        }

        AST::Data as_number(const CST::Node& node, const std::string& input) {
            AST::Data out = as_text(node);
            out.kind = AST::Data::NUMBER;
            for (uint32_t at = node.start; at < node.end && at < input.size(); at++) {
                const char ch = input[at];
                if (ch < '0' || ch > '9') continue;
                out.value.number = (out.value.number * 10) + (ch - '0');
            }
            return out;
        }

        AST::Data as_flag(const bool value) {
            AST::Data out = {};
            out.kind = AST::Data::BOOLEAN;
            out.value.boolean = value;
            return out;
        }

        AST::Data as_name(const char* name) {
            AST::Data out = {};
            out.kind = AST::Data::STRING;
            out.value.string = name;
            return out;
        }

        /** The key of a map entry: the text the key selector of the prop reads. */
        std::string key_of(const Nodes& found, const std::string& input) {
            if (found.empty()) return "";
            const CST::Node& node = *found.front();
            return node.end > node.start ? input.substr(node.start, node.end - node.start) : "";
        }

        // the rules of the gsf, built out of the cst of a document
        Grammar* build_Grammar(const CST::Node& cst, const std::string& input);
        Rule* build_Rule(const CST::Node& cst, const std::string& input);
        Term* build_Term(const CST::Node& cst, const std::string& input);

        Grammar* build_Grammar(const CST::Node& cst, const std::string& input) {
            Grammar* out = new Grammar();
            out->start = cst.start;
            out->end = cst.end;

            // Grammar.rules
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "rule", 0);
                for (const auto* one : found) {
                    Rule* node = build_Rule(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->rules.push_back(node);
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Grammar", "rules" } });
            }

            return out;
        }

        Rule* build_Rule(const CST::Node& cst, const std::string& input) {
            Rule* out = new Rule();
            out->start = cst.start;
            out->end = cst.end;

            // Rule.name
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->name = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Rule", "name" } });
            }

            // Rule.is_macro
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "predicate", 0);
                out->is_macro = as_flag(!found.empty());
                filled = true;
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Rule", "is_macro" } });
            }

            // Rule.terms
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "alternatives", 0);
                found = by_rule(found, "sequence", 0);
                found = by_rule(found, "term", 0);
                for (const auto* one : found) {
                    Term* node = build_Term(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->terms.push_back(node);
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Rule", "terms" } });
            }

            return out;
        }

        Term* build_Term(const CST::Node& cst, const std::string& input) {
            Term* out = new Term();
            out->start = cst.start;
            out->end = cst.end;

            // Term.kind
            {
                bool filled = false;
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "kind" } });
            }

            // Term.literal
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "literal", 0);
                if (!found.empty()) {
                    out->literal = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "literal" } });
            }

            // Term.charmap
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "charmap", 0);
                if (!found.empty()) {
                    out->charmap = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "charmap" } });
            }

            // Term.predicate
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "predicate", 0);
                if (!found.empty()) {
                    out->predicate = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "predicate" } });
            }

            // Term.modifier
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "modifier", 0);
                if (!found.empty()) {
                    out->modifier = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "modifier" } });
            }

            // Term.terms
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "group", 0);
                found = by_rule(found, "alternatives", 0);
                found = by_rule(found, "sequence", 0);
                found = by_rule(found, "term", 0);
                for (const auto* one : found) {
                    Term* node = build_Term(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->terms.push_back(node);
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "terms" } });
            }

            // Term.macro
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "macro", 0);
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->macro = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "macro" } });
            }

            // Term.rule
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->rule = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "rule" } });
            }

            return out;
        }

    }

    /** The ast of a document, built out of the cst of it. */
    inline Grammar* parse(const CST::Node& cst, const std::string& input = "") {
        return build_Grammar(cst, input);
    }
}
