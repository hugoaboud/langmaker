#pragma once

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>
#include "cst.h"
#include "diag.h"
#include "semantics/parser.h"
#include "syntax/parser.h"

namespace lss {

    struct Param {
        const std::string key;
        const std::string value;

        const std::string to_str() const {
            return this->key + ": " + this->value;
        }
    };

    typedef std::vector<Param> Params;

    inline const Param* find_param(const Params& params, const std::string& key) {
        for (const auto& it : params) {
            if (it.key == key) return &it;
        }
        return nullptr;
    }

    struct Type {
        const std::string name;
        const Params params;

        const std::string to_str() const {
            std::ostringstream ss;
            ss << '#' << this->name;
            for (const auto& it : this->params) {
                ss << " " << it.to_str();
            }
            return ss.str();
        }
    };

    struct Modifier {
        const std::string name;
        const Params params;

        const std::string to_str() const {
            std::ostringstream ss;
            ss << '@' << this->name;
            for (const auto& it : this->params) {
                ss << " " << it.to_str();
            }
            return ss.str();
        }
    };

    struct Assignment {
        const enum Scope {
            SYNTAX = 0x00,
            SEMANTICS
        } scope;
        const std::string name;
        const std::string type;
        const std::vector<std::string> modifiers;

        const char* scope_str() const {
            switch (this->scope) {
                case Scope::SYNTAX: return "syntax";
                case Scope::SEMANTICS: return "semantics";
            }
            return "";
        }

        const std::string to_str() const {
            std::ostringstream ss;
            ss << this->scope_str() << ' ' << this->name << ": ";
            if (this->type.size() > 0) ss << this->type;
            for (const auto& it : this->modifiers) {
                ss << " [" << it << ']';
            }
            return ss.str();
        }
    };

    struct Schema {
        const std::vector<Type> types;
        const std::vector<Modifier> modifiers;
        const std::vector<Assignment> assignments;

        const Type* find_type(const std::string& name) const {
            for (const auto& it : this->types) {
                if (it.name == name) return &it;
            }
            return nullptr;
        }

        const Modifier* find_modifier(const std::string& name) const {
            for (const auto& it : this->modifiers) {
                if (it.name == name) return &it;
            }
            return nullptr;
        }

        const std::string to_str() const {
            std::ostringstream ss;
            for (const auto& it : this->types) ss << it.to_str() << std::endl;
            for (const auto& it : this->modifiers) ss << it.to_str() << std::endl;
            for (const auto& it : this->assignments) ss << it.to_str() << std::endl;
            return ss.str();
        }
    };

    struct res_t {
        const enum Code {
            OK = 0x00,
            SYNTAX_ERROR,
            DUPLICATE_TERM,
            DUPLICATE_ASSIGNMENT,
            EMPTY_ASSIGNMENT,
            MISSING_TYPE,
            MISSING_MODIFIER,
            MISSING_SYNTAX_TERM,
            MISSING_SEMANTICS_TERM
        } code;
        const Schema* schema = nullptr;
        const diag::Errors errors;
    };

    const CSTNode parse(std::string def);
    const res_t build(const std::string& def);
    const res_t build(const syntax::Schema& syntax, const semantics::Schema& semantics, const std::string& def);

}
