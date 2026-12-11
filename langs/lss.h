#pragma once
#include <algorithm>

#include "langmaker.h"

// The parser of a grammar, write by langmaker: do not edit.


using namespace langmaker;

namespace lss {

  namespace {

    const syntax::Range GRAMMAR_RANGES[] = {
        { .from = 97, .to = 122 },
        { .from = 65, .to = 90 },
        { .from = 48, .to = 57 },
        { .from = 34, .to = 34 },
        { .from = 34, .to = 34 },
        { .from = 34, .to = 34 },
        { .from = 9, .to = 9 },
        { .from = 10, .to = 33 },
        { .from = 35, .to = 126 },
        { .from = 9, .to = 9 },
        { .from = 32, .to = 126 },
        { .from = 10, .to = 10 },
        { .from = 13, .to = 13 },
        { .from = 0, .to = 0 },
        { .from = 9, .to = 9 },
        { .from = 32, .to = 32 },
    };

    const syntax::Term GRAMMAR_TERMS[] = {
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONE_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 1, .to = 4 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "declaration", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "type_decl", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "modifier_decl", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "assign_decl", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "#", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "{", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "param", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "}", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "@", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "{", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "param", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "}", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "scope", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "{", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "assign_param", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "}", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ":", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "pvalue", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "assign_key", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ":", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "modifier", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "eol", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ref_selector", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "selector", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "quoted", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 60, .to = 62 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ".", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "ref", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "<", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = ">", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "semantics", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "regex", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "[", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "]", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::GROUP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONE_OR_N, .text = "", .ranges = nullptr, .range_count = 0, .from = 79, .to = 84 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "letter", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "number", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "spchar", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 0, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONE_OR_N, .text = "", .ranges = GRAMMAR_RANGES + 2, .range_count = 1, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "_", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "-", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "#", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "quoted", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHOICE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "term", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 3, .range_count = 1, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "qtext", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 4, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 6, .range_count = 3, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "/", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::LITERAL, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "/", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "text", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 9, .range_count = 2, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ZERO_OR_N, .text = "ws", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::RULE, .predicate = syntax::Term::NONE, .modifier = syntax::Term::OPTIONAL, .text = "comment", .ranges = nullptr, .range_count = 0, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 11, .range_count = 3, .from = 0, .to = 0 },
        { .kind = syntax::Term::CHARMAP, .predicate = syntax::Term::NONE, .modifier = syntax::Term::ONCE, .text = "", .ranges = GRAMMAR_RANGES + 14, .range_count = 2, .from = 0, .to = 0 },
    };

    const syntax::Rule GRAMMAR_RULES[] = {
        { .name = "grammar", .from = 0, .to = 1, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "declaration", .from = 4, .to = 9, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "type_decl", .from = 9, .to = 19, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "modifier_decl", .from = 19, .to = 29, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "assign_decl", .from = 29, .to = 38, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "param", .from = 38, .to = 45, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "assign_param", .from = 45, .to = 53, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "assign_key", .from = 53, .to = 58, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "selector", .from = 58, .to = 60, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "ref_selector", .from = 62, .to = 69, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "scope", .from = 69, .to = 72, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "modifier", .from = 72, .to = 78, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "term", .from = 78, .to = 79, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "letter", .from = 84, .to = 85, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "number", .from = 85, .to = 86, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "spchar", .from = 86, .to = 91, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "pvalue", .from = 91, .to = 94, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "quoted", .from = 94, .to = 97, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "qtext", .from = 97, .to = 98, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "comment", .from = 98, .to = 101, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "text", .from = 101, .to = 102, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "eol", .from = 102, .to = 105, .is_macro = false, .is_stack = false, .root_permanent = false },
        { .name = "ws", .from = 105, .to = 106, .is_macro = false, .is_stack = false, .root_permanent = false },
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

namespace lss {

    namespace {

        /** The json of a value a prop holds: what it is, where it was read,
            and the text of it. A reference says it is one, so a reader of the
            json of a tree finds the node it names. */
        inline std::string data_json(const char* kind, const uint32_t start, const uint32_t end, std::string text) {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << kind << "\",\"start\":" << start;
            ss << ",\"end\":" << end << ",\"text\":\"" << json_escape(text) << "\"}";
            return ss.str();
        }

        /** The json of a value a prop holds, as what it is. */
        inline void value_json(std::ostringstream& ss, const AST::Data& data, const std::string& file) {
            switch (data.kind) {
                case AST::Data::STRING:
                    if (data.value.string != nullptr && data.start == data.end) { ss << '"' << json_escape(data.value.string) << '"'; break; }
                    ss << data_json("text", data.start, data.end, data.text(file));
                    break;
                case AST::Data::REF:
                    ss << AST::ref_json(data.value.string, data.start, data.end, data.text(file));
                    break;
                case AST::Data::NUMBER: ss << data.value.number; break;
                case AST::Data::BOOLEAN: ss << (data.value.boolean ? "true" : "false"); break;
            }
        }
    }

    /** The base of every node of this ast. */
    struct Node : AST::node_t {
        virtual ~Node() = default;
        virtual const char* kind_str() const = 0;
        virtual void collect_errors(std::vector<err::AST::Error>& out) const = 0;
        virtual std::string to_str(std::string file, uint16_t depth = 0) const = 0;
        virtual std::string to_json(std::string file) const = 0;
        virtual void destroy() const = 0;
        virtual void check(semantics::Checker& checker) const = 0;

        /** The node a prop of this node holds, which an ast path reads. */
        virtual const Node* ast_prop(const char*) const { return nullptr; }

        /** The text a prop of this node holds, which an ast path reads. */
        virtual bool ast_text(const char*, const std::string&, std::string&) const { return false; }
    };

    namespace {

        // the ast expressions of the gsf, read on the nodes above the one they build
        const semantics::AstTerm AST_TERMS[4] = {
            { .kind = semantics::AstTerm::PROP, .key = "TypeDecl" },
            { .kind = semantics::AstTerm::PROP, .key = "name" },
            { .kind = semantics::AstTerm::PROP, .key = "ModifierDecl" },
            { .kind = semantics::AstTerm::PROP, .key = "name" },
        };

        const semantics::AstCondition AST_CONDITIONS[2] = {
            { .kind = semantics::AstCondition::EXISTS, .from = 0, .to = 2 },
            { .kind = semantics::AstCondition::EXISTS, .from = 2, .to = 4 },
        };

        /** What a path of an ast expression read: a node of the ast, or a
            text a prop of one holds. */
        struct AstValue {
            const Node* node = nullptr;
            std::string text = {};
            bool is_text = false;
        };

        /** The text of a value a prop holds, without the spaces around it. */
        std::string ast_trimmed(const std::string& text) {
            const size_t from = text.find_first_not_of(" \t\r\n");
            if (from == std::string::npos) return "";
            const size_t to = text.find_last_not_of(" \t\r\n");
            return text.substr(from, to - from + 1);
        }

        /** What a term of an ast path reads, out of what the term before it read. */
        void ast_step(const semantics::AstTerm& term, const AstValue& from, std::vector<AstValue>& out, const std::string& input) {
            switch (term.kind) {
                case semantics::AstTerm::PARENT:
                    if (from.node != nullptr && from.node->parent != nullptr) out.push_back({ .node = static_cast<const Node*>(from.node->parent) });
                    return;
                case semantics::AstTerm::ANCESTOR:
                    for (const AST::node_t* at = from.node == nullptr ? nullptr : from.node->parent; at != nullptr; at = at->parent) {
                        out.push_back({ .node = static_cast<const Node*>(at) });
                    }
                    return;
                case semantics::AstTerm::SELF: out.push_back(from); return;
                case semantics::AstTerm::PROP: {
                    if (from.node == nullptr || from.is_text) return;
                    if (const Node* node = from.node->ast_prop(term.key)) { out.push_back({ .node = node }); return; }
                    std::string text = {};
                    if (from.node->ast_text(term.key, input, text)) out.push_back({ .text = std::move(text), .is_text = true });
                    return;
                }
            }
        }

        /** Whether a comparison holds for one value a path read. */
        bool ast_holds(const semantics::AstCondition& condition, const AstValue& value, const std::string& input, const std::string& cst) {
            if (condition.right == semantics::AstCondition::RULE) {
                if (value.node == nullptr) return false;
                return std::string(value.node->kind_str()) == condition.value;
            }
            if (condition.right == semantics::AstCondition::ENUM) {
                return value.is_text && ast_trimmed(value.text) == condition.value;
            }
            const std::string text = value.is_text ? value.text : value.node == nullptr ? std::string() : value.node->text(input);
            return ast_trimmed(text) == (condition.right == semantics::AstCondition::CST ? ast_trimmed(cst) : condition.value);
        }

        /** Whether one comparison of an ast expression holds for what its path read. */
        bool ast_test(const semantics::AstCondition& condition, const Node* caller, const std::string& input, const std::vector<std::string>* cst_values, size_t& cst_at) {
            std::vector<AstValue> path = {};
            if (caller != nullptr) path.push_back({ .node = caller });
            for (uint32_t at = condition.from; at < condition.to && !path.empty(); at++) {
                std::vector<AstValue> next = {};
                for (const auto& it : path) ast_step(AST_TERMS[at], it, next, input);
                path.swap(next);
            }
            if (condition.kind == semantics::AstCondition::EXISTS) return !path.empty();
            std::string cst = {};
            if (condition.right == semantics::AstCondition::CST) {
                if (cst_values != nullptr && cst_at < cst_values->size()) cst = (*cst_values)[cst_at];
                cst_at++;
            }
            for (const auto& it : path) {
                if (ast_holds(condition, it, input, cst)) return condition.op == semantics::AstCondition::EQ;
            }
            return condition.op == semantics::AstCondition::NEQ;
        }

        /** Whether the ast expression of a case holds for the node which called it. */
        bool ast_expression(const uint32_t from, const uint32_t to, const Node* caller, const std::string& input, const std::vector<std::string>* cst_values = nullptr) {
            std::vector<bool> held = {};
            size_t cst_at = 0;
            for (uint32_t at = from; at < to; at++) {
                const semantics::AstCondition& condition = AST_CONDITIONS[at];
                if (condition.kind == semantics::AstCondition::TEST || condition.kind == semantics::AstCondition::EXISTS) { held.push_back(ast_test(condition, caller, input, cst_values, cst_at)); continue; }
                if (held.size() < 2) return false;
                const bool right = held.back(); held.pop_back();
                const bool left = held.back(); held.pop_back();
                held.push_back(condition.kind == semantics::AstCondition::AND ? left && right : left || right);
            }
            return !held.empty() && held.back();
        }

    }

    struct Grammar;
    struct TypeDecl;
    struct ModifierDecl;
    struct AssignDecl;
    struct TypeParam;
    struct ModifierParam;
    struct AssignParam;
    struct Declaration;

    /** The rule `Grammar` of the gsf. */
    struct Grammar : Node {

        std::vector<Node*> declarations = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;

        void destroy() const override;

        void check(semantics::Checker& checker) const override;

        const Node* ast_prop(const char* key) const override;

        bool ast_text(const char* key, const std::string& input, std::string& out) const override;
    };

    /** The rule `TypeDecl` of the gsf. */
    struct TypeDecl : Node {

        AST::Data name = {};
        std::vector<TypeParam*> params = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;

        void destroy() const override;

        void check(semantics::Checker& checker) const override;

        const Node* ast_prop(const char* key) const override;

        bool ast_text(const char* key, const std::string& input, std::string& out) const override;
    };

    /** The rule `ModifierDecl` of the gsf. */
    struct ModifierDecl : Node {

        AST::Data name = {};
        std::vector<ModifierParam*> params = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;

        void destroy() const override;

        void check(semantics::Checker& checker) const override;

        const Node* ast_prop(const char* key) const override;

        bool ast_text(const char* key, const std::string& input, std::string& out) const override;
    };

    /** The rule `AssignDecl` of the gsf. */
    struct AssignDecl : Node {

        AST::Data scope = {};
        std::vector<AssignParam*> params = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;

        void destroy() const override;

        void check(semantics::Checker& checker) const override;

        const Node* ast_prop(const char* key) const override;

        bool ast_text(const char* key, const std::string& input, std::string& out) const override;
    };

    /** The rule `TypeParam` of the gsf. */
    struct TypeParam : Node {

        AST::Data key = {};
        AST::Data value = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;

        void destroy() const override;

        void check(semantics::Checker& checker) const override;

        const Node* ast_prop(const char* key) const override;

        bool ast_text(const char* key, const std::string& input, std::string& out) const override;
    };

    /** The rule `ModifierParam` of the gsf. */
    struct ModifierParam : Node {

        AST::Data key = {};
        AST::Data value = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;

        void destroy() const override;

        void check(semantics::Checker& checker) const override;

        const Node* ast_prop(const char* key) const override;

        bool ast_text(const char* key, const std::string& input, std::string& out) const override;
    };

    /** The rule `AssignParam` of the gsf. */
    struct AssignParam : Node {

        AST::Data key = {};
        AST::Data type = {};
        std::vector<AST::Data> modifiers = {};

        const char* kind_str() const override;

        void collect_errors(std::vector<err::AST::Error>& out) const override;

        std::string to_str(std::string file, uint16_t depth = 0) const override;

        std::string to_json(std::string file) const override;

        void destroy() const override;

        void check(semantics::Checker& checker) const override;

        const Node* ast_prop(const char* key) const override;

        bool ast_text(const char* key, const std::string& input, std::string& out) const override;
    };

    inline const char* Grammar::kind_str() const { return "Grammar"; }

    inline void Grammar::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->declarations) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string Grammar::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "Grammar" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "declarations" << ": " << this->declarations.size() << " nodes\n";
            for (const auto* it : this->declarations) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string Grammar::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "Grammar" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "\"" << "declarations" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->declarations.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->declarations[i] == nullptr ? "null" : this->declarations[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }

    inline void Grammar::check(semantics::Checker& checker) const {
            checker.named("Grammar", "", checker.text_of(this->start, this->end));
            for (const auto* it : this->declarations) if (it != nullptr) it->check(checker);
        }
    inline const Node* Grammar::ast_prop(const char* key) const {
        return nullptr;
    }

    inline bool Grammar::ast_text(const char* key, const std::string& input, std::string& out) const {
        return false;
    }

    inline const char* TypeDecl::kind_str() const { return "TypeDecl"; }

    inline void TypeDecl::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->params) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string TypeDecl::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "TypeDecl" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "name" << ": ";
            switch (this->name.kind) {
                case AST::Data::NUMBER: ss << this->name.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->name.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->name.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "params" << ": " << this->params.size() << " nodes\n";
            for (const auto* it : this->params) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string TypeDecl::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "TypeDecl" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "\"" << "name" << "\":";
            value_json(ss, this->name, file);
            ss << "," << "\"" << "params" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->params.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->params[i] == nullptr ? "null" : this->params[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }

    inline void TypeDecl::check(semantics::Checker& checker) const {
            checker.named("TypeDecl", "", checker.text_of(this->start, this->end));
            if (this->name.kind == AST::Data::STRING) checker.named("TypeDecl", "name", checker.text_of(this->name.start, this->name.end));
            for (const auto* it : this->params) if (it != nullptr) it->check(checker);
        }
    inline const Node* TypeDecl::ast_prop(const char* key) const {
        return nullptr;
    }

    inline bool TypeDecl::ast_text(const char* key, const std::string& input, std::string& out) const {
        if (std::string(key) == "name") {
            if (this->name.kind != AST::Data::STRING) return false;
            out = this->name.text(input);
            return true;
        }
        return false;
    }

    inline const char* ModifierDecl::kind_str() const { return "ModifierDecl"; }

    inline void ModifierDecl::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->params) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string ModifierDecl::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "ModifierDecl" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "name" << ": ";
            switch (this->name.kind) {
                case AST::Data::NUMBER: ss << this->name.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->name.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->name.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "params" << ": " << this->params.size() << " nodes\n";
            for (const auto* it : this->params) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string ModifierDecl::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "ModifierDecl" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "\"" << "name" << "\":";
            value_json(ss, this->name, file);
            ss << "," << "\"" << "params" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->params.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->params[i] == nullptr ? "null" : this->params[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }

    inline void ModifierDecl::check(semantics::Checker& checker) const {
            checker.named("ModifierDecl", "", checker.text_of(this->start, this->end));
            if (this->name.kind == AST::Data::STRING) checker.named("ModifierDecl", "name", checker.text_of(this->name.start, this->name.end));
            for (const auto* it : this->params) if (it != nullptr) it->check(checker);
        }
    inline const Node* ModifierDecl::ast_prop(const char* key) const {
        return nullptr;
    }

    inline bool ModifierDecl::ast_text(const char* key, const std::string& input, std::string& out) const {
        if (std::string(key) == "name") {
            if (this->name.kind != AST::Data::STRING) return false;
            out = this->name.text(input);
            return true;
        }
        return false;
    }

    inline const char* AssignDecl::kind_str() const { return "AssignDecl"; }

    inline void AssignDecl::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto* it : this->params) if (it != nullptr) it->collect_errors(out);
        }

    inline std::string AssignDecl::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "AssignDecl" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "scope" << ": ";
            switch (this->scope.kind) {
                case AST::Data::NUMBER: ss << this->scope.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->scope.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->scope.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "params" << ": " << this->params.size() << " nodes\n";
            for (const auto* it : this->params) if (it != nullptr) ss << it->to_str(file, depth + 1);
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string AssignDecl::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "AssignDecl" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "\"" << "scope" << "\":";
            value_json(ss, this->scope, file);
            ss << "," << "\"" << "params" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->params.size(); i++) {
                if (i > 0) ss << ',';
                ss << (this->params[i] == nullptr ? "null" : this->params[i]->to_json(file));
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }

    inline void AssignDecl::check(semantics::Checker& checker) const {
            checker.named("AssignDecl", "", checker.text_of(this->start, this->end));
            if (this->scope.kind == AST::Data::STRING) checker.named("AssignDecl", "scope", checker.text_of(this->scope.start, this->scope.end));
            for (const auto* it : this->params) if (it != nullptr) it->check(checker);
        }
    inline const Node* AssignDecl::ast_prop(const char* key) const {
        return nullptr;
    }

    inline bool AssignDecl::ast_text(const char* key, const std::string& input, std::string& out) const {
        if (std::string(key) == "scope") {
            if (this->scope.kind != AST::Data::STRING) return false;
            out = this->scope.text(input);
            return true;
        }
        return false;
    }

    inline const char* TypeParam::kind_str() const { return "TypeParam"; }

    inline void TypeParam::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
        }

    inline std::string TypeParam::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "TypeParam" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "key" << ": ";
            switch (this->key.kind) {
                case AST::Data::NUMBER: ss << this->key.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->key.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->key.text(file) << '"'; break;
            }
            ss << "\n";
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

    inline std::string TypeParam::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "TypeParam" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "\"" << "key" << "\":";
            value_json(ss, this->key, file);
            ss << "," << "\"" << "value" << "\":";
            value_json(ss, this->value, file);
            ss << '}';
            ss << '}';
            return ss.str();
        }

    inline void TypeParam::check(semantics::Checker& checker) const {
            checker.named("TypeParam", "", checker.text_of(this->start, this->end));
            if (this->key.kind == AST::Data::STRING) checker.named("TypeParam", "key", checker.text_of(this->key.start, this->key.end));
            if (this->value.kind == AST::Data::STRING) checker.named("TypeParam", "value", checker.text_of(this->value.start, this->value.end));
        }
    inline const Node* TypeParam::ast_prop(const char* key) const {
        return nullptr;
    }

    inline bool TypeParam::ast_text(const char* key, const std::string& input, std::string& out) const {
        if (std::string(key) == "key") {
            if (this->key.kind != AST::Data::STRING) return false;
            out = this->key.text(input);
            return true;
        }
        if (std::string(key) == "value") {
            if (this->value.kind != AST::Data::STRING) return false;
            out = this->value.text(input);
            return true;
        }
        return false;
    }

    inline const char* ModifierParam::kind_str() const { return "ModifierParam"; }

    inline void ModifierParam::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
        }

    inline std::string ModifierParam::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "ModifierParam" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "key" << ": ";
            switch (this->key.kind) {
                case AST::Data::NUMBER: ss << this->key.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->key.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->key.text(file) << '"'; break;
            }
            ss << "\n";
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

    inline std::string ModifierParam::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "ModifierParam" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "\"" << "key" << "\":";
            value_json(ss, this->key, file);
            ss << "," << "\"" << "value" << "\":";
            value_json(ss, this->value, file);
            ss << '}';
            ss << '}';
            return ss.str();
        }

    inline void ModifierParam::check(semantics::Checker& checker) const {
            checker.named("ModifierParam", "", checker.text_of(this->start, this->end));
            if (this->key.kind == AST::Data::STRING) checker.named("ModifierParam", "key", checker.text_of(this->key.start, this->key.end));
            if (this->value.kind == AST::Data::STRING) checker.named("ModifierParam", "value", checker.text_of(this->value.start, this->value.end));
        }
    inline const Node* ModifierParam::ast_prop(const char* key) const {
        return nullptr;
    }

    inline bool ModifierParam::ast_text(const char* key, const std::string& input, std::string& out) const {
        if (std::string(key) == "key") {
            if (this->key.kind != AST::Data::STRING) return false;
            out = this->key.text(input);
            return true;
        }
        if (std::string(key) == "value") {
            if (this->value.kind != AST::Data::STRING) return false;
            out = this->value.text(input);
            return true;
        }
        return false;
    }

    inline const char* AssignParam::kind_str() const { return "AssignParam"; }

    inline void AssignParam::collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
        }

    inline std::string AssignParam::to_str(std::string file, uint16_t depth) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << "AssignParam" << " [" << this->start << ":" << this->end << "]\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "key" << ": ";
            switch (this->key.kind) {
                case AST::Data::NUMBER: ss << this->key.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->key.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->key.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "type" << ": ";
            switch (this->type.kind) {
                case AST::Data::NUMBER: ss << this->type.value.number; break;
                case AST::Data::BOOLEAN: ss << (this->type.value.boolean ? "true" : "false"); break;
                default: ss << '"' << this->type.text(file) << '"'; break;
            }
            ss << "\n";
            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
            ss << "modifiers" << ": " << this->modifiers.size() << " values\n";
            for (const auto& it : this->modifiers) { for (uint16_t i = 0; i < depth + 1; i++) ss << " "; ss << it.text(file) << "\n"; }
            for (const auto& it : this->errors) ss << it.code_str() << ": " << it.message() << "\n";
            return ss.str();
        }

    inline std::string AssignParam::to_json(std::string file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << "AssignParam" << '"';
            ss << ",\"start\":" << this->start << ",\"end\":" << this->end;
            ss << ",\"text\":\"" << json_escape(AST::node_t::text(file)) << '"';
            ss << ",\"props\":{";
            ss << "" << "\"" << "key" << "\":";
            value_json(ss, this->key, file);
            ss << "," << "\"" << "type" << "\":";
            value_json(ss, this->type, file);
            ss << "," << "\"" << "modifiers" << "\":";
            ss << '[';
            for (size_t i = 0; i < this->modifiers.size(); i++) {
                if (i > 0) ss << ',';
                value_json(ss, this->modifiers[i], file);
            }
            ss << ']';
            ss << '}';
            ss << '}';
            return ss.str();
        }

    inline void AssignParam::check(semantics::Checker& checker) const {
            checker.named("AssignParam", "", checker.text_of(this->start, this->end));
            if (this->key.kind == AST::Data::STRING) checker.named("AssignParam", "key", checker.text_of(this->key.start, this->key.end));
            checker.reference(this->type, ast_expression(0, 1, this, checker.input, &this->type.cst));
            for (const auto& it : this->modifiers) checker.reference(it, ast_expression(1, 2, this, checker.input, &it.cst));
        }
    inline const Node* AssignParam::ast_prop(const char* key) const {
        return nullptr;
    }

    inline bool AssignParam::ast_text(const char* key, const std::string& input, std::string& out) const {
        if (std::string(key) == "key") {
            if (this->key.kind != AST::Data::STRING) return false;
            out = this->key.text(input);
            return true;
        }
        if (std::string(key) == "type") {
            if (this->type.kind != AST::Data::STRING) return false;
            out = this->type.text(input);
            return true;
        }
        return false;
    }

    inline void Grammar::destroy() const {
        for (const auto* it : this->declarations) if (it != nullptr) it->destroy();
        delete this;
    }

    inline void TypeDecl::destroy() const {
        for (const auto* it : this->params) if (it != nullptr) it->destroy();
        delete this;
    }

    inline void ModifierDecl::destroy() const {
        for (const auto* it : this->params) if (it != nullptr) it->destroy();
        delete this;
    }

    inline void AssignDecl::destroy() const {
        for (const auto* it : this->params) if (it != nullptr) it->destroy();
        delete this;
    }

    inline void TypeParam::destroy() const {
        delete this;
    }

    inline void ModifierParam::destroy() const {
        delete this;
    }

    inline void AssignParam::destroy() const {
        delete this;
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

        /** The nodes in the order the cst holds them, which a list of what
            every alternative of a selector read is held in. */
        Nodes by_position(Nodes nodes) {
            std::stable_sort(nodes.begin(), nodes.end(), [](const CST::Node* one, const CST::Node* other) {
                return one->start < other->start;
            });
            return nodes;
        }

        /** What the text of a node reads as a value. */
        AST::Data as_text(const CST::Node& node) {
            AST::Data out = {};
            out.kind = AST::Data::STRING;
            out.start = node.start;
            out.end = node.end;
            return out;
        }

        /** What the text of a node reads as a value, when it is a reference to
            a node of the rule the path names. */
        AST::Data as_ref(const char* path, const CST::Node& node) {
            AST::Data out = as_text(node);
            out.kind = AST::Data::REF;
            out.value.string = path;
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
        Grammar* build_Grammar(const CST::Node& cst, const std::string& input, Node* parent = nullptr);
        TypeDecl* build_TypeDecl(const CST::Node& cst, const std::string& input, Node* parent = nullptr);
        ModifierDecl* build_ModifierDecl(const CST::Node& cst, const std::string& input, Node* parent = nullptr);
        AssignDecl* build_AssignDecl(const CST::Node& cst, const std::string& input, Node* parent = nullptr);
        TypeParam* build_TypeParam(const CST::Node& cst, const std::string& input, Node* parent = nullptr);
        ModifierParam* build_ModifierParam(const CST::Node& cst, const std::string& input, Node* parent = nullptr);
        AssignParam* build_AssignParam(const CST::Node& cst, const std::string& input, Node* parent = nullptr);
        Node* build_Declaration(const CST::Node& cst, const std::string& input, Node* parent = nullptr);

        Grammar* build_Grammar(const CST::Node& cst, const std::string& input, Node* parent) {
            Grammar* out = new Grammar();
            out->start = cst.start;
            out->end = cst.end;
            out->parent = parent;

            // Grammar.declarations
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_group(found, "grammar", 0);
                for (const auto* one : found) {
                    Node* node = build_Declaration(*one, input, out);
                    if (node == nullptr) continue;
                    out->declarations.push_back(node);
                    filled = true;
                }
            }

            return out;
        }

        TypeDecl* build_TypeDecl(const CST::Node& cst, const std::string& input, Node* parent) {
            TypeDecl* out = new TypeDecl();
            out->start = cst.start;
            out->end = cst.end;
            out->parent = parent;

            // TypeDecl.name
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 1);
                if (!found.empty()) {
                    out->name = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "TypeDecl", "name" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            // TypeDecl.params
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 6);
                for (const auto* one : found) {
                    TypeParam* node = build_TypeParam(*one, input, out);
                    if (node == nullptr) continue;
                    out->params.push_back(node);
                    filled = true;
                }
            }

            return out;
        }

        ModifierDecl* build_ModifierDecl(const CST::Node& cst, const std::string& input, Node* parent) {
            ModifierDecl* out = new ModifierDecl();
            out->start = cst.start;
            out->end = cst.end;
            out->parent = parent;

            // ModifierDecl.name
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 1);
                if (!found.empty()) {
                    out->name = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "ModifierDecl", "name" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            // ModifierDecl.params
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 6);
                for (const auto* one : found) {
                    ModifierParam* node = build_ModifierParam(*one, input, out);
                    if (node == nullptr) continue;
                    out->params.push_back(node);
                    filled = true;
                }
            }

            return out;
        }

        AssignDecl* build_AssignDecl(const CST::Node& cst, const std::string& input, Node* parent) {
            AssignDecl* out = new AssignDecl();
            out->start = cst.start;
            out->end = cst.end;
            out->parent = parent;

            // AssignDecl.scope
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "scope", 0);
                if (!found.empty()) {
                    out->scope = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "AssignDecl", "scope" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            // AssignDecl.params
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 5);
                for (const auto* one : found) {
                    AssignParam* node = build_AssignParam(*one, input, out);
                    if (node == nullptr) continue;
                    out->params.push_back(node);
                    filled = true;
                }
            }

            return out;
        }

        TypeParam* build_TypeParam(const CST::Node& cst, const std::string& input, Node* parent) {
            TypeParam* out = new TypeParam();
            out->start = cst.start;
            out->end = cst.end;
            out->parent = parent;

            // TypeParam.key
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 1);
                if (!found.empty()) {
                    out->key = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "TypeParam", "key" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            // TypeParam.value
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 5);
                if (!found.empty()) {
                    out->value = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "TypeParam", "value" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            return out;
        }

        ModifierParam* build_ModifierParam(const CST::Node& cst, const std::string& input, Node* parent) {
            ModifierParam* out = new ModifierParam();
            out->start = cst.start;
            out->end = cst.end;
            out->parent = parent;

            // ModifierParam.key
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 1);
                if (!found.empty()) {
                    out->key = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "ModifierParam", "key" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            // ModifierParam.value
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 5);
                if (!found.empty()) {
                    out->value = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "ModifierParam", "value" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            return out;
        }

        AssignParam* build_AssignParam(const CST::Node& cst, const std::string& input, Node* parent) {
            AssignParam* out = new AssignParam();
            out->start = cst.start;
            out->end = cst.end;
            out->parent = parent;

            // AssignParam.key
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 1);
                if (!found.empty()) {
                    out->key = as_text(*found.front());
                    filled = true;
                }
                if (!filled) out->errors.push_back({ .code = err::AST::MISSING_PROP, .refs = { "AssignParam", "key" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });
            }

            // AssignParam.type
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_index(found, 5);
                if (!found.empty()) {
                    out->type = as_ref("TypeDecl.name", *found.front());
                    std::vector<std::string> cst_values_0 = {};
                    out->type.cst = std::move(cst_values_0);
                    filled = true;
                }
            }

            // AssignParam.modifiers
            {
                bool filled = false;
                Nodes found = { &cst };
                found = by_rule(found, "modifier", 0);
                found = by_index(found, 3);
                for (const auto* one : found) {
                    AST::Data value = as_ref("ModifierDecl.name", *one);
                    std::vector<std::string> cst_values_1 = {};
                    value.cst = std::move(cst_values_1);
                    out->modifiers.push_back(std::move(value));
                    filled = true;
                }
            }

            return out;
        }

        Node* build_Declaration(const CST::Node& cst, const std::string& input, Node* parent) {
            // Declaration -> TypeDecl
            {
                {
                    const CST::Node& cst_of_case = cst;
                    {
                        Nodes read = { &cst };
                        read = by_rule(read, "declaration", 0);
                        read = by_rule(read, "type_decl", 0);
                        for (const auto* target : read) {
                            Node* node = build_TypeDecl(*target, input, parent);
                            if (node != nullptr) return node;
                        }
                    }
                }
            }

            // Declaration -> ModifierDecl
            {
                {
                    const CST::Node& cst_of_case = cst;
                    {
                        Nodes read = { &cst };
                        read = by_rule(read, "declaration", 0);
                        read = by_rule(read, "modifier_decl", 0);
                        for (const auto* target : read) {
                            Node* node = build_ModifierDecl(*target, input, parent);
                            if (node != nullptr) return node;
                        }
                    }
                }
            }

            // Declaration -> AssignDecl
            {
                {
                    const CST::Node& cst_of_case = cst;
                    {
                        Nodes read = { &cst };
                        read = by_rule(read, "declaration", 0);
                        read = by_rule(read, "assign_decl", 0);
                        for (const auto* target : read) {
                            Node* node = build_AssignDecl(*target, input, parent);
                            if (node != nullptr) return node;
                        }
                    }
                }
            }

            return nullptr;
        }

    }

    /** The ast of a document, built out of the cst of it. */
    inline Grammar* build(const CST::Node& cst, const std::string& input = "") {
        return build_Grammar(cst, input);
    }
}
