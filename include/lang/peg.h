#pragma once

#include <cstdint>
#include <new>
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

    struct Term;
    typedef std::pair<std::string, std::vector<Term>> macro_t;

    struct Term {

        const enum Type {
            LITERAL = 0x00,
            CHARMAP,
            IDENTIFIER,
            GROUP,
            GROUP_MACRO,
            CHOICE,
            MACRO
        } type;

        const union Content {
            std::string str;
            charmap_t charmap;
            std::vector<Term> children;
            macro_t macro;

            ~Content() noexcept {}
            Content(const Content&) = delete;

            Content() noexcept {}
            Content(const std::string& str) : str(str) {}
            Content(const charmap_t& charmap) : charmap(charmap) {}
            
            Content(const std::vector<Term>& children);
            Content(const macro_t& macro);
            Content(const Type type, const Content& other);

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

            /** A term is built by its factory, which names the content the type holds. */
            Term():
                type(CHOICE),
                content(),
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

            Term(Type type, const macro_t& macro, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE):
                type(type),
                content(macro),
                predicate(predicate),
                modifier(modifier) {}

        public:

            /** Terms are copied by the rules and grammars that hold them. */
            Term(const Term& other):
                type(other.type),
                content(other.type, other.content),
                predicate(other.predicate),
                modifier(other.modifier) {}

            /** Destroys the content the type names, the only member that was built. */
            ~Term() {
                switch (type) {
                    case LITERAL: content.str.~basic_string<char>(); break;
                    case CHARMAP: content.charmap.~charmap_t(); break;
                    case IDENTIFIER: content.str.~basic_string<char>(); break;
                    case GROUP: content.children.~vector<Term>(); break;
                    case GROUP_MACRO: content.children.~vector<Term>(); break;
                    case CHOICE: break;
                    case MACRO: content.macro.~macro_t(); break;
                }
            }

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

            static Term group_macro(const std::vector<Term>& children, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE) {
                return Term(GROUP_MACRO, children, predicate, modifier);
            }

            static Term choice() {
                return Term();
            }

            static Term macro(macro_t& macro, const Predicate predicate = Predicate::NONE, const Modifier modifier = Modifier::NONE) {
                return Term(MACRO, macro, predicate, modifier);
            }
    };

    // Content constructors which depend on "Term"

    inline Term::Content::Content(const std::vector<Term>& children) : children(children) {}
    inline Term::Content::Content(const macro_t& macro) : macro(macro) {}
    inline Term::Content::Content(const Term::Type type, const Term::Content& other) : Content() {
        switch (type) {
            case Term::LITERAL:
            case Term::IDENTIFIER:
                new (&str) std::string(other.str);
                break;
            case Term::MACRO:
                new (&macro) macro_t(other.macro);
                break;
            case Term::CHARMAP:
                new (&charmap) charmap_t(other.charmap);
                break;
            case Term::GROUP:
                new (&children) std::vector<Term>(other.children);
                break;
            case Term::GROUP_MACRO:
                new (&children) std::vector<Term>(other.children);
                break;
            case Term::CHOICE:
                break;
        }
    }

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