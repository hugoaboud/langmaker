
#include "langmaker.h"

// The parser of a grammar, written by langmaker: do not edit.


using namespace langmaker;

namespace gsf {

  namespace {

    const syntax::Range GRAMMAR_RANGES[] = {
        { .from = 97, .to = 122 },
        { .from = 65, .to = 90 },
        { .from = 48, .to = 57 },
        { .from = 9, .to = 9 },
        { .from = 32, .to = 126 },
        { .from = 9, .to = 9 },
        { .from = 32, .to = 32 },
    };

    const syntax::Term GRAMMAR_TERMS[] = {
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 2, .to = 5 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 5, .to = 7 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 7, .to = 10 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 10, .to = 13 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ruleset", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "rule", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ast", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 16, .to = 19 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 19, .to = 21 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "prop", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 21, .to = 24 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 30, .to = 33 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ":", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "comment", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "root", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "[", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "]", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "<", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "comment", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 51, .to = 54 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 54, .to = 56 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ">", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "comment", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "case", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 56, .to = 59 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "", .ranges = nullptr, .range_count = 0, .from = 62, .to = 68 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "", .ranges = nullptr, .range_count = 0, .from = 68, .to = 72 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "(", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "cst", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ")", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ":", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "cst", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "", .ranges = nullptr, .range_count = 0, .from = 83, .to = 92 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "?", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "=", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "variant", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "comment", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "[", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "]", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "{", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "}", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "transform", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 94, .to = 98 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "|", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "transform", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "transformer", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "(", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "cst", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ")", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "op", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "node", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "reference", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "text_of", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "value_of", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "exists", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "choice", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "#", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ref", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "<", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "path", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ">", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 129, .to = 133 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ".", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "shaper", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "selector", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "{", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 140, .to = 143 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 143, .to = 149 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "}", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ":", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "cst", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 149, .to = 152 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "step", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 154, .to = 158 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ".", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "step", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "^", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "number", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "name", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "", .ranges = nullptr, .range_count = 0, .from = 164, .to = 170 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "[", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "number", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "]", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 172, .to = 175 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 175, .to = 182 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "letter", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "_", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "letter", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "digit", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "_", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "-", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 0, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 2, .range_count = 1, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONE_OR_N, .text = "digit", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "//", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = GRAMMAR_RANGES + 3, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "\r", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "\n", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "\r", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 5, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "comment", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
    };

    const syntax::Rule GRAMMAR_RULES[] = {
        { .name = "grammar", .from = 0, .to = 2, .is_macro = false },
        { .name = "rule", .from = 13, .to = 16, .is_macro = false },
        { .name = "ast", .from = 24, .to = 30, .is_macro = false },
        { .name = "root", .from = 33, .to = 38, .is_macro = false },
        { .name = "ruleset", .from = 38, .to = 51, .is_macro = false },
        { .name = "case", .from = 59, .to = 62, .is_macro = false },
        { .name = "prop", .from = 72, .to = 83, .is_macro = false },
        { .name = "variant", .from = 92, .to = 94, .is_macro = false },
        { .name = "transform", .from = 98, .to = 105, .is_macro = false },
        { .name = "transformer", .from = 105, .to = 110, .is_macro = false },
        { .name = "op", .from = 110, .to = 117, .is_macro = false },
        { .name = "node", .from = 117, .to = 120, .is_macro = false },
        { .name = "reference", .from = 120, .to = 127, .is_macro = false },
        { .name = "path", .from = 127, .to = 129, .is_macro = false },
        { .name = "cst", .from = 133, .to = 136, .is_macro = false },
        { .name = "shaper", .from = 136, .to = 140, .is_macro = false },
        { .name = "selector", .from = 152, .to = 154, .is_macro = false },
        { .name = "step", .from = 158, .to = 164, .is_macro = false },
        { .name = "name", .from = 170, .to = 172, .is_macro = false },
        { .name = "letter", .from = 182, .to = 183, .is_macro = false },
        { .name = "digit", .from = 183, .to = 184, .is_macro = false },
        { .name = "number", .from = 184, .to = 185, .is_macro = false },
        { .name = "comment", .from = 185, .to = 187, .is_macro = false },
        { .name = "eol", .from = 187, .to = 191, .is_macro = false },
        { .name = "ws", .from = 191, .to = 194, .is_macro = false },
    };

    const syntax::Grammar GRAMMAR = {
        .terms = GRAMMAR_TERMS,
        .rules = GRAMMAR_RULES,
        .rule_count = 25u,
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

namespace gsf {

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
    struct Prop;
    struct Variant;
    struct Transform;

    /** The rule `Grammar` of the gsf. */
    struct Grammar : Node {

        std::vector<Rule*> rules = {};
        Rule* root = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Rule` of the gsf. */
    struct Rule : Node {

        AST::Data name = {};
        std::vector<Prop*> props = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Prop` of the gsf. */
    struct Prop : Node {

        AST::Data key = {};
        AST::Data optional = {};
        std::vector<Variant*> entries = {};
        Variant* variant = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Variant` of the gsf. */
    struct Variant : Node {

        std::vector<Transform*> transforms = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    /** The rule `Transform` of the gsf. */
    struct Transform : Node {

        /** The branch of a cst node a `kind` names: */
        enum class Kind : uint8_t {
            OP = 0x00,
            NODE,
            REFERENCE,
        };

        static const char* kind_str(Kind value) {
            switch (value) {
                case Kind::OP: return "op";
                case Kind::NODE: return "node";
                case Kind::REFERENCE: return "reference";
            }
            return "";
        }

        Kind kind = {};
        AST::Data selector = {};
        AST::Data name = {};
        AST::Data reference = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;
    };

    inline const char* Grammar::kind_str() const { return "Grammar"; }

    inline void Grammar::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->rules) if (it != nullptr) it->collect_errors(out);
            if (this->root != nullptr) this->root->collect_errors(out);
        }

    inline std::string Grammar::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Grammar" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "rules" << ": " << this->rules.size() << " nodes\n";
            for (const auto* it : this->rules) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "root" << ":\n";
            if (this->root != nullptr) ss << this->root->to_str(file, depth + 1);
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
            ss << "," << "root" << "\":";
            ss << (this->root == nullptr ? "null" : this->root->to_json(file));
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Rule::kind_str() const { return "Rule"; }

    inline void Rule::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->props) if (it != nullptr) it->collect_errors(out);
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
            ss << "props" << ": " << this->props.size() << " nodes\n";
            for (const auto* it : this->props) if (it != nullptr) ss << it->to_str(file, depth + 1);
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
            ss << "," << "props" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->props.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->props[i] == nullptr ? "null" : this->props[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Prop::kind_str() const { return "Prop"; }

    inline void Prop::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->entries) if (it != nullptr) it->collect_errors(out);
            if (this->variant != nullptr) this->variant->collect_errors(out);
        }

    inline std::string Prop::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Prop" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "key" << ": ";
            switch (this->key.kind) {
                case AST::Data::NUMBER: ss << this->key.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->key.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->key.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "optional" << ": ";
            switch (this->optional.kind) {
                case AST::Data::NUMBER: ss << this->optional.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->optional.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->optional.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "entries" << ": " << this->entries.size() << " nodes\n";
            for (const auto* it : this->entries) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "variant" << ":\n";
            if (this->variant != nullptr) ss << this->variant->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Prop::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Prop" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "key" << "\":";
            ss << '"' << json_escape(this->key.text(file)) << '"';
            ss << "," << "optional" << "\":";
            ss << '"' << json_escape(this->optional.text(file)) << '"';
            ss << "," << "entries" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->entries.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->entries[i] == nullptr ? "null" : this->entries[i]->to_json(file));
            }
            ss << ']';
            ss << "," << "variant" << "\":";
            ss << (this->variant == nullptr ? "null" : this->variant->to_json(file));
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Variant::kind_str() const { return "Variant"; }

    inline void Variant::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->transforms) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string Variant::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Variant" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "transforms" << ": " << this->transforms.size() << " nodes\n";
            for (const auto* it : this->transforms) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Variant::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Variant" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "transforms" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->transforms.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->transforms[i] == nullptr ? "null" : this->transforms[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }
    inline const char* Transform::kind_str() const { return "Transform"; }

    inline void Transform::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
        }

    inline std::string Transform::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Transform" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "kind" << ": " << Transform::kind_str(this->kind) << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "selector" << ": ";
            switch (this->selector.kind) {
                case AST::Data::NUMBER: ss << this->selector.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->selector.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->selector.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "name" << ": ";
            switch (this->name.kind) {
                case AST::Data::NUMBER: ss << this->name.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->name.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->name.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "reference" << ": ";
            switch (this->reference.kind) {
                case AST::Data::NUMBER: ss << this->reference.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->reference.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->reference.text(file) << '"'; break;
            }
            ss << "\n";
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Transform::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Transform" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "kind" << "\":";
            ss << '"' << Transform::kind_str(this->kind) << '"';
            ss << "," << "selector" << "\":";
            ss << '"' << json_escape(this->selector.text(file)) << '"';
            ss << "," << "name" << "\":";
            ss << '"' << json_escape(this->name.text(file)) << '"';
            ss << "," << "reference" << "\":";
            ss << '"' << json_escape(this->reference.text(file)) << '"';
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
        Rule* build_Rule(const CST::Node& cst, const std::string& input);
        Prop* build_Prop(const CST::Node& cst, const std::string& input);
        Variant* build_Variant(const CST::Node& cst, const std::string& input);
        Transform* build_Transform(const CST::Node& cst, const std::string& input);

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

            // Grammar.root
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "ast", 0);
                found = by_rule(found, "root", 0);
                for (const auto* one : found) {
                    if (filled) break;
                    Rule* node = build_Rule(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->root = node;
                    filled = true;
                }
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
                found = by_rule(found, "ast", 0);
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->name = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Rule", "name" } });
            }

            // Rule.props
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "prop", 0);
                for (const auto* one : found) {
                    Prop* node = build_Prop(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->props.push_back(node);
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Rule", "props" } });
            }

            return out;
        }

        Prop* build_Prop(const CST::Node& cst, const std::string& input) {
            Prop* out = new Prop();
            out->start = cst.start;
            out->end = cst.end;

            // Prop.key
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->key = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Prop", "key" } });
            }

            // Prop.optional
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "prop", 0);
                found = by_rule(found, "name", 0);
                out->optional = as_flag(!found.empty());
                filled = true;
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Prop", "optional" } });
            }

            // Prop.entries
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "prop", 0);
                found = by_rule(found, "variant", 0);
                for (const auto* one : found) {
                    Variant* node = build_Variant(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->entries.push_back(node);
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Prop", "entries" } });
            }

            // Prop.variant
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "variant", 0);
                for (const auto* one : found) {
                    if (filled) break;
                    Variant* node = build_Variant(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->variant = node;
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Prop", "variant" } });
            }

            return out;
        }

        Variant* build_Variant(const CST::Node& cst, const std::string& input) {
            Variant* out = new Variant();
            out->start = cst.start;
            out->end = cst.end;

            // Variant.transforms
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "variant", 0);
                found = by_rule(found, "transform", 0);
                for (const auto* one : found) {
                    Transform* node = build_Transform(*one, input);
                    if (node == nullptr) continue;
                    node->parent = out;
                    out->transforms.push_back(node);
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Variant", "transforms" } });
            }

            return out;
        }

        Transform* build_Transform(const CST::Node& cst, const std::string& input) {
            Transform* out = new Transform();
            out->start = cst.start;
            out->end = cst.end;

            // Transform.kind
            {
                bool filled = false;
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "op", 0);
                    if (!found.empty()) {
                        out->kind = Transform::Kind::OP;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "node", 0);
                    if (!found.empty()) {
                        out->kind = Transform::Kind::NODE;
                        filled = true;
                    }
                }
                if (!filled) {
                    Nodes found = { &cst };
                    found = by_rule(found, "reference", 0);
                    if (!found.empty()) {
                        out->kind = Transform::Kind::REFERENCE;
                        filled = true;
                    }
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Transform", "kind" } });
            }

            // Transform.selector
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "transform", 0);
                found = by_rule(found, "cst", 0);
                found = by_rule(found, "selector", 0);
                if (!found.empty()) {
                    out->selector = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Transform", "selector" } });
            }

            // Transform.name
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "node", 0);
                found = by_rule(found, "name", 0);
                if (!found.empty()) {
                    out->name = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Transform", "name" } });
            }

            // Transform.reference
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "reference", 0);
                found = by_rule(found, "path", 0);
                if (!found.empty()) {
                    out->reference = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "Transform", "reference" } });
            }

            return out;
        }

    }

    /** The ast of a document, built out of the cst of it. */
    inline Grammar* parse(const CST::Node& cst, const std::string& input = "") {
        return build_Grammar(cst, input);
    }
}
