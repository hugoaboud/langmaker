#pragma once

#include <cstdint>
#include <vector>
#include <list>
#include <string>
#include <unordered_map>
#include "diag.h"
#include "errors.h"

namespace syntax {

    typedef std::vector<std::pair<uint8_t, uint8_t>> charmap_t;

    struct Term {
        enum Type {
            LITERAL = 0x00,
            CHARMAP,
            IDENTIFIER,
            GROUP,
            OR,
            /** `@name{...}`: the text the macros of that name matched */
            MACRO
        } type;

        std::string content;
        charmap_t charmap;
        std::vector<Term> children;

        enum Modifier {
            NONE = 0x00,
            OPTIONAL,
            ZERO_OR_N,
            ONE_OR_N
        } modifier;

        /** A charmap written `[^...]` matches what it does not list. */
        bool negative = false;

        /**
            A group written `{...}` in a macro: the text it matches is passed by the
            expansions that use the macro, so it is not part of what it declares.
        */
        bool parameter = false;

        Term(Type type, std::string content, Modifier modifier = Modifier::NONE)
            : type(type),
              content(content),
              modifier(modifier) {}

        Term(Type type, std::vector<std::pair<uint8_t, uint8_t>> charmap, Modifier modifier = Modifier::NONE)
            : type(type),
              charmap(charmap),
              modifier(modifier) {}

        Term(Type type, std::vector<Term> children, Modifier modifier = Modifier::NONE)
            : type(type),
              children(children),
              modifier(modifier) {}
    };

    struct Rule {
        std::string name;
        std::vector<Term> terms;
        /** A rule written `@name`: what it matches is a macro an expansion reads. */
        bool macro = false;
    };

    typedef std::unordered_map<std::string, Rule> Schema;

    struct res_t {
        typedef err::Code Code;
        const Code code;
        const syntax::Schema* schema = nullptr;
        const diag::Errors errors;
    };

    const res_t parse(std::string ebnf);

}