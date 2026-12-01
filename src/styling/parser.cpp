#include <string>
#include <unordered_set>
#include <vector>
#include "styling/parser.h"
#include "styling/nodes.h"

/*
    AST Parsers
*/

// param values and `regex` keys can be quoted, to hold text such as a pattern
static const bool is_quoted(const std::string& value) {
    return value.size() >= 2 && value.front() == '"' && value.back() == '"';
}

static const std::string unquote(const std::string& value) {
    if (!is_quoted(value)) return value;
    return value.substr(1, value.size() - 2);
}

// a selector names the styled node and, before it, the parents it must be in
static const std::vector<std::string> get_path(const std::string& key, const bool quoted) {
    if (quoted) return {key};
    std::vector<std::string> path;
    std::string current;
    for (const auto it : key) {
        if (it == '.') {
            path.push_back(current);
            current.clear();
            continue;
        }
        current += it;
    }
    path.push_back(current);
    return path;
}

static const lss::Params get_params(const std::vector<lss_ast::Param*>& params) {
    lss::Params res;
    for (const auto* it : params) {
        if (it == nullptr) continue;
        res.push_back({
            .key = it->key,
            .value = unquote(it->value)
        });
    }
    return res;
}

static const lss::Assignment::Scope get_scope(const std::string& scope) {
    if (scope == "semantics") return lss::Assignment::Scope::SEMANTICS;
    if (scope == "regex") return lss::Assignment::Scope::REGEX;
    return lss::Assignment::Scope::SYNTAX;
}

static void get_assignments(const lss_ast::AssignDecl& decl, std::vector<lss::Assignment>& assignments) {
    const auto scope = get_scope(decl.scope);

    for (const auto* it : decl.params) {
        if (it == nullptr) continue;

        std::vector<std::string> modifiers;
        for (const auto* modifier : it->modifiers) {
            if (modifier == nullptr) continue;
            modifiers.push_back(modifier->name);
        }

        const bool quoted = is_quoted(it->key);
        assignments.push_back({
            .scope = scope,
            .path = get_path(unquote(it->key), quoted),
            .quoted = quoted,
            .type = it->type,
            .modifiers = modifiers
        });
    }
}

/*
    Validation
*/

static void ast_error(diag::Errors& errors, const std::string& message) {
    errors.push_back({ .kind = diag::Error::Kind::AST, .message = message });
}

static lss::res_t::Code check_terms(diag::Errors& errors, const std::vector<lss::Type>& types, const std::vector<lss::Modifier>& modifiers) {
    std::unordered_set<std::string> names;

    for (const auto& it : types) {
        if (names.count(it.name) > 0) {
            ast_error(errors, "Duplicate LSS type '#" + it.name + "'");
            return lss::res_t::Code::DUPLICATE_TERM;
        }
        names.insert(it.name);
    }

    for (const auto& it : modifiers) {
        if (names.count(it.name) > 0) {
            ast_error(errors, "Duplicate LSS modifier '@" + it.name + "'");
            return lss::res_t::Code::DUPLICATE_TERM;
        }
        names.insert(it.name);
    }

    return lss::res_t::Code::OK;
}

static lss::res_t::Code check_assignments(diag::Errors& errors, const lss::Schema& schema) {
    std::unordered_set<std::string> names;

    for (const auto& it : schema.assignments) {
        const std::string key = std::string(it.scope_str()) + ':' + it.name();
        if (names.count(key) > 0) {
            ast_error(errors, "Duplicate LSS assignment '" + it.to_str() + "'");
            return lss::res_t::Code::DUPLICATE_ASSIGNMENT;
        }
        names.insert(key);

        if (it.type.size() == 0 && it.modifiers.size() == 0) {
            ast_error(errors, "Empty LSS assignment '" + it.to_str() + "'");
            return lss::res_t::Code::EMPTY_ASSIGNMENT;
        }

        if (it.type.size() > 0 && schema.find_type(it.type) == nullptr) {
            ast_error(errors, "Missing LSS type '#" + it.type + "' referenced by '" + it.to_str() + "'");
            return lss::res_t::Code::MISSING_TYPE;
        }

        for (const auto& modifier : it.modifiers) {
            if (schema.find_modifier(modifier) != nullptr) continue;
            ast_error(errors, "Missing LSS modifier '@" + modifier + "' referenced by '" + it.to_str() + "'");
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

static lss::res_t::Code check_terms_exist(diag::Errors& errors, const lss::Schema& schema, const syntax::Schema& syntax, const semantics::Schema& semantics) {
    for (const auto& it : schema.assignments) {
        if (it.scope == lss::Assignment::Scope::SEMANTICS) {
            for (const auto& element : it.path) {
                if (has_ast_rule(semantics, element)) continue;
                ast_error(errors, "Missing semantics term '" + element + "' referenced by '" + it.to_str() + "'");
                return lss::res_t::Code::MISSING_SEMANTICS_TERM;
            }
            continue;
        }

        // a quoted regex key is a pattern, there is no term to look up
        if (it.quoted) continue;

        for (const auto& element : it.path) {
            if (syntax.count(element) > 0) continue;
            ast_error(errors, "Missing syntax term '" + element + "' referenced by '" + it.to_str() + "'");
            return lss::res_t::Code::MISSING_SYNTAX_TERM;
        }
    }
    return lss::res_t::Code::OK;
}

/*
    Build
*/

const lss::res_t lss::build(const syntax::Schema& syntax, const semantics::Schema& semantics, const std::string& def) {
    auto res = lss::build(def);
    if (res.code != lss::res_t::Code::OK) return res;

    diag::Errors errors;
    auto code = check_terms_exist(errors, *res.schema, syntax, semantics);
    if (code != lss::res_t::Code::OK) {
        delete res.schema;
        return {
            .code = code,
            .errors = errors
        };
    }

    return res;
}

const lss::res_t lss::build(const std::string& def) {
    auto cst = lss::parse(def);
    cst_set_parents(cst);
    if (cst.has_errors()) {
        std::vector<CSTError> cst_errors;
        cst.collect_errors(cst_errors);

        diag::Errors errors;
        for (const auto& it : cst_errors) {
            errors.push_back({ .kind = diag::Error::Kind::CST, .pos = it.pos, .message = it.message });
        }
        const uint32_t stop = cst.end > 0 ? cst.end : (uint32_t) def.size();
        errors.push_back({ .kind = diag::Error::Kind::CST, .pos = stop, .message = "Parsing stopped here, the LSS is incomplete" });
        return {
            .code = lss::res_t::Code::SYNTAX_ERROR,
            .errors = errors
        };
    }

    const lss_ast::Grammar ast(cst, def);

    std::vector<lss::Type> types;
    std::vector<lss::Modifier> modifiers;
    std::vector<lss::Assignment> assignments;

    for (const auto* decl : ast.declarations) {
        if (decl == nullptr) continue;
        switch (decl->node.index()) {
            case 0: {
                const auto* it = std::get<lss_ast::TypeDecl*>(decl->node);
                if (it == nullptr) break;
                types.push_back({ .name = it->name, .params = get_params(it->params) });
                break;
            }
            case 1: {
                const auto* it = std::get<lss_ast::ModifierDecl*>(decl->node);
                if (it == nullptr) break;
                modifiers.push_back({ .name = it->name, .params = get_params(it->params) });
                break;
            }
            case 2: {
                const auto* it = std::get<lss_ast::AssignDecl*>(decl->node);
                if (it == nullptr) break;
                get_assignments(*it, assignments);
                break;
            }
        }
    }

    diag::Errors errors;
    auto code = check_terms(errors, types, modifiers);
    if (code != lss::res_t::Code::OK) {
        return {
            .code = code,
            .errors = errors
        };
    }

    auto schema = new lss::Schema{
        .types = types,
        .modifiers = modifiers,
        .assignments = assignments
    };

    code = check_assignments(errors, *schema);
    if (code != lss::res_t::Code::OK) {
        delete schema;
        return {
            .code = code,
            .errors = errors
        };
    }

    return {
        .code = lss::res_t::Code::OK,
        .schema = schema
    };
}
