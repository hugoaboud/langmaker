#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>
#include "semantics/parser.h"
#include "semantics/writer.h"
#include "util/string.h"

/*
    Naming
*/

const semantics::Transform& first_transform(const semantics::Prop& prop) {
    return prop.variant.transforms.front();
}

const semantics::Selector transform_selector(const semantics::Prop& prop, const size_t index) {
    const auto& transform = prop.variant.transforms[index];
    switch (transform.index()) {
        case 0: return std::get<semantics::TextOfTransform>(transform).selector;
        case 1: return std::get<semantics::ValueOfTransform>(transform).selector;
        case 2: return std::get<semantics::ExistsTransform>(transform).selector;
        case 4: {
            const auto* selector = std::get_if<semantics::Selector>(&std::get<semantics::RuleTransform>(transform).cst_ref);
            return selector == nullptr ? semantics::Selector{} : *selector;
        }
        case 5: return std::get<semantics::RefTransform>(transform).selector;
    }
    return semantics::Selector{};
}

bool is_rule_prop(const semantics::Prop& prop) {
    return first_transform(prop).index() == 4;
}

bool is_choice_prop(const semantics::Prop& prop) {
    return first_transform(prop).index() == 3;
}

const std::string prop_enum(const semantics::Prop& prop) {
    return capitalize(prop.key) + "Enum";
}

/*
    Rulesets

    A ruleset is a typedef of a variant of its rules, so it is no node of its own:
    a prop that names one holds the variant itself, and not a pointer to a node.
*/

const std::unordered_set<std::string> ruleset_names(const semantics::Schema& schema) {
    std::unordered_set<std::string> names;
    for (const auto& rule : schema.rules) {
        if (rule.index() != 1) continue;
        names.insert(std::get<semantics::Ruleset>(rule).name);
    }
    return names;
}

bool is_ruleset_prop(const std::unordered_set<std::string>& rulesets, const semantics::Prop& prop) {
    if (!is_rule_prop(prop)) return false;
    return rulesets.count(std::get<semantics::RuleTransform>(first_transform(prop)).rule) > 0;
}

/*
    Selectors
*/

const std::string write_path(const semantics::Selector& selector) {
    if (selector.terms.size() == 0) return "_SMT_P0()";

    std::ostringstream ss;
    ss << "_SMT_P" << (uint16_t) selector.terms.size() << '(';
    for (const auto& it : selector.terms) {
        if (&it != &selector.terms.front()) ss << ", ";
        if (it.parent) ss << "\"^\"";
        else if (it.rule.size() == 0) ss << "nullptr";
        else ss << '"' << it.rule << '"';
        ss << ", " << (uint16_t) it.index;
    }
    ss << ')';
    return ss.str();
}

/** The ast selector of a `ref` prop, as the macros of `semantics/impl.h` take it. */
const std::string write_ast_path(const std::vector<std::string>& path) {
    std::ostringstream ss;
    ss << "_SMT_A" << (uint16_t) path.size() << '(';
    for (const auto& it : path) {
        if (&it != &path.front()) ss << ", ";
        ss << '"' << it << '"';
    }
    ss << ')';
    return ss.str();
}

/*
    Shapers
*/

const std::string write_shaper(const semantics::Shaper& shaper, std::ostringstream& support, uint16_t& count) {
    std::ostringstream ss;
    bool first = true;
    for (const auto& it : shaper.props) {
        if (!first) ss << ", ";
        first = false;
        ss << "{\"" << it.first << "\", ";
        if (it.second.index() == 0) {
            ss << write_path(std::get<semantics::Selector>(it.second)) << ", nullptr, 0}";
            continue;
        }
        const auto& nested = *std::get<std::shared_ptr<semantics::Shaper>>(it.second);
        std::ostringstream name;
        name << "_shape_" << (uint16_t) count++;
        auto nested_props = write_shaper(nested, support, count);
        support << "static const smt::Shape " << name.str() << "[] = { " << nested_props << " };" << std::endl;
        ss << "{}, " << name.str() << ", " << nested.props.size() << "}";
    }
    return ss.str();
}

/*
    Header
*/

const std::string write_header_prop_enum(const semantics::Prop& prop) {
    if (!is_choice_prop(prop)) return "";

    std::ostringstream ss;
    ss << "enum class " << prop_enum(prop) << " { ";
    for (const auto& it : std::get<semantics::ChoiceTransform>(first_transform(prop)).shaper.props) {
        ss << it.first << ", ";
    }
    ss << "NONE };" << std::endl;
    return ss.str();
}

const std::string write_header_prop_type(const std::string& langname, const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets) {
    std::string element = "";
    switch (first_transform(prop).index()) {
        case 0: element = "Text"; break;
        case 1: element = "int"; break;
        case 2: element = "bool"; break;
        case 3: element = prop_enum(prop); break;
        case 4: {
            const std::string& rule = std::get<semantics::RuleTransform>(first_transform(prop)).rule;
            element = langname + "::" + rule + (is_ruleset_prop(rulesets, prop) ? "" : "*");
            break;
        }
        case 5: element = "ASTRef*"; break;
    }
    switch (prop.cardinality) {
        case semantics::Prop::LIST: element = "std::vector<" + element + ">"; break;
        case semantics::Prop::MAP: element = "std::map<std::string, " + element + ">"; break;
        default: break;
    }
    return element;
}

const std::string write_header_prop_default(const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets) {
    if (prop.cardinality != semantics::Prop::SINGLE) return "{}";
    switch (first_transform(prop).index()) {
        case 0: return "{}";
        case 1: return "0x0";
        case 2: return "false";
        case 3: return prop_enum(prop) + "::NONE";
        case 4: return is_ruleset_prop(rulesets, prop) ? "{}" : "nullptr";
        case 5: return "nullptr";
    }
    return "{}";
}

const std::string write_header_prop(const std::string& langname, const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets) {
    std::ostringstream ss;
    ss << write_header_prop_type(langname, prop, rulesets) << ' ' << prop.key;
    ss << " = " << write_header_prop_default(prop, rulesets) << ';' << std::endl;
    return ss.str();
}

const std::string write_header_rule(const std::string& langname, const semantics::Rule& rule, const std::unordered_set<std::string>& rulesets, const bool root = false) {
    std::ostringstream ss;
    ss << "struct " << rule.name << " : public ASTNode {" << std::endl;
    for (const auto& it : rule.props) {
        ss << "  " << write_header_prop_enum(it.second);
    }
    for (const auto& it : rule.props) {
        ss << "  " << write_header_prop(langname, it.second, rulesets);
    }
    if (root) {
        ss << std::endl;
        ss << "  // the text of the tree and its errors, shared by every node below" << std::endl;
        ss << "  std::shared_ptr<ASTSource> owner;" << std::endl;
    }
    ss << std::endl;
    ss << "  __" << langname << (root ? "_ROOT_NODE(" : "_NODE(") << rule.name << ")" << std::endl;
    ss << "};" << std::endl;
    return ss.str();
}

const std::string write_header_ruleset(const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << "// a ruleset is a union of rules, and no node of its own" << std::endl;
    ss << "typedef std::variant<";
    for (const auto& it : ruleset.rules) {
        ss << it.name << '*';
        if (&it != &ruleset.rules.back()) ss << ", ";
    }
    ss << "> " << ruleset.name << ';' << std::endl;
    return ss.str();
}

// A ruleset is a typedef of its rules, so only the rules are declared here
const std::string write_fwd_declarations(const semantics::Schema& schema) {
    std::ostringstream ss;
    if (schema.root.has_value()) ss << "struct " << schema.root->name << ';' << std::endl;
    for (const auto& rule : schema.rules) {
        if (rule.index() != 0) continue;
        ss << "struct " << std::get<semantics::Rule>(rule).name << ';' << std::endl;
    }
    return ss.str();
}

/*
    CPP Fields
*/

bool is_checked(const semantics::Prop& prop) {
    for (size_t i = 0; i < prop.variant.transforms.size(); i++) {
        const auto& transform = prop.variant.transforms[i];
        if (transform.index() == 2) return false;
        if (transform.index() == 3) return false;
        if (transform_selector(prop, i).terms.size() == 0) return false;
    }
    return true;
}

const std::string write_field_name(const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets) {
    const bool map = prop.cardinality == semantics::Prop::MAP;
    switch (first_transform(prop).index()) {
        case 0: return map ? "_SMT_FIELD_TEXT_MAP" : "_SMT_FIELD_TEXT";
        case 1: return map ? "_SMT_FIELD_VALUE_MAP" : "_SMT_FIELD_VALUE";
        case 2: return map ? "_SMT_FIELD_BOOL_MAP" : "_SMT_FIELD_BOOL";
        case 3: return map ? "_SMT_FIELD_CHOICE_MAP" : "_SMT_FIELD_CHOICE";
        case 4: {
            if (!is_ruleset_prop(rulesets, prop)) return map ? "_SMT_FIELD_RULE_MAP" : "_SMT_FIELD_RULE";
            return map ? "_SMT_FIELD_UNION_MAP" : "_SMT_FIELD_UNION";
        }
        case 5: return "_SMT_FIELD_REF";
    }
    return "";
}

const std::string write_choice_alts(const semantics::Prop& prop) {
    std::ostringstream ss;
    bool first = true;
    for (const auto& it : std::get<semantics::ChoiceTransform>(first_transform(prop)).shaper.props) {
        if (!first) ss << ", ";
        first = false;
        ss << "_SMT_ALT(" << write_path(std::get<semantics::Selector>(it.second)) << ')';
    }
    return ss.str();
}

const std::string write_field_alts(const semantics::Prop& prop, std::ostringstream& support, uint16_t& count) {
    if (is_choice_prop(prop)) return write_choice_alts(prop);

    std::ostringstream ss;
    for (size_t i = 0; i < prop.variant.transforms.size(); i++) {
        if (i > 0) ss << ", ";
        const auto& transform = prop.variant.transforms[i];
        const std::string path = write_path(transform_selector(prop, i));

        const auto* rule = std::get_if<semantics::RuleTransform>(&transform);
        if (rule != nullptr && rule->cst_ref.index() == 1) {
            const auto& shaper = *std::get<std::shared_ptr<semantics::Shaper>>(rule->cst_ref);
            std::ostringstream name;
            name << "_shape_" << (uint16_t) count++;
            auto props = write_shaper(shaper, support, count);
            support << "static const smt::Shape " << name.str() << "[] = { " << props << " };" << std::endl;
            ss << "_SMT_ALT_SHAPE(" << path << ", " << name.str() << ", " << shaper.props.size() << ')';
            continue;
        }
        ss << "_SMT_ALT(" << path << ')';
    }
    return ss.str();
}

const std::string write_field(const std::string& langname, const semantics::Rule& rule, const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets, std::ostringstream& support, uint16_t& count) {
    std::ostringstream ss;
    ss << write_field_name(prop, rulesets) << '(' << rule.name << ", " << prop.key << ", ";
    if (is_rule_prop(prop)) {
        ss << std::get<semantics::RuleTransform>(first_transform(prop)).rule << ", ";
    }
    if (is_choice_prop(prop)) {
        ss << rule.name << "::" << prop_enum(prop) << ", _" << prop.key << "_labels, ";
        ss << (uint16_t) std::get<semantics::ChoiceTransform>(first_transform(prop)).shaper.props.size() + 1 << ", ";
    }
    if (first_transform(prop).index() == 5) {
        ss << write_ast_path(std::get<semantics::RefTransform>(first_transform(prop)).path) << ", ";
    }
    ss << (prop.optional ? "_SMT_OPT" : "_SMT_REQ") << ", ";
    ss << (is_checked(prop) ? "_SMT_CHECKED" : "_SMT_UNCHECKED") << ", ";
    if (prop.cardinality == semantics::Prop::MAP) {
        ss << write_path(*prop.map_selector) << ", ";
    }
    ss << write_field_alts(prop, support, count) << ')';
    return ss.str();
}

const std::string write_labels(const semantics::Prop& prop) {
    if (!is_choice_prop(prop)) return "";

    std::ostringstream ss;
    ss << "static const char* const _" << prop.key << "_labels[] = { ";
    for (const auto& it : std::get<semantics::ChoiceTransform>(first_transform(prop)).shaper.props) {
        ss << '"' << it.first << "\", ";
    }
    ss << "\"NONE\" };" << std::endl;
    return ss.str();
}

const std::string write_fields(const std::string& langname, const semantics::Rule& rule, const std::unordered_set<std::string>& rulesets, std::ostringstream& support, uint16_t& count) {
    std::ostringstream ss;
    for (const auto& it : rule.props) {
        ss << write_labels(it.second);
    }
    ss << "static constexpr auto _fields_" << rule.name << " = std::make_tuple(" << std::endl;
    bool first = true;
    for (const auto& it : rule.props) {
        if (!first) ss << ',' << std::endl;
        first = false;
        ss << "  " << pad(write_field(langname, rule, it.second, rulesets, support, count), "  ", "  ");
    }
    ss << std::endl << ");" << std::endl;
    return ss.str();
}

/*
    CPP Nodes
*/

const std::string write_node(const semantics::Rule& rule, const semantics::writer::Config& config, const bool root = false) {
    std::ostringstream ss;
    if (root) switch (config.on_error) {
        case semantics::writer::Config::OnError::FAIL: ss << "_SMT_ROOT_NODE_FAIL("; break;
        case semantics::writer::Config::OnError::STOP: ss << "_SMT_ROOT_NODE("; break;
        case semantics::writer::Config::OnError::CONTINUE: ss << "_SMT_ROOT_NODE_CONTINUE("; break;
    }
    else switch (config.on_error) {
        case semantics::writer::Config::OnError::FAIL: ss << "_SMT_NODE_FAIL("; break;
        case semantics::writer::Config::OnError::STOP: ss << "_SMT_NODE("; break;
        case semantics::writer::Config::OnError::CONTINUE: ss << "_SMT_NODE_CONTINUE("; break;
    }
    ss << rule.name << ", _fields_" << rule.name << ')' << std::endl;
    return ss.str();
}

// A ruleset is no node: its builder lives in `smt::Ruleset`, outside the
// language namespace, so the rules it builds are named in full.
const std::string write_union(const std::string& langname, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << "_SMT_UNION(" << langname << "::" << ruleset.name << ',';
    for (const auto& it : ruleset.rules) {
        ss << std::endl << "  _SMT_CASE(" << langname << "::" << it.name << ", " << write_path(it.selector) << ')';
    }
    ss << std::endl << ')' << std::endl;
    return ss.str();
}

/*
    CPP
*/

const std::string write_build(const std::string& langname, const semantics::Rule& grammar_rule);

const std::string write_cpp(const std::string& langname, const semantics::Schema& schema, const semantics::Rule& grammar_rule, const semantics::writer::Config& config) {
    std::ostringstream support;
    std::ostringstream ss;
    uint16_t count = 0;

    const auto rulesets = ruleset_names(schema);

    std::vector<const semantics::Rule*> rules;
    for (const auto& rule : schema.rules) {
        if (rule.index() != 0) continue;
        rules.push_back(&std::get<semantics::Rule>(rule));
    }
    if (schema.root.has_value()) rules.push_back(&*schema.root);

    std::ostringstream nodes;
    for (const auto* rule : rules) {
        nodes << write_fields(langname, *rule, rulesets, support, count) << std::endl;
        nodes << pad(write_node(*rule, config, rule == &grammar_rule), "  ", "  ") << std::endl;
    }

    // the builder of a ruleset comes before the nodes that hold one
    std::ostringstream unions;
    for (const auto& rule : schema.rules) {
        if (rule.index() != 1) continue;
        unions << write_union(langname, std::get<semantics::Ruleset>(rule)) << std::endl;
    }

    ss << "#include \"" << (config.header_path.size() > 0 ? config.header_path : langname + ".h") << '"' << std::endl;
    ss << "#include \"util/string.h\"" << std::endl;
    ss << "#include \"semantics/impl.h\"" << std::endl;
    ss << std::endl;
    ss << unions.str();
    ss << "namespace " << langname << " {" << std::endl;
    ss << std::endl;
    ss << support.str();
    if (support.str().size() > 0) ss << std::endl;
    ss << nodes.str();
    if (config.build_function) ss << write_build(langname, grammar_rule);
    ss << std::endl;
    ss << '}' << std::endl;
    ss << std::endl;
    return ss.str();
}

/*
    Build
*/

const std::string write_build(const std::string& langname, const semantics::Rule& grammar_rule) {
    std::ostringstream ss;
    ss << "const " << grammar_rule.name << " build(std::string input) {" << std::endl;
    ss << "  CSTNode cst = parse(input);" << std::endl;
    ss << "  cst_set_parents(cst);" << std::endl;
    ss << "  " << grammar_rule.name << " ast(cst, std::move(input));" << std::endl;
    ss << "  ast::link_refs(ast);" << std::endl;
    ss << "  return ast;" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

/*
    Parser
*/

semantics::writer::res_t semantics::write_parser(const std::string& langname, const syntax::Schema& syntax, std::string def, const semantics::writer::Config& config) {

    // Build semantics schema
    auto res = semantics::build(syntax, def, config.on_error != semantics::writer::Config::OnError::CONTINUE);
    if (res.code != err::Code::OK) {
        delete res.schema;
        return {
            .code = err::Code::GSF_SEMANTICS_ERROR,
            .semantics_error_code = res.code,
            .errors = res.errors
        };
    }

    // Assert semantics contains a root rule
    if (!res.schema->root.has_value()) {
        delete res.schema;
        return {
            .code = err::Code::GSF_NO_ROOT_RULE,
            .semantics_error_code = err::Code::OK,
            .errors = { diag::ast_error(err::Code::GSF_NO_ROOT_RULE) }
        };
    }

    auto& grammar_rule = *res.schema->root;
    const auto rulesets = ruleset_names(*res.schema);

    // HEADER

    std::ostringstream header;

    header << "#include \"ast.h\"" << std::endl;
    header << "#include <map>" << std::endl;
    header << "#include <memory>" << std::endl;
    header << "#include <variant>" << std::endl;
    header << std::endl;

    const auto rest = [](const std::string& ctor) {
        std::ostringstream ss;
        ss << "    " << ctor << " \\" << std::endl;
        ss << "    ~NAME(); \\" << std::endl;
        ss << "    const std::string to_str() const; \\" << std::endl;
        ss << "    const std::string to_json() const; \\" << std::endl;
        ss << "    const char* rule() const; \\" << std::endl;
        ss << "    void collect_children(std::vector<const ASTNode*>& out) const; \\" << std::endl;
        ss << "    bool prop_text(const char* key, Text& out) const; \\" << std::endl;
        ss << "    bool prop_node(const char* key, const ASTNode*& out) const; \\" << std::endl;
        ss << "    void collect_props(std::vector<FlatProp>& out) const;" << std::endl;
        return ss.str();
    };
    header << "#define __" << langname << "_NODE(NAME) \\" << std::endl;
    header << rest("NAME(const CSTNode& cst, ASTSource& source);");
    header << std::endl;
    header << "#define __" << langname << "_ROOT_NODE(NAME) \\" << std::endl;
    header << rest("NAME(const CSTNode& cst, std::string input);");
    header << std::endl;

    header << "namespace " << langname << " {" << std::endl;
    header << std::endl;

    // > forward declarations
    header << pad(write_fwd_declarations(*res.schema), "  ", "  ");
    header << std::endl;

    // > rulesets, before the rules that may hold one
    for (const auto& rule : res.schema->rules) {
        if (rule.index() != 1) continue;
        header << pad(write_header_ruleset(std::get<semantics::Ruleset>(rule)), "  ", "  ");
        header << std::endl;
    }

    // > rules
    for (const auto& rule : res.schema->rules) {
        if (rule.index() != 0) continue;
        header << pad(write_header_rule(langname, std::get<semantics::Rule>(rule), rulesets), "  ", "  ");
        header << std::endl;
    }
    header << pad(write_header_rule(langname, grammar_rule, rulesets, true), "  ", "  ");
    header << std::endl;

    // > build
    header << "  const " << grammar_rule.name << " build(std::string input);" << std::endl;

    header << '}' << std::endl;

    // CPP

    // > nodes and build
    const std::string cpp = write_cpp(langname, *res.schema, grammar_rule, config);

    return {
        .code = err::Code::OK,
        .semantics_error_code = err::Code::OK,
        .schema = res.schema,
        .header = header.str(),
        .cpp = cpp
    };
}
