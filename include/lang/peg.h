#pragma once

#include <cstdint>
#include <vector>
#include <list>
#include <string>
#include <unordered_map>
#include "errors.h"

/**
    PEG - Parsing Expression Grammar

    The grammar used to declare a language syntax.
 */
namespace PEG {

    // Charmap: A list of character ranges
    typedef std::vector<std::pair<uint8_t, uint8_t>> charmap_t;

    struct Term {

        const enum Type {
            LITERAL = 0x00,
            CHARMAP,
            IDENTIFIER,
            GROUP,
            CHOICE,
            MACRO
        } type;

        const union Content {
            const bool empty;
            const std::string str;
            const charmap_t charmap;
            const std::vector<Term> children;

            ~Content() noexcept {}
        } content;

        const enum struct Predicate {
            NONE = 0x00,
            AND,
            NOT
        } predicate;

        const enum struct Modifier {
            NONE = 0x00,
            OPTIONAL,
            ZERO_OR_N,
            ONE_OR_N
        } modifier;

        private:
        
            Term():
                type(CHOICE),
                content(false),
                predicate(Predicate::NONE),
                modifier(Modifier::NONE) {}

            Term(Type type, const std::string& content, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE):
                type(type),
                content(content),
                predicate(predicate),
                modifier(modifier) {}

            Term(Type type, const charmap_t& charmap, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE):
                type(type),
                content(charmap),
                predicate(predicate),
                modifier(modifier) {}

            Term(Type type, const std::vector<Term>& children, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE):
                type(type),
                content(children),
                predicate(predicate),
                modifier(modifier) {}
                
            ~Term() {
                switch (type) {
                    case LITERAL: content.str.~basic_string<char>(); break;
                    case CHARMAP: content.charmap.~charmap_t(); break;
                    case IDENTIFIER: content.str.~basic_string<char>(); break;
                    case GROUP: content.str.~basic_string<char>(); break;
                    case CHOICE: break;
                    case MACRO: content.str.~basic_string<char>(); break;
                }
            }
        
        public:

            static Term literal(const std::string& content, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE) {
                return Term(LITERAL, content, predicate, modifier);
            }
            
            static Term charmap(const charmap_t& charmap, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE) {
                return Term(CHARMAP, charmap, predicate, modifier);
            }

            static Term identifier(const std::string& content, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE) {
                return Term(IDENTIFIER, content, predicate, modifier);
            }

            static Term group(const std::vector<Term>& children, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE) {
                return Term(GROUP, children, predicate, modifier);
            }

            static Term choice() {
                return Term();
            }

            static Term macro(const std::string& content, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE) {
                return Term(IDENTIFIER, content, predicate, modifier);
            }
    };

    struct Rule {
        std::string name;
        std::vector<Term> terms;
        bool is_macro = false;
    };

    typedef std::unordered_map<std::string, Rule> Grammar;

    /* PEG parser */

    struct res_t {
        const bool ok;
        const Grammar* grammar = nullptr;
        const std::vector<err::PEG::Error> errors;
    };

    const res_t parse(std::string ebnf);

}