#pragma once

#include "tree.h"

#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

/*
    Semantics : Schema

    Semantics schema, compiled from a GSF or manually written.
*/

namespace langmaker::semantics {

    /**
        A step of a cst selector: a rule of the cst, an occurrence of it, the index of a
        term, or the parent of the node it is read from.
    */
    struct Term {

        enum Kind : uint8_t {
            /** A rule of the cst, read as many times as the term says. */
            RULE = 0x00,
            /** The index of a term of the node it is read from. */
            INDEX,
            /** `^`: the parent of the node it is read from. */
            PARENT,
            /** `$`: the node it is read from, which a selector of an alternative reads. */
            SELF,
            /** `/`: the steps after it are the next alternative of the selector. */
            ALTERNATIVE
        } kind = INDEX;

        /** The rule it reads, which a group names without its `_<index>` suffix. */
        const char* rule = "";
        /** The occurrence of the rule, or the index of the term. */
        uint16_t index = 0;
        /** Whether it names a group of a rule, written `rule_3` in the gsf. */
        bool group = false;
    };

    /**
        A transform: what it reads of the cst, and what it makes of it.

        The terms of the selector it reads, or the props of the shaper it is given, are a
        range of the lists of the grammar, as the terms of a rule are.
    */
    struct Transform {

        enum Kind : uint8_t {
            TEXT_OF = 0x00,
            VALUE_OF,
            EXISTS,
            /** `enum`: the name of the first branch which reads something. */
            ENUM,
            RULE,
            REF
        } kind = TEXT_OF;

        /** The terms of the selector, or the props of the shaper of a choice. */
        uint32_t from = 0;
        uint32_t to = 0;

        /** The names it holds: the rule it builds, or the expression of a reference. */
        uint32_t name_from = 0;
        uint32_t name_to = 0;

        /** The conditions of the ast expression a reference is resolved by. */
        uint32_t expr_from = 0;
        uint32_t expr_to = 0;

        /** Whether `from` and `to` name props of a shaper instead of terms of a selector. */
        bool nested = false;
    };

    /** A prop of an ast rule: its key, its cardinality, and the transforms which fill it. */
    struct Prop {

        enum Cardinality : uint8_t {
            SINGLE = 0x00,
            LIST,
            MAP
        } cardinality = SINGLE;

        const char* key = "";
        bool optional = false;

        /** The terms of the selector a map reads the key of each entry with. */
        uint32_t key_from = 0;
        uint32_t key_to = 0;

        /** The transforms of it: the first one which reads something fills the prop. */
        uint32_t from = 0;
        uint32_t to = 0;
    };

    /** An ast rule: the props it holds, as a range of the prop list. */
    struct Rule {
        const char* name = "";
        uint32_t from = 0;
        uint32_t to = 0;
    };

    /**
        A term of the path of an ast expression, which reads a node of the ast. A path starts
        on the node which called the ruleset, so `$` is that node, `^` the one above it, `^*`
        every one above it, and a prop the node, or the text, a prop of one holds.
    */
    struct AstTerm {

        enum Kind : uint8_t {
            /** `^`: the parent of the node the term before it read. */
            PARENT = 0x00,
            /** `^*`: every parent of it, up to the root of the ast. */
            ANCESTOR,
            /** `$`: the node it is read from. */
            SELF,
            /** A prop of the node, which holds a node, or a text. */
            PROP
        } kind = SELF;

        /** The prop a `PROP` term reads. */
        const char* key = "";
    };

    /**
        A term of an ast expression: a comparison, a path which must read anything, or the
        operator of two of them. The terms are kept in the order they are read, which is the
        one a stack machine reads them in: a comparison or a path leaves the value of it, and
        `and` and `or` take the two which are above them and leave the one of the two, so a
        group is read where it stands.
    */
    struct AstCondition {

        enum Kind : uint8_t {
            /** A comparison of what a path reads to a rule, or a text. */
            TEST = 0x00,
            /** Whether a path reads anything at all. */
            EXISTS,
            AND,
            OR
        } kind = TEST;

        enum Op : uint8_t {
            EQ = 0x00,
            NEQ
        } op = EQ;

        enum Right : uint8_t {
            /** A rule of the ast, which a node the path lands on is compared to. */
            RULE = 0x00,
            /** A text, which the value the path lands on is compared to. */
            TEXT,
            /** A cst selector, which starts on the cst node the expression was read for. */
            CST,
            /** The option of an enum, which the path lands on. */
            ENUM
        } right = RULE;

        /** The rule, or the text, the comparison is made against. */
        const char* value = "";

        /** The selector of a CST right value, in the list of the terms of the syntax. */
        uint32_t cst_from = 0;
        uint32_t cst_to = 0;

        /** The terms of the path, in the list of them. */
        uint32_t from = 0;
        uint32_t to = 0;
    };

    /** An alternative of a ruleset: the rule it builds, and what it reads it from. */
    struct Case {
        /** The rule, or the ruleset the node is handed to. */
        const char* name = "";
        /** The selector applied to the node the ruleset was given, before the one below. */
        uint32_t cst_from = 0;
        uint32_t cst_to = 0;
        /** The selector after the colon: empty picks the node itself. */
        uint32_t from = 0;
        uint32_t to = 0;
        /** The ast expression of a case of a semantic ruleset, in the list of conditions. */
        uint32_t expr_from = 0;
        uint32_t expr_to = 0;
    };

    struct Ruleset {
        const char* name = "";
        uint32_t from = 0;
        uint32_t to = 0;
        /**
            Whether the case of a node is picked by an ast expression of it, which is what a
            semantic ruleset is, and not by a selector of the cst node it was given.
        */
        bool semantic = false;
    };

    /** A prop of a shaper: the name it gives what it reads, and a selector or a shaper. */
    struct Shape {
        const char* key = "";
        uint32_t from = 0;
        uint32_t to = 0;
        /** Whether `from` and `to` name props of a shaper inside this one. */
        bool nested = false;
    };

    /** A gsf, compiled: what a generated semantics writes, and the parser reads. */
    struct Grammar {

        const Term* terms = nullptr;
        const Transform* transforms = nullptr;
        const Prop* props = nullptr;
        const Rule* rules = nullptr;
        const Case* cases = nullptr;
        const Ruleset* rulesets = nullptr;
        const Shape* shapes = nullptr;
        const char* const* names = nullptr;

        /** The terms of the paths of the ast expressions, and the conditions of them. */
        const AstTerm* ast_terms = nullptr;
        const AstCondition* conditions = nullptr;

        uint32_t ast_term_count = 0;
        uint32_t condition_count = 0;

        uint32_t rule_count = 0;
        uint32_t ruleset_count = 0;

        /** The rule the root of a document is built with. */
        const Rule* root = nullptr;

        const Rule* find_rule(const char* name) const {
            for (uint32_t at = 0; at < rule_count; at++) {
                if (std::string(rules[at].name) == name) return &rules[at];
            }
            return nullptr;
        }

        const Ruleset* find_ruleset(const char* name) const {
            for (uint32_t at = 0; at < ruleset_count; at++) {
                if (std::string(rulesets[at].name) == name) return &rulesets[at];
            }
            return nullptr;
        }
    };

}