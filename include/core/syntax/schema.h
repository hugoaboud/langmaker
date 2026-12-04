#pragma once

#include "tree.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

/*
    Syntax : Schema
    
    Syntax schema, compiled from a PEG or manually written.
*/

namespace langmaker::syntax {

    /** A range of bytes a charmap holds. */
    struct Range {
        uint8_t from = 0;
        uint8_t to = 0;
    };

    /**
        A term of a compiled grammar: what it reads of the text, and the terms it holds.

        Every term of a grammar lives in one list, and holds the terms inside it as a
        range of that same list, so a grammar needs no recursion to be walked.
    */
    struct Term {

        enum Kind : uint8_t {
            LITERAL = 0x00,
            CHARMAP,
            RULE,
            GROUP,
            PARAMETER,
            CHOICE,
            MACRO
        } kind = CHOICE;

        enum Predicate : uint8_t {
            NONE = 0x00,
            AND,
            NOT
        } predicate = NONE;

        enum Modifier : uint8_t {
            ONCE = 0x00,
            OPTIONAL,
            ZERO_OR_N,
            ONE_OR_N
        } modifier = ONCE;

        /** The text of a literal, the rule a term reads, or the macro it expands. */
        const char* text = "";
        /** The ranges of a charmap. */
        const Range* ranges = nullptr;
        uint32_t range_count = 0;
        /** The terms inside a group, a parameter, or an expansion. */
        uint32_t from = 0;
        uint32_t to = 0;
    };

    /** A rule of a compiled grammar: the terms of it, as a range of the term list. */
    struct Rule {
        const char* name = "";
        uint32_t from = 0;
        uint32_t to = 0;
        bool is_macro = false;
    };

    /** A grammar table, compiled: what a generated parser is written from. */
    struct Grammar {
        const Term* terms = nullptr;
        const Rule* rules = nullptr;
        uint32_t rule_count = 0;
    };

    /**
        A macro as the text it matched: the nodes of that text in order, and where the
        parameters of the macro were, whose text the expansion that uses it passes.
    */
    struct MacroStep {
        enum Kind {
            TEXT = 0x00,
            PARAMETER
        } kind = Kind::TEXT;

        /* What the text matched, kept so an expansion reads it again as the node the
           macro was written with. A parameter holds no text: the expansion passes it. */
        CST::Node::Kind node_kind = CST::Node::Kind::LITERAL;
        uint8_t term = 0;
        std::string rule = {};
        std::string text = {};
    };

    typedef std::vector<MacroStep> Macro;

    /**
        What a parser holds before it reads: the macros its rules declare as it goes,
        and the ones it was handed, by the name of the rule they were declared with.
    */
    struct Context {
        std::unordered_map<std::string, std::vector<Macro>> macros = {};
    };

}
