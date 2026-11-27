#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>
#include "lss/parser.h"
#include "semantics/impl.h"

/*
    CST Parsers
*/

static const lss::Params get_params(const CSTNode& cst, const std::string& input) {
    lss::Params params;

    _SMT_EACH(cst, param, {nullptr, 6}) {
        params.push_back({
            .key = _SMT_TEXT(*param, {nullptr, 1}),
            .value = _SMT_TEXT(*param, {nullptr, 5})
        });
    }

    return params;
}

static const lss::Type get_type(const CSTNode& cst, const std::string& input) {
    return {
        .name = _SMT_TEXT(cst, {nullptr, 1}),
        .params = get_params(cst, input)
    };
}

static const lss::Modifier get_modifier(const CSTNode& cst, const std::string& input) {
    return {
        .name = _SMT_TEXT(cst, {nullptr, 1}),
        .params = get_params(cst, input)
    };
}

static lss::Assignment::Scope get_scope(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, group, {nullptr, 0})
    if (group == nullptr || group->children.size() == 0) return lss::Assignment::Scope::SYNTAX;
    if (group->children.front().text(input) == "semantics") return lss::Assignment::Scope::SEMANTICS;
    return lss::Assignment::Scope::SYNTAX;
}

static const lss::Assignment get_assignment(const CSTNode& cst, const lss::Assignment::Scope scope, const std::string& input) {
    std::vector<std::string> modifiers;

    _SMT_SELECT(cst, type, {nullptr, 5})
    _SMT_EACH(cst, group, {nullptr, 6}) {
        _SMT_SELECT(*group, modifier, {nullptr, 1})
        if (modifier == nullptr) continue;
        modifiers.push_back(_SMT_TEXT(*modifier, {nullptr, 2}));
    }

    return {
        .scope = scope,
        .name = _SMT_TEXT(cst, {nullptr, 1}),
        .type = type == nullptr ? "" : type->text(input),
        .modifiers = modifiers
    };
}

/*
    Validation
*/

static lss::res_t::Code check_terms(const std::vector<lss::Type>& types, const std::vector<lss::Modifier>& modifiers) {
    std::unordered_set<std::string> names;

    for (const auto& it : types) {
        if (names.count(it.name) > 0) {
            std::cout << "Error: " << "Duplicate LSS type '#" << it.name << "'" << std::endl;
            return lss::res_t::Code::DUPLICATE_TERM;
        }
        names.insert(it.name);
    }

    for (const auto& it : modifiers) {
        if (names.count(it.name) > 0) {
            std::cout << "Error: " << "Duplicate LSS modifier '@" << it.name << "'" << std::endl;
            return lss::res_t::Code::DUPLICATE_TERM;
        }
        names.insert(it.name);
    }

    return lss::res_t::Code::OK;
}

static lss::res_t::Code check_assignments(const lss::Schema& schema) {
    std::unordered_set<std::string> names;

    for (const auto& it : schema.assignments) {
        const std::string key = std::string(it.scope_str()) + ':' + it.name;
        if (names.count(key) > 0) {
            std::cout << "Error: " << "Duplicate LSS assignment '" << it.to_str() << "'" << std::endl;
            return lss::res_t::Code::DUPLICATE_ASSIGNMENT;
        }
        names.insert(key);

        if (it.type.size() == 0 && it.modifiers.size() == 0) {
            std::cout << "Error: " << "Empty LSS assignment '" << it.to_str() << "'" << std::endl;
            return lss::res_t::Code::EMPTY_ASSIGNMENT;
        }

        if (it.type.size() > 0 && schema.find_type(it.type) == nullptr) {
            std::cout << "Error: " << "Missing LSS type '#" << it.type << "' referenced by '" << it.to_str() << "'" << std::endl;
            return lss::res_t::Code::MISSING_TYPE;
        }

        for (const auto& modifier : it.modifiers) {
            if (schema.find_modifier(modifier) != nullptr) continue;
            std::cout << "Error: " << "Missing LSS modifier '@" << modifier << "' referenced by '" << it.to_str() << "'" << std::endl;
            return lss::res_t::Code::MISSING_MODIFIER;
        }
    }

    return lss::res_t::Code::OK;
}

static bool has_ast_rule(const semantics::Schema& schema, const std::string& name) {
    if (schema.root.has_value() && schema.root->name == name) return true;
    for (const auto& it : schema.rules) {
        const std::string rule = it.index() == 0
            ? std::get<semantics::Rule>(it).name
            : std::get<semantics::Ruleset>(it).name;
        if (rule == name) return true;
    }
    return false;
}

static lss::res_t::Code check_terms_exist(const lss::Schema& schema, const syntax::Schema& syntax, const semantics::Schema& semantics) {
    for (const auto& it : schema.assignments) {
        if (it.scope == lss::Assignment::Scope::SYNTAX) {
            if (syntax.count(it.name) > 0) continue;
            std::cout << "Error: " << "Missing syntax term '" << it.name << "' referenced by '" << it.to_str() << "'" << std::endl;
            return lss::res_t::Code::MISSING_SYNTAX_TERM;
        }
        if (has_ast_rule(semantics, it.name)) continue;
        std::cout << "Error: " << "Missing semantics term '" << it.name << "' referenced by '" << it.to_str() << "'" << std::endl;
        return lss::res_t::Code::MISSING_SEMANTICS_TERM;
    }
    return lss::res_t::Code::OK;
}

/*
    Build
*/

const lss::res_t lss::build(const syntax::Schema& syntax, const semantics::Schema& semantics, const std::string& def) {
    auto res = lss::build(def);
    if (res.code != lss::res_t::Code::OK) return res;

    auto code = check_terms_exist(*res.schema, syntax, semantics);
    if (code != lss::res_t::Code::OK) {
        delete res.schema;
        return {
            .code = code
        };
    }

    return res;
}

const lss::res_t lss::build(const std::string& def) {
    auto cst = lss::parse(def);
    if (cst.errors.size()) {
        for (const auto& it : cst.errors) {
            std::cout << "Error: " << it.pos << " " << it.message << std::endl;
        }
        return {
            .code = lss::res_t::Code::SYNTAX_ERROR
        };
    }

    std::vector<lss::Type> types;
    std::vector<lss::Modifier> modifiers;
    std::vector<lss::Assignment> assignments;

    _SMT_EACH(cst, group, {nullptr, 0}) {
        if (group->children.size() == 0) continue;
        const CSTNode& decl = group->children.front();
        if (decl.rule != "declaration") continue;
        if (decl.children.size() == 0) continue;

        const CSTNode& node = decl.children.front();
        switch (node.term) {
            case 0: types.push_back(get_type(node, def)); break;
            case 2: modifiers.push_back(get_modifier(node, def)); break;
            case 4: {
                const auto scope = get_scope(node, def);
                _SMT_EACH(node, param, {nullptr, 5}) {
                    assignments.push_back(get_assignment(*param, scope, def));
                }
                break;
            }
        }
    }

    auto code = check_terms(types, modifiers);
    if (code != lss::res_t::Code::OK) {
        return {
            .code = code
        };
    }

    auto schema = new lss::Schema{
        .types = types,
        .modifiers = modifiers,
        .assignments = assignments
    };

    code = check_assignments(*schema);
    if (code != lss::res_t::Code::OK) {
        delete schema;
        return {
            .code = code
        };
    }

    return {
        .code = lss::res_t::Code::OK,
        .schema = schema
    };
}
