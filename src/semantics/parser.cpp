#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "semantics/parser.h"
#include "semantics/impl.h"

/*
    CST Parsers
*/

static const semantics::Term get_term(const CSTNode& cst, const std::string& input) {
    std::string rule = "";
    uint8_t index = 0x0;

    _SMT_SELECT(cst, caret, {nullptr, 4})
    if (caret != nullptr) {
        return {
            .rule = "",
            .index = 0,
            .parent = true
        };
    }

    _SMT_SELECT(cst, group, {nullptr, 0})
    if (group != nullptr) {
        rule = _SMT_TEXT(*group, {nullptr, 0});
        _SMT_SELECT(*group, occurrence, {nullptr, 1})
        if (occurrence != nullptr) {
            index = (uint8_t) _SMT_VALUE(*occurrence, {nullptr, 1});
        }
    }
    else {
        _SMT_SELECT(cst, number, {nullptr, 2})
        if (number != nullptr) index = (uint8_t) _SMT_VALUE(*number);
    }

    return {
        .rule = rule,
        .index = index
    };
}

static void collect_words(const CSTNode& node, const std::string& input, std::vector<std::string>& out) {
    if (node.rule == "word") {
        out.push_back(node.text(input));
        return;
    }
    if (node.kind == CSTNode::Kind::LITERAL) return;
    for (const auto& it : node.children) {
        collect_words(it, input, out);
    }
}

static const semantics::Selector get_selector(const CSTNode& cst, const std::string& input) {
    std::vector<semantics::Term> terms;

    _SMT_EACH(cst, term, {nullptr, 0}) {
        terms.push_back(get_term(*term, input));
    }
    _SMT_EACH(cst, group, {nullptr, 1}) {
        _SMT_SELECT(*group, term, {nullptr, 1})
        if (term != nullptr) terms.push_back(get_term(*term, input));
    }

    return {
        .terms = terms
    };
}

static const semantics::Shaper get_shaper(const CSTNode& cst, const std::string& input);

static const semantics::CSTRef get_cst(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, shaper, {nullptr, 0})
    if (shaper != nullptr) {
        return semantics::CSTRef{ std::make_shared<semantics::Shaper>(get_shaper(*shaper, input)) };
    }
    _SMT_SELECT(cst, selector, {nullptr, 2})
    if (selector != nullptr) {
        return semantics::CSTRef{ get_selector(*selector, input) };
    }
    return semantics::CSTRef{ semantics::Selector{} };
}

static const semantics::Shaper get_shaper(const CSTNode& cst, const std::string& input) {
    std::vector<std::pair<std::string, semantics::CSTRef>> props;

    _SMT_EACH(cst, group, {nullptr, 2}) {
        _SMT_SELECT(*group, value, {nullptr, 5})
        if (value == nullptr) continue;
        props.emplace_back(_SMT_TEXT(*group, {nullptr, 1}), get_cst(*value, input));
    }

    return {
        .props = props
    };
}

// The alternative that matched is the rule the alternation produced, whatever
// position the writer gave it: a transform is read by name, not by term number.
static const CSTNode* find_rule(const CSTNode& node, const std::string& rule) {
    for (const auto& it : node.children) {
        if (it.rule == rule) return &it;
        const CSTNode* found = find_rule(it, rule);
        if (found != nullptr) return found;
    }
    return nullptr;
}

static const CSTNode* find_literal(const CSTNode& node) {
    for (const auto& it : node.children) {
        if (it.kind == CSTNode::Kind::LITERAL) return &it;
        const CSTNode* found = find_literal(it);
        if (found != nullptr) return found;
    }
    return nullptr;
}

static const std::string node_text(const CSTNode* node, const std::string& input) {
    if (node == nullptr) return "";
    return input.substr(node->start, node->end - node->start);
}

static const semantics::Transform get_transform(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, transformer, {nullptr, 0})
    _SMT_SELECT(cst, ref, {nullptr, 4})

    const semantics::CSTRef cst_ref = ref == nullptr
        ? semantics::CSTRef{ semantics::Selector{} }
        : get_cst(*ref, input);

    const semantics::Selector* selector = std::get_if<semantics::Selector>(&cst_ref);
    const std::shared_ptr<semantics::Shaper>* shaper = std::get_if<std::shared_ptr<semantics::Shaper>>(&cst_ref);

    if (transformer != nullptr) {
        const CSTNode* rule_transformer = find_rule(*transformer, "rule_transformer");
        if (rule_transformer != nullptr) {
            return semantics::Transform{ semantics::RuleTransform{
                .rule = node_text(find_rule(*rule_transformer, "word"), input),
                .cst_ref = cst_ref
            } };
        }

        const CSTNode* ref_transformer = find_rule(*transformer, "ref_transformer");
        if (ref_transformer != nullptr) {
            std::vector<std::string> path;
            collect_words(*ref_transformer, input, path);
            return semantics::Transform{ semantics::RefTransform{
                .path = path,
                .selector = selector == nullptr ? semantics::Selector{} : *selector
            } };
        }

        const CSTNode* op_transformer = find_rule(*transformer, "op_transformer");        if (op_transformer != nullptr) {
            const std::string op = node_text(find_literal(*op_transformer), input);
            if (op == "value_of") return semantics::Transform{ semantics::ValueOfTransform{
                .selector = selector == nullptr ? semantics::Selector{} : *selector
            } };
            if (op == "exists") return semantics::Transform{ semantics::ExistsTransform{
                .selector = selector == nullptr ? semantics::Selector{} : *selector
            } };
            if (op == "choice") return semantics::Transform{ semantics::ChoiceTransform{
                .shaper = shaper == nullptr ? semantics::Shaper{} : **shaper
            } };
        }
    }

    return semantics::Transform{ semantics::TextOfTransform{
        .selector = selector == nullptr ? semantics::Selector{} : *selector
    } };
}

static const semantics::Variant get_variant(const CSTNode& cst, const std::string& input) {
    std::vector<semantics::Transform> transforms;

    _SMT_EACH(cst, transform, {nullptr, 0}) {
        transforms.push_back(get_transform(*transform, input));
    }
    _SMT_EACH(cst, group, {nullptr, 1}) {
        _SMT_SELECT(*group, transform, {nullptr, 3})
        if (transform != nullptr) transforms.push_back(get_transform(*transform, input));
    }

    return {
        .transforms = transforms
    };
}

/*
    GSF Parsers
*/

static const semantics::Prop get_single_prop(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, variant, {nullptr, 5})

    return {
        .key = _SMT_TEXT(cst, {nullptr, 0}),
        .cardinality = semantics::Prop::SINGLE,
        .optional = smt::select(cst, {{nullptr, 1}}) != nullptr,
        .map_selector = std::nullopt,
        .variant = variant == nullptr ? semantics::Variant{} : get_variant(*variant, input)
    };
}

static const semantics::Prop get_list_prop(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, variant, {nullptr, 7})

    return {
        .key = _SMT_TEXT(cst, {nullptr, 0}),
        .cardinality = semantics::Prop::LIST,
        .optional = smt::select(cst, {{nullptr, 3}}) != nullptr,
        .map_selector = std::nullopt,
        .variant = variant == nullptr ? semantics::Variant{} : get_variant(*variant, input)
    };
}

static const semantics::Prop get_map_prop(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, selector, {nullptr, 9})
    _SMT_SELECT(cst, variant, {nullptr, 13})

    std::optional<semantics::Selector> map_selector;
    if (selector != nullptr) map_selector.emplace(get_selector(*selector, input));

    return {
        .key = _SMT_TEXT(cst, {nullptr, 0}),
        .cardinality = semantics::Prop::MAP,
        .optional = smt::select(cst, {{nullptr, 3}}) != nullptr,
        .map_selector = map_selector,
        .variant = variant == nullptr ? semantics::Variant{} : get_variant(*variant, input)
    };
}

static const semantics::Prop get_prop(const CSTNode& cst, const std::string& input) {
    if (cst.children.size() == 0) return get_single_prop(cst, input);

    const CSTNode& node = cst.children.front();
    if (node.rule == "list_prop") return get_list_prop(node, input);
    if (node.rule == "map_prop") return get_map_prop(node, input);
    return get_single_prop(node, input);
}

static const std::string get_rule_name(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, ast, {nullptr, 0})
    if (ast == nullptr) return "";
    _SMT_SELECT(*ast, group, {nullptr, 0})
    if (group == nullptr) return "";
    _SMT_SELECT(*group, root, {nullptr, 2})
    if (root != nullptr) return _SMT_TEXT(*root, {nullptr, 2});
    return _SMT_TEXT(*group, {nullptr, 0});
}

static bool is_root_rule(const CSTNode& cst) {
    _SMT_SELECT(cst, ast, {nullptr, 0})
    if (ast == nullptr) return false;
    _SMT_SELECT(*ast, group, {nullptr, 0})
    if (group == nullptr) return false;
    _SMT_SELECT(*group, root, {nullptr, 2})
    return root != nullptr;
}

static const semantics::Rule get_rule(const CSTNode& cst, const std::string& input) {
    std::unordered_map<std::string, semantics::Prop> props;

    _SMT_EACH(cst, group, {nullptr, 1}) {
        _SMT_SELECT(*group, prop, {nullptr, 1})
        if (prop == nullptr) continue;
        if (prop->children.size() == 0) continue;
        if (prop->children.front().rule == "eol") continue;
        auto it = get_prop(*prop, input);
        props.emplace(it.key, it);
    }

    return {
        .name = get_rule_name(cst, input),
        .props = props
    };
}

// A rule of a ruleset maps the node it is given with the selector of its own,
// when it has one, and then with the selector below the colon.
static const semantics::RulesetRule get_ruleset_rule(const CSTNode& cst, const std::string& input) {
    _SMT_SELECT(cst, cst_group, {nullptr, 1})
    _SMT_SELECT(cst, ast_group, {nullptr, 2})

    const CSTNode* cst_selector = cst_group == nullptr ? nullptr : smt::select(*cst_group, {{nullptr, 3}});
    const CSTNode* selector = ast_group == nullptr ? nullptr : smt::select(*ast_group, {{nullptr, 3}});

    return {
        .name = _SMT_TEXT(cst, {nullptr, 0}),
        .cst_selector = cst_selector == nullptr ? semantics::Selector{} : get_selector(*cst_selector, input),
        .selector = selector == nullptr ? semantics::Selector{} : get_selector(*selector, input)
    };
}

static void collect_ruleset_rules(const CSTNode& node, const std::string& input, std::vector<semantics::RulesetRule>& out) {
    if (node.rule == "ruleset_rule") {
        out.push_back(get_ruleset_rule(node, input));
        return;
    }
    if (node.kind == CSTNode::Kind::RULE) return;
    for (const auto& it : node.children) {
        collect_ruleset_rules(it, input, out);
    }
}

static const semantics::Ruleset get_ruleset(const CSTNode& cst, const std::string& input) {
    std::vector<semantics::RulesetRule> rules;

    for (const auto& it : cst.children) {
        collect_ruleset_rules(it, input, rules);
    }

    return {
        .name = _SMT_TEXT(cst, {nullptr, 0}),
        .rules = rules
    };
}

/*
    Validation
*/

static semantics::res_t::Code check_cst_ref(const syntax::Schema& syntax, diag::Errors& errors, const semantics::CSTRef& ref, const bool rooted);

// A rule name is valid when it is declared in the EBNF, or when it names a
// group the EBNF parser generates for a `( ... )` term, i.e. `<rule>_<index>`.
static bool has_cst_rule(const syntax::Schema& syntax, const std::string& name) {
    if (syntax.contains(name)) return true;

    auto pos = name.rfind('_');
    while (pos != std::string::npos && pos > 0) {
        const std::string parent = name.substr(0, pos);
        const std::string index = name.substr(pos + 1);
        const auto it = syntax.find(parent);
        if (
            it != syntax.end()
            && index.size() > 0
            && index.find_first_not_of("0123456789") == std::string::npos
        ) {
            const size_t term = (size_t) std::stoul(index);
            if (term < it->second.terms.size()) {
                if (it->second.terms[term].type == syntax::Term::Type::GROUP) return true;
            }
        }
        pos = name.rfind('_', pos - 1);
    }
    return false;
}

static semantics::res_t::Code check_selector(const syntax::Schema& syntax, diag::Errors& errors, const semantics::Selector& selector, const bool rooted) {
    if (!rooted || selector.terms.size() == 0) return err::Code::OK;

    const auto& term = selector.terms.front();
    if (term.parent) return err::Code::OK;
    if (term.rule.size() > 0) {
        if (has_cst_rule(syntax, term.rule)) return err::Code::OK;
        errors.push_back(diag::ast_error(err::Code::GSF_INVALID_CST_RULE, { term.rule }));
        return err::Code::GSF_INVALID_CST_RULE;
    }
    if (!syntax.contains("grammar")) return err::Code::OK;
    if (term.index < syntax.at("grammar").terms.size()) return err::Code::OK;

    errors.push_back(diag::ast_error(err::Code::GSF_INVALID_CST_TERM, { std::to_string((uint16_t) term.index) }));
    return err::Code::GSF_INVALID_CST_TERM;
}

// A ruleset is built from unknown cst nodes, so only the rule names of its
// selectors can be checked.
static semantics::res_t::Code check_unrooted_selector(const syntax::Schema& syntax, diag::Errors& errors, const semantics::Selector& selector) {
    for (const auto& term : selector.terms) {
        if (term.parent || term.rule.size() == 0) continue;
        if (has_cst_rule(syntax, term.rule)) continue;
        errors.push_back(diag::ast_error(err::Code::GSF_INVALID_CST_RULE, { term.rule }));
        return err::Code::GSF_INVALID_CST_RULE;
    }
    return err::Code::OK;
}

static semantics::res_t::Code check_shaper(const syntax::Schema& syntax, diag::Errors& errors, const semantics::Shaper& shaper, const bool rooted) {
    for (const auto& it : shaper.props) {
        auto code = check_cst_ref(syntax, errors, it.second, rooted);
        if (code != err::Code::OK) return code;
    }
    return err::Code::OK;
}

static semantics::res_t::Code check_cst_ref(const syntax::Schema& syntax, diag::Errors& errors, const semantics::CSTRef& ref, const bool rooted) {
    if (ref.index() == 1) {
        return check_shaper(syntax, errors, *std::get<std::shared_ptr<semantics::Shaper>>(ref), rooted);
    }
    return check_selector(syntax, errors, std::get<semantics::Selector>(ref), rooted);
}

static semantics::res_t::Code check_transform(const syntax::Schema& syntax, diag::Errors& errors, const std::unordered_set<std::string>& names, const semantics::Transform& transform, const bool rooted) {
    switch (transform.index()) {
        case 0: return check_selector(syntax, errors, std::get<semantics::TextOfTransform>(transform).selector, rooted);
        case 1: return check_selector(syntax, errors, std::get<semantics::ValueOfTransform>(transform).selector, rooted);
        case 2: return check_selector(syntax, errors, std::get<semantics::ExistsTransform>(transform).selector, rooted);
        case 3: return check_shaper(syntax, errors, std::get<semantics::ChoiceTransform>(transform).shaper, rooted);
        case 4: {
            const auto& rule = std::get<semantics::RuleTransform>(transform);
            if (names.count(rule.rule) == 0) {
                errors.push_back(diag::ast_error(err::Code::GSF_MISSING_RULE, { rule.rule }));
                return err::Code::GSF_MISSING_RULE;
            }
            return check_cst_ref(syntax, errors, rule.cst_ref, rooted);
        }
        case 5: {
            // a reference names a rule and, below it, the prop that holds the text
            const auto& ref = std::get<semantics::RefTransform>(transform);
            if (ref.path.size() < 2) {
                std::string path;
                for (size_t i = 0; i < ref.path.size(); i++) {
                    if (i > 0) path += '.';
                    path += ref.path[i];
                }
                errors.push_back(diag::ast_error(err::Code::GSF_REF_WITHOUT_PROP, { path }));
                return err::Code::GSF_REF_WITHOUT_PROP;
            }
            return check_selector(syntax, errors, ref.selector, rooted);
        }
    }
    return err::Code::OK;
}

static semantics::res_t::Code check_prop(const syntax::Schema& syntax, diag::Errors& errors, const std::unordered_set<std::string>& names, const semantics::Prop& prop, const bool rooted) {
    if (prop.map_selector.has_value()) {
        auto code = check_selector(syntax, errors, *prop.map_selector, false);
        if (code != err::Code::OK) return code;
    }
    for (const auto& transform : prop.variant.transforms) {
        auto code = check_transform(syntax, errors, names, transform, rooted);
        if (code != err::Code::OK) return code;
    }
    return err::Code::OK;
}

static semantics::res_t::Code check_rule(const syntax::Schema& syntax, diag::Errors& errors, const std::unordered_set<std::string>& names, const semantics::Rule& rule, const bool rooted) {
    for (const auto& it : rule.props) {
        auto code = check_prop(syntax, errors, names, it.second, rooted);
        if (code != err::Code::OK) return code;
    }
    return err::Code::OK;
}

static semantics::res_t::Code check_schema(const syntax::Schema& syntax, diag::Errors& errors, const semantics::Schema& schema) {
    std::unordered_set<std::string> names;
    if (schema.root.has_value()) names.insert(schema.root->name);
    for (const auto& item : schema.rules) {
        if (item.index() == 1) names.insert(std::get<semantics::Ruleset>(item).name);
        else names.insert(std::get<semantics::Rule>(item).name);
    }

    for (const auto& item : schema.rules) {
        if (item.index() == 1) {
            for (const auto& rule : std::get<semantics::Ruleset>(item).rules) {
                if (names.count(rule.name) == 0) {
                    errors.push_back(diag::ast_error(err::Code::GSF_MISSING_RULE, { rule.name }));
                    return err::Code::GSF_MISSING_RULE;
                }
                auto code = check_unrooted_selector(syntax, errors, rule.cst_selector);
                if (code != err::Code::OK) return code;
                code = check_unrooted_selector(syntax, errors, rule.selector);
                if (code != err::Code::OK) return code;
            }
            continue;
        }
        auto code = check_rule(syntax, errors, names, std::get<semantics::Rule>(item), false);
        if (code != err::Code::OK) return code;
    }

    if (!schema.root.has_value()) return err::Code::OK;
    return check_rule(syntax, errors, names, *schema.root, true);
}

/*
    Build
*/

const semantics::res_t semantics::build(const syntax::Schema& syntax, const std::string& def, const bool strict) {
    auto cst = semantics::parse(def);
    cst_set_parents(cst);
    if (strict && cst.has_errors()) {
        return {
            .code = err::Code::GSF_SYNTAX_ERROR,
            .errors = diag::from_cst(cst, (uint32_t) def.size(), "GSF")
        };
    }
    auto schema = new semantics::Schema();

    _SMT_EACH(cst, decl, {nullptr, 0}) {
        if (decl->children.size() == 0) continue;
        const CSTNode& node = decl->children.front();
        if (node.rule == "eol") continue;
        if (node.rule == "ruleset") {
            schema->rules.push_back(get_ruleset(node, def));
        }
        else if (is_root_rule(node)) {
            schema->root.emplace(get_rule(node, def));
        }
        else {
            schema->rules.push_back(get_rule(node, def));
        }
    }

    if (!schema->root.has_value()) {
        delete schema;
        return {
            .code = err::Code::GSF_NO_ROOT_RULE,
            .errors = { diag::ast_error(err::Code::GSF_NO_ROOT_RULE) }
        };
    }

    diag::Errors errors;
    auto code = check_schema(syntax, errors, *schema);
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
