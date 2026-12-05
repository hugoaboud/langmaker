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

    /** A range of bytes (charmap) */
    struct Range {
        uint8_t from = 0;
        uint8_t to = 0;
    };

    /** A syntax term */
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

        /*
            - LITERAL: literal data
            - RULE: rule name
            - MACRO: macro name
        */
        const char* text = "";
        
        /*
            - CHARMAP
        */
        const Range* ranges = nullptr;
        uint32_t range_count = 0;

        /*
            Range of children terms from the term list
            - GROUP
            - PARAMETER
            - MACRO
        */
        uint32_t from = 0;
        uint32_t to = 0;
    };

    /** A syntax rule */
    struct Rule {
        const char* name = "";
        uint32_t from = 0;
        uint32_t to = 0;
        bool is_macro = false;
    };

    /** Syntax definition, compiled */
    struct Grammar {
        const Term* terms = nullptr;
        const Rule* rules = nullptr;
        uint32_t rule_count = 0;
    };

    /*
        [Syntax Macros]
        
        These allow writing meta-syntaxes with PEG: a user-defined parsing behavior for the parser.
    */

    /** One step of a macro */
    struct MacroStep {
        enum Kind {
            TEXT = 0x00,
            PARAMETER
        } kind = Kind::TEXT;
        CST::Node::Kind node_kind = CST::Node::Kind::LITERAL;
        uint8_t term = 0;
        std::string rule = {};
        std::string text = {};
    };

    /** A macro */
    typedef std::vector<MacroStep> Macro;

    /** A context of macros, which is filled during parsing.
        It can also be passed to the parsed with external content. */
    struct Context {
        std::unordered_map<std::string, std::vector<Macro>> macros = {};
    };

}
