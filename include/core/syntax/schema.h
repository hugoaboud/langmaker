#pragma once

#include "tree.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

/*
    Syntax : Schema
    
    Syntax schema, compiled from a PEG or manually written.
*/

namespace langmaker::syntax {

    struct Parser;

    /** What a rule of a grammar reads at a place, as the code the bundler wrote for it: a rule
        of a grammar which was written as code is read by the function of it, which reads the
        text where the text is and says whether it read it there: what it read is where the
        text is left, and the term of the reading is where the terms it read are left. */
    typedef bool (*Body)(Parser&, size_t& it, uint32_t& index);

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
            MACRO,
            /* A stack read where it is written: `text` names the rule of the stack, which
               is read with the value the term read before, or with the terms of it. */
            STACK,
            /* The end of the text, which a literal holding the byte 0 reads: `'\0'` */
            END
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
        /** Whether the rule is a stack, read by the terms which name it, and whether the
            first value it captured stays for the terms of that depth. */
        bool is_stack = false;
        bool root_permanent = false;
        /** Whether the rule is written `#name`, which is a rule a tree holds as the text of
            it: a node of the rule holds no node below it, so the terms of it are read as the
            text they read, and the node of the rule is the text of all of them. */
        bool terminal = false;
    };

    /** Syntax definition, compiled */
    struct Grammar {
        const Term* terms = nullptr;
        const Rule* rules = nullptr;
        uint32_t rule_count = 0;
        /* The body of each rule of the grammar, as the code the bundler wrote for it: a
           grammar written as code is read by the functions of it, and one compiled at run
           time has none, and is read by the terms of its rules. */
        const Body* bodies = nullptr;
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
        // the name of the rule the step is of, which is the name of a rule of the grammar and
        // is no text of the step which is freed with it: a node of a tree names it
        const char* rule = "";
        std::string text = {};
    };

    /** A macro */
    typedef std::vector<MacroStep> Macro;

    /** A context of macros, which is filled during parsing.
        It can also be passed to the parsed with external content: what a macro is kept by is
        the rule it is read by, which is where that rule is in the grammar of the parse. */
    struct Context {
        std::unordered_map<uint32_t, std::vector<Macro>> macros = {};
    };

}
