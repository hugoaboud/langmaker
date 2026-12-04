#pragma once
#include "cst.h"
#include "lang/peg.h"

/*
    Syntax : Squirrel parser
    https://arxiv.org/html/2601.05012v1
*/

namespace syntax {

    struct res_t {
        const bool ok;
        const CST::Node* cst = nullptr;
        const std::vector<err::CST::Error> errors;
    };

    const res_t parse(const PEG::Grammar& grammar, std::string input, Context context = {});

}

/*
    The behavior of a term, which the grammar in memory does not tell: what a term reads
    of the text, and the node it leaves. A generated parser embeds these in the rule it
    was generated for; the parser of a grammar in memory reads the very same macros.
*/

// A literal reads the text it was written with
#define __SYNTAX_LITERAL(TEXT) \
    (len - it >= (TEXT).size() && input.compare(it, (TEXT).size(), TEXT) == 0)

// A charmap reads one byte, the one some range of it holds
#define __SYNTAX_CHARMAP(RANGES) \
    (it < len && __SYNTAX_HELD(RANGES, (uint8_t) input[it]))

// The byte the ranges of a charmap hold
#define __SYNTAX_HELD(RANGES, CH) \
    [&] { \
        for (const auto& range : RANGES) { \
            if (CH >= range.first && CH <= range.second) return true; \
        } \
        return false; \
    }()

// How much text a match took: a match that failed is shorter than one that read nothing
#define __SYNTAX_TAKEN(MATCH) ((MATCH).ok ? (int32_t) (MATCH).len : -1)

// A predicate reads a term without taking it: no text, no node
#define __SYNTAX_PREDICATE(PREDICATE) \
    switch (PREDICATE) { \
        case PEG::Term::Predicate::NONE: break; \
        case PEG::Term::Predicate::AND: nodes.clear(); it = pos; break; \
        case PEG::Term::Predicate::NOT: matched = !matched; nodes.clear(); it = pos; break; \
    }

// A modifier reads the term again while it matches, `+` needing the first reading
#define __SYNTAX_MANY(MODIFIER) \
    (MODIFIER == PEG::Term::Modifier::ZERO_OR_N || MODIFIER == PEG::Term::Modifier::ONE_OR_N)

#define __SYNTAX_NEEDED(MODIFIER) \
    (MODIFIER == PEG::Term::Modifier::NONE || MODIFIER == PEG::Term::Modifier::ONE_OR_N)

// The node a term leaves: where it read, under the term of the rule which read it
#define __SYNTAX_NODE(KIND, RULE, TERM, START, END) \
    CST::Node { \
        .kind = CST::Node::Kind::KIND, \
        .rule = RULE, \
        .term = (uint8_t) (TERM), \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
    }

// A literal and a charmap read text, a group reads terms, a rule what the rule it names read
#define __SYNTAX_TEXT_NODE(TERM, START, END) __SYNTAX_NODE(LITERAL, "", TERM, START, END)
#define __SYNTAX_GROUP_NODE(TERM, START, END) __SYNTAX_NODE(GROUP, "", TERM, START, END)
#define __SYNTAX_RULE_NODE(NAME, TERM, START, END) __SYNTAX_NODE(RULE, NAME, TERM, START, END)

// The node of a text nothing in the grammar reads
#define __SYNTAX_ERROR_NODE(TERM, START, END) __SYNTAX_NODE(SYNTAX_ERROR, "", TERM, START, END)

// The node of a text a macro kept, read again as the node the macro was written with
#define __SYNTAX_STEP_NODE(STEP, START, END) \
    CST::Node { \
        .kind = (STEP).node_kind, \
        .rule = (STEP).rule, \
        .term = (STEP).term, \
        .start = (uint32_t) (START), \
        .end = (uint32_t) (END), \
    }
