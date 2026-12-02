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

// `ref<Type>` styles the references that resolved to a `Type`, whatever prop
// they are: the key of such an assignment holds only the type it names
static const bool is_ref_selector(const std::string& key) {
    if (key.size() < 6) return false;
    if (key.compare(0, 4, "ref<") != 0) return false;
    return key.back() == '>';
}

static const std::string ref_selector_name(const std::string& key) {
    const std::string name = key.substr(4, key.size() - 5);
    const size_t start = name.find_first_not_of(" \t");
    if (start == std::string::npos) return "";
    const size_t end = name.find_last_not_of(" \t");
    return name.substr(start, end - start + 1);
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

template <typename P>
static const lss::Params get_params(const std::vector<P*>& params) {
    lss::Params res;
    for (const auto* it : params) {
        if (it == nullptr) continue;
        res.push_back({
            .key = it->key,
            .value = unquote(it->value.str())
        });
    }
    return res;
}

static const lss::Assignment::Scope get_scope(const std::string& scope) {
    if (scope == "regex") return lss::Assignment::Scope::REGEX;
    return lss::Assignment::Scope::SEMANTICS;
}

static void get_assignments(const lss_ast::AssignDecl& decl, std::vector<lss::Assignment>& assignments) {
    const auto scope = get_scope(decl.scope);

    for (const auto* it : decl.params) {
        if (it == nullptr) continue;

        // the type and the modifiers of an assignment are references to their
        // declarations: the style says the text they were written with
        std::vector<std::string> modifiers;
        for (const auto* modifier : it->modifiers) {
            if (modifier == nullptr) continue;
            modifiers.push_back(modifier->value.str());
        }

        const bool quoted = is_quoted(it->key);
        const std::string key = unquote(it->key);
        const bool reference = !quoted && is_ref_selector(key);
        assignments.push_back({
            .scope = scope,
            .path = get_path(reference ? ref_selector_name(key) : key, quoted),
            .quoted = quoted,
            .reference = reference,
            .type = it->type == nullptr ? "" : it->type->value.str(),
            .modifiers = modifiers
        });
    }
}

/*
    Validation
*/

static lss::res_t::Code check_terms(diag::Errors& errors, const std::vector<lss::Type>& types, const std::vector<lss::Modifier>& modifiers) {
    std::unordered_set<std::string> names;

    for (const auto& it : types) {
        if (names.count(it.name) > 0) {
            errors.push_back(diag::ast_error(err::Code::LSS_DUPLICATE_TERM, { "type", "#" + it.name }));
            return err::Code::LSS_DUPLICATE_TERM;
        }
        names.insert(it.name);
    }

    for (const auto& it : modifiers) {
        if (names.count(it.name) > 0) {
            errors.push_back(diag::ast_error(err::Code::LSS_DUPLICATE_TERM, { "modifier", "@" + it.name }));
            return err::Code::LSS_DUPLICATE_TERM;
        }
        names.insert(it.name);
    }

    return err::Code::OK;
}

static lss::res_t::Code check_assignments(diag::Errors& errors, const lss::Schema& schema) {
    std::unordered_set<std::string> names;

    for (const auto& it : schema.assignments) {
        const std::string key = std::string(it.scope_str()) + ':' + it.name();
        if (names.count(key) > 0) {
            errors.push_back(diag::ast_error(err::Code::LSS_DUPLICATE_ASSIGNMENT, { it.to_str() }));
            return err::Code::LSS_DUPLICATE_ASSIGNMENT;
        }
        names.insert(key);

        if (it.type.size() == 0 && it.modifiers.size() == 0) {
            errors.push_back(diag::ast_error(err::Code::LSS_EMPTY_ASSIGNMENT, { it.to_str() }));
            return err::Code::LSS_EMPTY_ASSIGNMENT;
        }

        if (it.type.size() > 0 && schema.find_type(it.type) == nullptr) {
            errors.push_back(diag::ast_error(err::Code::LSS_MISSING_TYPE, { it.type, it.to_str() }));
            return err::Code::LSS_MISSING_TYPE;
        }

        for (const auto& modifier : it.modifiers) {
            if (schema.find_modifier(modifier) != nullptr) continue;
            errors.push_back(diag::ast_error(err::Code::LSS_MISSING_MODIFIER, { modifier, it.to_str() }));
            return err::Code::LSS_MISSING_MODIFIER;
        }
    }

    return err::Code::OK;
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

// the rule a name of the GSF stands for: a rule is itself, a ruleset is each of
// the rules it groups
static void collect_rules(const semantics::Schema& schema, const std::string& name, std::vector<const semantics::Rule*>& out) {
    if (schema.root.has_value() && schema.root->name == name) out.push_back(&*schema.root);
    for (const auto& it : schema.rules) {
        if (it.index() == 0) {
            const auto& rule = std::get<semantics::Rule>(it);
            if (rule.name == name) out.push_back(&rule);
            continue;
        }
        const auto& ruleset = std::get<semantics::Ruleset>(it);
        if (ruleset.name != name) continue;
        for (const auto& alternative : ruleset.rules) {
            collect_rules(schema, alternative.name, out);
        }
    }
}

static const semantics::Prop* find_prop(const std::vector<const semantics::Rule*>& rules, const std::string& key) {
    for (const auto* rule : rules) {
        auto it = rule->props.find(key);
        if (it != rule->props.end()) return &it->second;
    }
    return nullptr;
}

// The rule a prop holds, when it holds one: a selector can only go deeper
// through a prop that is a node.
static const std::string rule_of_prop(const semantics::Prop& prop) {
    const auto& transform = prop.variant.transforms.front();
    if (transform.index() != 4) return "";
    return std::get<semantics::RuleTransform>(transform).rule;
}

/*
    An ast selector starts at a rule and walks the props that lead to the styled
    node, so every element after the first must be a prop of the node before it.
*/
static lss::res_t::Code check_semantics_selector(diag::Errors& errors, const semantics::Schema& semantics, const lss::Assignment& assignment) {
    const std::string head = assignment.path.front();
    std::vector<const semantics::Rule*> rules;
    collect_rules(semantics, head, rules);

    if (rules.size() == 0) {
        errors.push_back(diag::ast_error(err::Code::LSS_MISSING_SEMANTICS_TERM, { head, assignment.to_str() }));
        return err::Code::LSS_MISSING_SEMANTICS_TERM;
    }

    std::string type = head;
    for (size_t i = 1; i < assignment.path.size(); i++) {
        const auto* prop = find_prop(rules, assignment.path[i]);
        if (prop == nullptr) {
            errors.push_back(diag::ast_error(err::Code::LSS_UNKNOWN_SEMANTICS_PROP, { assignment.path[i], type }));
            return err::Code::LSS_UNKNOWN_SEMANTICS_PROP;
        }

        // a prop of a text, a number, a flag or a choice holds no node below it
        const std::string next = rule_of_prop(*prop);
        if (next.size() == 0) {
            if (i + 1 == assignment.path.size()) break;
            errors.push_back(diag::ast_error(err::Code::LSS_UNKNOWN_SEMANTICS_PROP, { assignment.path[i + 1], assignment.path[i] }));
            return err::Code::LSS_UNKNOWN_SEMANTICS_PROP;
        }

        rules.clear();
        collect_rules(semantics, next, rules);
        type = next;
    }

    return err::Code::OK;
}

static lss::res_t::Code check_terms_exist(diag::Errors& errors, const lss::Schema& schema, const syntax::Schema& syntax, const semantics::Schema& semantics) {
    for (const auto& it : schema.assignments) {
        if (it.scope == lss::Assignment::Scope::SEMANTICS) {
            auto code = check_semantics_selector(errors, semantics, it);
            if (code != err::Code::OK) return code;
            continue;
        }

        // a quoted regex key is a pattern, there is no term to look up
        if (it.quoted) continue;

        // a `ref` selector styles references, which only an ast can hold
        if (it.reference) {
            errors.push_back(diag::ast_error(err::Code::LSS_REF_IN_REGEX, { it.name() }));
            return err::Code::LSS_REF_IN_REGEX;
        }

        // a `regex` key names one syntax rule, whose pattern is derived from the EBNF
        const std::string element = it.path.front();
        if (syntax.count(element) > 0) continue;
        errors.push_back(diag::ast_error(err::Code::LSS_MISSING_SYNTAX_TERM, { element, it.to_str() }));
        return err::Code::LSS_MISSING_SYNTAX_TERM;
    }
    return err::Code::OK;
}

/*
    Build
*/

const lss::res_t lss::build(const syntax::Schema& syntax, const semantics::Schema& semantics, const std::string& def) {
    auto res = lss::build(def);
    if (res.code != err::Code::OK) return res;

    diag::Errors errors;
    auto code = check_terms_exist(errors, *res.schema, syntax, semantics);
    if (code != err::Code::OK) {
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
        return {
            .code = err::Code::LSS_SYNTAX_ERROR,
            .errors = diag::from_cst(cst, (uint32_t) def.size(), "LSS")
        };
    }

    const lss_ast::Grammar ast(cst, def);

    std::vector<lss::Type> types;
    std::vector<lss::Modifier> modifiers;
    std::vector<lss::Assignment> assignments;

    // a declaration is the variant itself: the ruleset is no node of its own
    for (const auto& decl : ast.declarations) {
        switch (decl.index()) {
            case 0: {
                const auto* it = std::get<lss_ast::TypeDecl*>(decl);
                if (it == nullptr) break;
                types.push_back({ .name = it->name, .params = get_params(it->params) });
                break;
            }
            case 1: {
                const auto* it = std::get<lss_ast::ModifierDecl*>(decl);
                if (it == nullptr) break;
                modifiers.push_back({ .name = it->name, .params = get_params(it->params) });
                break;
            }
            case 2: {
                const auto* it = std::get<lss_ast::AssignDecl*>(decl);
                if (it == nullptr) break;
                get_assignments(*it, assignments);
                break;
            }
        }
    }

    diag::Errors errors;
    auto code = check_terms(errors, types, modifiers);
    if (code != err::Code::OK) {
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
    if (code != err::Code::OK) {
        delete schema;
        return {
            .code = code,
            .errors = errors
        };
    }

    return {
        .code = err::Code::OK,
        .schema = schema
    };
}
