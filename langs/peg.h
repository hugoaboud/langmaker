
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
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 12, .range_count = 1, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 35, .to = 38 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 38, .to = 40 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "rule", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 40, .to = 43 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "predicate", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 46, .to = 55 },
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
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 60, .to = 63 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "'", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "escape", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 15, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "[", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 66, .to = 69 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "]", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "escape", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 17, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 71, .to = 76 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 76, .to = 81 },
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
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "", .ranges = nullptr, .range_count = 0, .from = 94, .to = 96 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "}", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "alternatives", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 96, .to = 100 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ",", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "blank", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "alternatives", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "&", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "!", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "?", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "*", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "+", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "and", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "not", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "optional", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "zero_or_n", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "one_or_n", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
    };

    const syntax::Rule GRAMMAR_RULES[] = {
        { .name = "eol", .from = 0, .to = 4, .is_macro = false },
        { .name = "blank", .from = 4, .to = 7, .is_macro = false },
        { .name = "comment", .from = 7, .to = 13, .is_macro = false },
        { .name = "alternatives", .from = 13, .to = 15, .is_macro = false },
        { .name = "sequence", .from = 19, .to = 21, .is_macro = false },
        { .name = "letter", .from = 23, .to = 24, .is_macro = false },
        { .name = "rule", .from = 24, .to = 32, .is_macro = false },
        { .name = "digit", .from = 32, .to = 33, .is_macro = false },
        { .name = "grammar", .from = 33, .to = 35, .is_macro = false },
        { .name = "term", .from = 43, .to = 46, .is_macro = false },
        { .name = "escape", .from = 55, .to = 57, .is_macro = false },
        { .name = "literal", .from = 57, .to = 60, .is_macro = false },
        { .name = "charmap", .from = 63, .to = 66, .is_macro = false },
        { .name = "name", .from = 69, .to = 71, .is_macro = false },
        { .name = "group", .from = 81, .to = 86, .is_macro = false },
        { .name = "macro", .from = 86, .to = 94, .is_macro = false },
        { .name = "and", .from = 100, .to = 101, .is_macro = false },
        { .name = "not", .from = 101, .to = 102, .is_macro = false },
        { .name = "optional", .from = 102, .to = 103, .is_macro = false },
        { .name = "zero_or_n", .from = 103, .to = 104, .is_macro = false },
        { .name = "one_or_n", .from = 104, .to = 105, .is_macro = false },
        { .name = "predicate", .from = 105, .to = 108, .is_macro = false },
        { .name = "modifier", .from = 108, .to = 113, .is_macro = false },
    };

    const syntax::Grammar GRAMMAR = {
        .terms = GRAMMAR_TERMS,
        .rules = GRAMMAR_RULES,
        .rule_count = 23u,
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
    struct Definition;
    struct Literal;
    struct Charmap;
    struct Macro;
    struct Rule;
    struct Term;
    struct Content;

    /** The rule `Grammar` of the gsf. */
    struct Grammar : Node {

        std::vector<Definition*> rules = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Definition` of the gsf. */
    struct Definition : Node {

        AST::Data name = {};
        AST::Data is_macro = {};
        std::vector<Term*> terms = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Literal` of the gsf. */
    struct Literal : Node {

        AST::Data value = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Charmap` of the gsf. */
    struct Charmap : Node {

        AST::Data value = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Macro` of the gsf. */
    struct Macro : Node {

        AST::Data name = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Rule` of the gsf. */
    struct Rule : Node {

        AST::Data name = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Term` of the gsf. */
    struct Term : Node {

        /** The branch of a cst node a `kind` names: */
        enum class Kind : uint8_t {
            LITERAL = 0x00,
            CHARMAP,
            GROUP,
            MACRO,
            RULE,
        };

        static const char* kind_str(Kind value) {
            switch (value) {
                case Kind::LITERAL: return "literal";
                case Kind::CHARMAP: return "charmap";
                case Kind::GROUP: return "group";
                case Kind::MACRO: return "macro";
                case Kind::RULE: return "rule";
            }
            return "";
        }

        Kind kind = {};
        /** The branch of a cst node a `predicate` names: */
        enum class Predicate : uint8_t {
            NONE = 0x00,
            AND,
            NOT,
        };

        static const char* predicate_str(Predicate value) {
            switch (value) {
                case Predicate::NONE: return "none";
                case Predicate::AND: return "and";
                case Predicate::NOT: return "not";
            }
            return "";
        }

        Predicate predicate = {};
        /** The branch of a cst node a `modifier` names: */
        enum class Modifier : uint8_t {
            NONE = 0x00,
            OPTIONAL,
            ZERO_OR_N,
            ONE_OR_N,
        };

        static const char* modifier_str(Modifier value) {
            switch (value) {
                case Modifier::NONE: return "none";
                case Modifier::OPTIONAL: return "optional";
                case Modifier::ZERO_OR_N: return "zero_or_n";
                case Modifier::ONE_OR_N: return "one_or_n";
            }
            return "";
        }

        Modifier modifier = {};
        Node* content = {};
        std::vector<Term*> terms = {};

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
    inline const char* Definition::kind_str() const { return "Definition"; }

    inline void Definition::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->terms) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string Definition::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Definition" << " [" << this->start << ":" << this->end << "]\n";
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

    inline std::string Definition::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Definition" << '"';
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
    inline const char* Literal::kind_str() const { return "Literal"; }

    inline void Literal::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
        }

    inline std::string Literal::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Literal" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "value" << ": ";
            switch (this->value.kind) {
                case AST::Data::NUMBER: ss << this->value.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->value.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->value.text(file) << '"'; break;
            }
            ss << "\n";
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Literal::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Literal" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "value" << "\":";
            ss << '"' << json_escape(this->value.text(file)) << '"';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Charmap::kind_str() const { return "Charmap"; }

    inline void Charmap::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
        }

    inline std::string Charmap::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Charmap" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "value" << ": ";
            switch (this->value.kind) {
                case AST::Data::NUMBER: ss << this->value.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->value.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->value.text(file) << '"'; break;
            }
            ss << "\n";
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Charmap::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Charmap" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "value" << "\":";
            ss << '"' << json_escape(this->value.text(file)) << '"';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Macro::kind_str() const { return "Macro"; }

    inline void Macro::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
        }

    inline std::string Macro::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Macro" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "name" << ": ";
            switch (this->name.kind) {
                case AST::Data::NUMBER: ss << this->name.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->name.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->name.text(file) << '"'; break;
            }
            ss << "\n";
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Macro::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Macro" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "name" << "\":";
            ss << '"' << json_escape(this->name.text(file)) << '"';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Rule::kind_str() const { return "Rule"; }

    inline void Rule::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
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
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Term::kind_str() const { return "Term"; }

    inline void Term::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            if (this->content != nullptr) this->content->collect_errors(out);
            for (const auto* it : this->terms) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string Term::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Term" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "kind" << ": " << Term::kind_str(this->kind) << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "predicate" << ": " << Term::predicate_str(this->predicate) << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "modifier" << ": " << Term::modifier_str(this->modifier) << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "content" << ":\n";
            if (this->content != nullptr) ss << this->content->to_str(file, depth + 1);
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "terms" << ": " << this->terms.size() << " nodes\n";
            for (const auto* it : this->terms) if (it != nullptr) ss << it->to_str(file, depth + 1);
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
            ss << '"' << Term::kind_str(this->kind) << '"';
            ss << "," << "predicate" << "\":";
            ss << '"' << Term::predicate_str(this->predicate) << '"';
            ss << "," << "modifier" << "\":";
            ss << '"' << Term::modifier_str(this->modifier) << '"';
            ss << "," << "content" << "\":";
            ss << (this->content == nullptr ? "null" : this->content->to_json(file));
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
    namespace {

        using Nodes = std::vector<const CST::Node*>;

        /** The nodes which are the rule, the n-th of them when one is named. */
        void by_rule_in(Nodes& out, const CST::Node& node, const char* rule, const uint16_t index) {
            uint16_t occurrence = index;
            for (const auto& it : node.children) {
                if (it.kind == CST::Node::Kind::GROUP && it.rule != rule) { by_rule_in(out, it, rule, index); continue; }
                if (it.rule != rule) continue;
                if (index == 0) { out.push_back(&it); continue; }
                if (occurrence-- > 0) continue;
                out.push_back(&it);
                break;
            }
        }

        Nodes by_rule(Nodes from, const char* rule, const uint16_t index) {
            Nodes out = {};
            for (const auto* node : from) by_rule_in(out, *node, rule, index);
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
        Definition* build_Definition(const CST::Node& cst, const std::string& input);
        Literal* build_Literal(const CST::Node& cst, const std::string& input);
        Charmap* build_Charmap(const CST::Node& cst, const std::string& input);
        Macro* build_Macro(const CST::Node& cst, const std::string& input);
        Rule* build_Rule(const CST::Node& cst, const std::string& input);
        Term* build_Term(const CST::Node& cst, const std::string& input);
        Node* build_Content(const CST::Node& cst, const std::string& input);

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
                    Definition* node = build_Definition(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->rules.push_back(node);
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Grammar", "rules" } });
            }

            return out;
        }

        Definition* build_Definition(const CST::Node& cst, const std::string& input) {
            Definition* out = new Definition();
            out->start = cst.start;
            out->end = cst.end;

            // Definition.name
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->name = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Definition", "name" } });
            }

            // Definition.is_macro
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "predicate", 0);
                out->is_macro = as_flag(!found.empty());
                filled = true;
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Definition", "is_macro" } });
            }

            // Definition.terms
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
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Definition", "terms" } });
            }

            return out;
        }

        Literal* build_Literal(const CST::Node& cst, const std::string& input) {
            Literal* out = new Literal();
            out->start = cst.start;
            out->end = cst.end;

            // Literal.value
            {
                bool filled = false;
                Nodes found = { &cst };
                if (!found.empty()) {
                    out->value = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Literal", "value" } });
            }

            return out;
        }

        Charmap* build_Charmap(const CST::Node& cst, const std::string& input) {
            Charmap* out = new Charmap();
            out->start = cst.start;
            out->end = cst.end;

            // Charmap.value
            {
                bool filled = false;
                Nodes found = { &cst };
                if (!found.empty()) {
                    out->value = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Charmap", "value" } });
            }

            return out;
        }

        Macro* build_Macro(const CST::Node& cst, const std::string& input) {
            Macro* out = new Macro();
            out->start = cst.start;
            out->end = cst.end;

            // Macro.name
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "macro", 0);
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->name = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Macro", "name" } });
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

            return out;
        }

        Term* build_Term(const CST::Node& cst, const std::string& input) {
            Term* out = new Term();
            out->start = cst.start;
            out->end = cst.end;

            // Term.kind
            {
                bool filled = false;
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "literal", 0);
                    if (!found.empty()) {
                        out->kind = Term::Kind::LITERAL;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "charmap", 0);
                    if (!found.empty()) {
                        out->kind = Term::Kind::CHARMAP;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "group", 0);
                    if (!found.empty()) {
                        out->kind = Term::Kind::GROUP;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "macro", 0);
                    if (!found.empty()) {
                        out->kind = Term::Kind::MACRO;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "name", 0);
                    if (!found.empty()) {
                        out->kind = Term::Kind::RULE;
                        filled = true;
                    }
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "kind" } });
            }

            // Term.predicate
            {
                bool filled = false;
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "absent", 0);
                    if (!found.empty()) {
                        out->predicate = Term::Predicate::NONE;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "predicate", 0);
                    found = by_rule(found, "and", 0);
                    if (!found.empty()) {
                        out->predicate = Term::Predicate::AND;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "predicate", 0);
                    found = by_rule(found, "not", 0);
                    if (!found.empty()) {
                        out->predicate = Term::Predicate::NOT;
                        filled = true;
                    }
                }
            }

            // Term.modifier
            {
                bool filled = false;
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "absent", 0);
                    if (!found.empty()) {
                        out->modifier = Term::Modifier::NONE;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "modifier", 0);
                    found = by_rule(found, "optional", 0);
                    if (!found.empty()) {
                        out->modifier = Term::Modifier::OPTIONAL;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "modifier", 0);
                    found = by_rule(found, "zero_or_n", 0);
                    if (!found.empty()) {
                        out->modifier = Term::Modifier::ZERO_OR_N;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "modifier", 0);
                    found = by_rule(found, "one_or_n", 0);
                    if (!found.empty()) {
                        out->modifier = Term::Modifier::ONE_OR_N;
                        filled = true;
                    }
                }
            }

            // Term.content
            {
                bool filled = false;
                Nodes found = { &cst };
                for (const auto* one : found) {
                    if (filled) break;
                    Node* node = build_Content(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->content = node;
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Term", "content" } });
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
            }

            return out;
        }

        Node* build_Content(const CST::Node& cst, const std::string& input) {
            // Content -> Literal
            {
                Nodes mapped = { &cst };
                mapped = by_rule(mapped, "literal", 0);
                for (const auto* from : mapped) {
                    const CST::Node& cst_of_case = *from;
                    Node* node = build_Literal(cst_of_case, input);
                    if (node != nullptr) return node;
                }
            }

            // Content -> Charmap
            {
                Nodes mapped = { &cst };
                mapped = by_rule(mapped, "charmap", 0);
                for (const auto* from : mapped) {
                    const CST::Node& cst_of_case = *from;
                    Node* node = build_Charmap(cst_of_case, input);
                    if (node != nullptr) return node;
                }
            }

            // Content -> Macro
            {
                Nodes mapped = { &cst };
                mapped = by_rule(mapped, "macro", 0);
                for (const auto* from : mapped) {
                    const CST::Node& cst_of_case = *from;
                    Node* node = build_Macro(cst_of_case, input);
                    if (node != nullptr) return node;
                }
            }

            // Content -> Rule
            {
                Nodes mapped = { &cst };
                mapped = by_rule(mapped, "name", 0);
                for (const auto* from : mapped) {
                    const CST::Node& cst_of_case = *from;
                    Node* node = build_Rule(cst_of_case, input);
                    if (node != nullptr) return node;
                }
            }

            return nullptr;
        }

    }

    /** The ast of a document, built out of the cst of it. */
    inline Grammar* parse(const CST::Node& cst, const std::string& input = "") {
        return build_Grammar(cst, input);
    }
}
