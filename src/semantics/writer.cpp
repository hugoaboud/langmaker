#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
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
    }
    return semantics::Selector{};
}

const semantics::Selector prop_selector(const semantics::Prop& prop) {
    return transform_selector(prop, 0);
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

const semantics::Rule* find_rule(const semantics::Schema& schema, const std::string& name) {
    if (schema.root.has_value() && schema.root->name == name) return &*schema.root;
    for (const auto& rule : schema.rules) {
        if (rule.index() != 0) continue;
        if (std::get<semantics::Rule>(rule).name == name) return &std::get<semantics::Rule>(rule);
    }
    return nullptr;
}

/*
    Selectors
*/

const std::string write_selector(const semantics::Selector& selector) {
    std::ostringstream ss;
    for (const auto& it : selector.terms) {
        if (&it != &selector.terms.front()) ss << ", ";
        if (it.rule.size() == 0) ss << "{nullptr, " << (uint16_t) it.index << "}";
        else ss << "{\"" << it.rule << "\", " << (uint16_t) it.index << "}";
    }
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
            ss << "{" << write_selector(std::get<semantics::Selector>(it.second)) << "}, nullptr, 0}";
            continue;
        }
        const auto& nested = *std::get<std::shared_ptr<semantics::Shaper>>(it.second);
        std::ostringstream name;
        name << "_shaper_" << (uint16_t) count++;
        auto nested_props = write_shaper(nested, support, count);
        support << "static const smt::Prop " << name.str() << "[] = { " << nested_props << " };" << std::endl;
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

const std::string write_header_prop_type(const std::string& langname, const semantics::Prop& prop) {
    std::string element = "";
    switch (first_transform(prop).index()) {
        case 0: element = "std::string"; break;
        case 1: element = "int"; break;
        case 2: element = "bool"; break;
        case 3: element = prop_enum(prop); break;
        case 4: element = langname + "::" + std::get<semantics::RuleTransform>(first_transform(prop)).rule + "*"; break;
    }
    switch (prop.cardinality) {
        case semantics::Prop::LIST: element = "std::vector<" + element + ">"; break;
        case semantics::Prop::MAP: element = "std::map<std::string, " + element + ">"; break;
        default: break;
    }
    return element;
}

const std::string write_header_prop_default(const semantics::Prop& prop) {
    if (prop.cardinality != semantics::Prop::SINGLE) return "{}";
    switch (first_transform(prop).index()) {
        case 0: return "\"\"";
        case 1: return "0x0";
        case 2: return "false";
        case 3: return prop_enum(prop) + "::NONE";
        case 4: return "nullptr";
    }
    return "{}";
}

const std::string write_header_prop(const std::string& langname, const semantics::Prop& prop) {
    std::ostringstream ss;
    ss << write_header_prop_type(langname, prop) << ' ' << prop.key;
    ss << " = " << write_header_prop_default(prop) << ';' << std::endl;
    return ss.str();
}

const std::string write_header_rule(const std::string& langname, const semantics::Rule& rule) {
    std::ostringstream ss;
    ss << "struct " << rule.name << " : public ASTNode {" << std::endl;
    for (const auto& it : rule.props) {
        ss << "  " << write_header_prop_enum(it.second);
    }
    for (const auto& it : rule.props) {
        ss << "  " << write_header_prop(langname, it.second);
    }
    ss << std::endl;
    ss << "  __" << langname << "_NODE(" << rule.name << ")" << std::endl;
    ss << "};" << std::endl;
    return ss.str();
}

const std::string write_header_ruleset(const std::string& langname, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << "struct " << ruleset.name << " : public ASTNode {" << std::endl;
    ss << "  std::variant<";
    for (const auto& it : ruleset.rules) {
        ss << it << '*';
        if (&it != &ruleset.rules.back()) ss << ", ";
    }
    ss << "> node;" << std::endl;
    ss << std::endl;
    ss << "  __" << langname << "_NODE(" << ruleset.name << ")" << std::endl;
    ss << "};" << std::endl;
    return ss.str();
}

const std::string write_fwd_declarations(const semantics::Schema& schema) {
    std::ostringstream ss;
    if (schema.root.has_value()) ss << "struct " << schema.root->name << ';' << std::endl;
    for (const auto& rule : schema.rules) {
        switch (rule.index()) {
            case 0: ss << "struct " << std::get<semantics::Rule>(rule).name << ';' << std::endl; break;
            case 1: ss << "struct " << std::get<semantics::Ruleset>(rule).name << ';' << std::endl; break;
        }
    }
    return ss.str();
}

/*
    CPP Transformers
*/

const std::string write_cpp_transform_value(const semantics::Prop& prop, const size_t index, const std::string& node, std::ostringstream& support, uint16_t& count) {
    const auto& transform = prop.variant.transforms[index];
    std::ostringstream ss;
    switch (transform.index()) {
        case 0: ss << "_SMT_TEXT(" << node << ')'; break;
        case 1: ss << "_SMT_VALUE(" << node << ')'; break;
        case 2: ss << "true"; break;
        case 3: ss << "_SMT_CHOICE(" << node << ", " << prop_enum(prop) << ", " << write_shaper(std::get<semantics::ChoiceTransform>(transform).shaper, support, count) << ')'; break;
        case 4: {
            const auto& rule = std::get<semantics::RuleTransform>(transform);
            if (rule.cst_ref.index() == 0) {
                ss << "_SMT_RULE(" << node << ", " << rule.rule << ')';
                break;
            }
            const auto& shaper = *std::get<std::shared_ptr<semantics::Shaper>>(rule.cst_ref);
            ss << "_SMT_RULE_SHAPE(" << node << ", " << rule.rule << ", " << write_shaper(shaper, support, count) << ')';
            break;
        }
    }
    return ss.str();
}

/*
    CPP Constructors
*/

const std::string write_cpp_prop_chain(const semantics::Prop& prop, const size_t index, std::ostringstream& support, uint16_t& count) {
    if (index >= prop.variant.transforms.size()) return "";

    const auto& transform = prop.variant.transforms[index];
    std::ostringstream ss;

    if (transform.index() == 3) {
        ss << prop.key << " = " << write_cpp_transform_value(prop, index, "cst", support, count) << ';';
        return ss.str();
    }

    const std::string path = write_selector(transform_selector(prop, index));
    if (path.size() == 0) {
        ss << prop.key << " = " << write_cpp_transform_value(prop, index, "cst", support, count) << ';';
        return ss.str();
    }

    std::ostringstream node;
    node << '_' << prop.key << '_' << (uint16_t) index;

    ss << "_SMT_SELECT(cst, " << node.str() << ", " << path << ')' << std::endl;
    ss << "if (" << node.str() << " != nullptr) " << prop.key << " = " << write_cpp_transform_value(prop, index, '*' + node.str(), support, count) << ';';

    auto next = write_cpp_prop_chain(prop, index + 1, support, count);
    if (next.size() > 0) {
        ss << std::endl << "else {" << std::endl << pad(next, "  ", "  ") << std::endl << '}';
    }
    return ss.str();
}

const std::string write_cpp_prop_list(const semantics::Prop& prop, std::ostringstream& support, uint16_t& count) {
    std::ostringstream ss;
    ss << "_SMT_EACH(cst, _" << prop.key << ", " << write_selector(prop_selector(prop)) << ") {" << std::endl;
    ss << "  " << prop.key << ".push_back(" << write_cpp_transform_value(prop, 0, "*_" + prop.key, support, count) << ");" << std::endl;
    ss << '}';
    return ss.str();
}

const std::string write_cpp_prop_map(const semantics::Prop& prop, std::ostringstream& support, uint16_t& count) {
    std::ostringstream ss;
    ss << "_SMT_EACH(cst, _" << prop.key << ", " << write_selector(prop_selector(prop)) << ") {" << std::endl;
    ss << "  " << prop.key << "[_SMT_TEXT(*_" << prop.key << ", " << write_selector(*prop.map_selector) << ")] = ";
    ss << write_cpp_transform_value(prop, 0, "*_" + prop.key, support, count) << ';' << std::endl;
    ss << '}';
    return ss.str();
}

const std::string write_cpp_prop_constructor(const semantics::Prop& prop, std::ostringstream& support, uint16_t& count) {
    switch (prop.cardinality) {
        case semantics::Prop::LIST: return write_cpp_prop_list(prop, support, count);
        case semantics::Prop::MAP: return write_cpp_prop_map(prop, support, count);
        default: break;
    }
    return write_cpp_prop_chain(prop, 0, support, count);
}

/*
    CPP Destructors
*/

const std::string write_cpp_prop_destructor(const semantics::Prop& prop) {
    if (!is_rule_prop(prop)) return "";

    std::ostringstream ss;
    switch (prop.cardinality) {
        case semantics::Prop::LIST: ss << "for (const auto& it: " << prop.key << ") delete it;"; break;
        case semantics::Prop::MAP: ss << "for (const auto& it: " << prop.key << ") delete it.second;"; break;
        default: ss << "delete " << prop.key << ';'; break;
    }
    return ss.str();
}

/*
    CPP Printers
*/

const std::string write_cpp_print_value(const semantics::Prop& prop, const std::string& value) {
    std::ostringstream ss;
    switch (first_transform(prop).index()) {
        case 0: ss << "\"'\" << " << value << " << \"'\""; break;
        case 1: ss << value; break;
        case 2: ss << '(' << value << " ? \"true\" : \"false\")"; break;
        case 3: ss << '_' << prop.key << "_labels[(size_t) " << value << ']'; break;
        case 4: ss << '(' << value << " != nullptr ? pad(" << value << "->to_str()) : \"\")"; break;
    }
    return ss.str();
}

const std::string write_cpp_prop_print(const semantics::Prop& prop) {
    std::ostringstream ss;

    if (prop.cardinality == semantics::Prop::LIST) {
        ss << "ss << \"  " << prop.key << ": [\";" << std::endl;
        ss << "for (const auto& it: " << prop.key << ") ss << " << write_cpp_print_value(prop, "it") << " << ',';" << std::endl;
        ss << "ss << \"]\" << std::endl;" << std::endl;
        return ss.str();
    }

    if (prop.cardinality == semantics::Prop::MAP) {
        ss << "ss << \"  " << prop.key << ": {\";" << std::endl;
        ss << "for (const auto& it: " << prop.key << ") ss << it.first << \": \" << " << write_cpp_print_value(prop, "it.second") << " << ',';" << std::endl;
        ss << "ss << \"}\" << std::endl;" << std::endl;
        return ss.str();
    }

    ss << "ss << \"  " << prop.key << ": \" << " << write_cpp_print_value(prop, prop.key) << " << std::endl;" << std::endl;
    return ss.str();
}

const std::string write_cpp_prop_labels(const semantics::Prop& prop) {
    if (!is_choice_prop(prop)) return "";

    std::ostringstream ss;
    ss << "static const char* const _" << prop.key << "_labels[] = { ";
    for (const auto& it : std::get<semantics::ChoiceTransform>(first_transform(prop)).shaper.props) {
        ss << '"' << it.first << "\", ";
    }
    ss << "\"NONE\" };" << std::endl;
    return ss.str();
}

/*
    CPP JSON
*/

const std::string write_cpp_json_quote(const std::string& value) {
    return "\"\\\"\" << " + value + " << \"\\\"\"";
}

const std::string write_cpp_json_value(const semantics::Prop& prop, const std::string& value) {
    std::ostringstream ss;
    switch (first_transform(prop).index()) {
        case 0: ss << write_cpp_json_quote("json_escape(" + value + ")"); break;
        case 1: ss << value; break;
        case 2: ss << '(' << value << " ? \"true\" : \"false\")"; break;
        case 3: ss << write_cpp_json_quote('_' + prop.key + "_labels[(size_t) " + value + ']'); break;
        case 4: ss << '(' << value << " != nullptr ? " << value << "->to_json() : std::string(\"null\"))"; break;
    }
    return ss.str();
}

const std::string write_cpp_prop_json(const semantics::Prop& prop) {
    std::ostringstream ss;

    if (prop.cardinality == semantics::Prop::LIST) {
        ss << "ss << \",\\\"" << prop.key << "\\\":[\";" << std::endl;
        ss << "for (size_t i = 0; i < this->" << prop.key << ".size(); i++) {" << std::endl;
        ss << "  if (i > 0) ss << ',';" << std::endl;
        ss << "  ss << " << write_cpp_json_value(prop, "this->" + prop.key + "[i]") << ';' << std::endl;
        ss << '}' << std::endl;
        ss << "ss << ']';" << std::endl;
        return ss.str();
    }

    if (prop.cardinality == semantics::Prop::MAP) {
        ss << "ss << \",\\\"" << prop.key << "\\\":{\";" << std::endl;
        ss << "for (auto it = this->" << prop.key << ".begin(); it != this->" << prop.key << ".end(); ++it) {" << std::endl;
        ss << "  if (it != this->" << prop.key << ".begin()) ss << ',';" << std::endl;
        ss << "  ss << \"\\\"\" << json_escape(it->first) << \"\\\":\" << " << write_cpp_json_value(prop, "it->second") << ';' << std::endl;
        ss << '}' << std::endl;
        ss << "ss << '}';" << std::endl;
        return ss.str();
    }

    ss << "ss << \",\\\"" << prop.key << "\\\":\" << " << write_cpp_json_value(prop, "this->" + prop.key) << ';' << std::endl;
    return ss.str();
}

/*
    CPP Error Collectors
*/

const std::string write_cpp_prop_errors(const semantics::Prop& prop) {
    if (first_transform(prop).index() != 4) return "";

    std::ostringstream ss;
    switch (prop.cardinality) {
        case semantics::Prop::LIST: ss << "for (const auto& it : this->" << prop.key << ") if (it != nullptr) it->collect_errors(out);"; break;
        case semantics::Prop::MAP: ss << "for (const auto& it : this->" << prop.key << ") if (it.second != nullptr) it.second->collect_errors(out);"; break;
        default: ss << "if (this->" << prop.key << " != nullptr) this->" << prop.key << "->collect_errors(out);"; break;
    }
    return ss.str();
}

const std::string write_cpp_rule_errors(const std::string& langname, const semantics::Rule& rule) {
    std::ostringstream ss;
    ss << "void " << langname << "::" << rule.name << "::collect_errors(std::vector<ASTError>& out) const {" << std::endl;
    ss << "  ASTNode::collect_errors(out);" << std::endl;
    for (const auto& it : rule.props) {
        auto code = write_cpp_prop_errors(it.second);
        if (code.size() == 0) continue;
        ss << "  " << code << std::endl;
    }
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_ruleset_errors(const std::string& langname, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << "void " << langname << "::" << ruleset.name << "::collect_errors(std::vector<ASTError>& out) const {" << std::endl;
    ss << "  ASTNode::collect_errors(out);" << std::endl;
    ss << "  std::visit([&out](auto&& it) { if (it != nullptr) it->collect_errors(out); }, this->node);" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

/*
    CPP Node Collectors
*/

const std::string write_cpp_prop_nodes(const semantics::Prop& prop) {
    if (first_transform(prop).index() != 4) return "";

    std::ostringstream ss;
    switch (prop.cardinality) {
        case semantics::Prop::LIST: ss << "for (const auto& it : this->" << prop.key << ") if (it != nullptr) it->collect_nodes(out);"; break;
        case semantics::Prop::MAP: ss << "for (const auto& it : this->" << prop.key << ") if (it.second != nullptr) it.second->collect_nodes(out);"; break;
        default: ss << "if (this->" << prop.key << " != nullptr) this->" << prop.key << "->collect_nodes(out);"; break;
    }
    return ss.str();
}

const std::string write_cpp_rule_nodes(const std::string& langname, const semantics::Rule& rule) {
    std::ostringstream ss;
    ss << "const char* " << langname << "::" << rule.name << "::rule() const {" << std::endl;
    ss << "  return \"" << rule.name << "\";" << std::endl;
    ss << '}' << std::endl;
    ss << "void " << langname << "::" << rule.name << "::collect_nodes(std::vector<const ASTNode*>& out) const {" << std::endl;
    ss << "  ASTNode::collect_nodes(out);" << std::endl;
    for (const auto& it : rule.props) {
        auto code = write_cpp_prop_nodes(it.second);
        if (code.size() == 0) continue;
        ss << "  " << code << std::endl;
    }
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_ruleset_nodes(const std::string& langname, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << "const char* " << langname << "::" << ruleset.name << "::rule() const {" << std::endl;
    ss << "  return \"" << ruleset.name << "\";" << std::endl;
    ss << '}' << std::endl;
    ss << "void " << langname << "::" << ruleset.name << "::collect_nodes(std::vector<const ASTNode*>& out) const {" << std::endl;
    ss << "  ASTNode::collect_nodes(out);" << std::endl;
    ss << "  std::visit([&out](auto&& it) { if (it != nullptr) it->collect_nodes(out); }, this->node);" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

/*
    CPP Rules
*/

const std::string write_cpp_rule_check(const semantics::Rule& rule);
const std::string write_cpp_prop_check(const semantics::Prop& prop);

const std::string write_cpp_rule_constructor(const std::string& langname, const semantics::Rule& rule, const semantics::writer::Config& config, std::ostringstream& support, uint16_t& count) {
    std::ostringstream ss;
    ss << langname << "::" << rule.name << "::" << rule.name << "(const CSTNode& cst, const std::string& input): ASTNode(cst) {" << std::endl;

    if (config.on_error == semantics::writer::Config::OnError::FAIL) {
        auto check = write_cpp_rule_check(rule);
        if (check != "true") {
            ss << "  if (!(" << check << ")) { ast_error(this->errors, cst.start, \"" << rule.name;
            ss << ": required props did not resolve\"); return; }" << std::endl;
        }
    }

    for (const auto& it : rule.props) {
        auto code = write_cpp_prop_constructor(it.second, support, count);
        if (code.size() == 0) continue;
        ss << pad(code, "  ", "  ") << std::endl;
        if (config.on_error != semantics::writer::Config::OnError::STOP) continue;
        if (it.second.optional) continue;
        auto check = write_cpp_prop_check(it.second);
        if (check.size() == 0) continue;
        ss << "  if (!(" << check << ")) { ast_error(this->errors, cst.start, \"" << rule.name << '.' << it.second.key;
        ss << ": no match\"); return; }" << std::endl;
    }
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_rule_destructor(const std::string& langname, const semantics::Rule& rule) {
    std::ostringstream ss;
    ss << langname << "::" << rule.name << "::~" << rule.name << "() {" << std::endl;
    for (const auto& it : rule.props) {
        auto code = write_cpp_prop_destructor(it.second);
        if (code.size() == 0) continue;
        ss << "  " << code << std::endl;
    }
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_rule_print(const std::string& langname, const semantics::Rule& rule) {
    std::ostringstream ss;
    ss << "const std::string " << langname << "::" << rule.name << "::to_str() const {" << std::endl;
    ss << "  std::ostringstream ss;" << std::endl;
    for (const auto& it : rule.props) {
        auto code = write_cpp_prop_labels(it.second);
        if (code.size() == 0) continue;
        ss << pad(code, "  ", "  ");
    }
    ss << "  ss << \"" << rule.name << "{\" << std::endl;" << std::endl;
    for (const auto& it : rule.props) {
        ss << pad(write_cpp_prop_print(it.second), "  ", "  ");
    }
    ss << "  ss << \"}\";" << std::endl;
    ss << "  return ss.str();" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_rule_json(const std::string& langname, const semantics::Rule& rule) {
    std::ostringstream ss;
    ss << "const std::string " << langname << "::" << rule.name << "::to_json() const {" << std::endl;
    ss << "  std::ostringstream ss;" << std::endl;
    for (const auto& it : rule.props) {
        auto code = write_cpp_prop_labels(it.second);
        if (code.size() == 0) continue;
        ss << pad(code, "  ", "  ");
    }
    ss << "  ss << \"{\\\"$\\\":\\\"" << rule.name << "\\\"\";" << std::endl;
    for (const auto& it : rule.props) {
        ss << pad(write_cpp_prop_json(it.second), "  ", "  ");
    }
    ss << "  json_write_errors(ss, this->errors);" << std::endl;
    ss << "  ss << '}';" << std::endl;
    ss << "  return ss.str();" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

/*
    CPP Rulesets
*/

/*
    CPP Checks
*/

const std::string write_cpp_transform_check(const semantics::Prop& prop, const size_t index) {
    const auto& transform = prop.variant.transforms[index];
    if (transform.index() == 2) return "";  // exists
    if (transform.index() == 3) return "";  // choice

    const std::string path = write_selector(transform_selector(prop, index));
    if (path.size() == 0) return "";        // parent

    std::ostringstream ss;
    if (prop.cardinality == semantics::Prop::SINGLE) ss << "smt::select(cst, {" << path << "}) != nullptr";
    else ss << "smt::select_all(cst, {" << path << "}).size() > 0";
    return ss.str();
}

const std::string write_cpp_prop_check(const semantics::Prop& prop) {
    std::ostringstream ss;
    bool first = true;
    for (size_t i = 0; i < prop.variant.transforms.size(); i++) {
        auto code = write_cpp_transform_check(prop, i);
        if (code.size() == 0) return "";
        if (!first) ss << " || ";
        first = false;
        ss << code;
    }
    return ss.str();
}

const std::string write_cpp_rule_check(const semantics::Rule& rule) {
    std::ostringstream ss;
    bool first = true;
    for (const auto& it : rule.props) {
        if (it.second.optional) continue;
        auto code = write_cpp_prop_check(it.second);
        if (code.size() == 0) continue;
        if (!first) ss << " && ";
        first = false;
        ss << code;
    }
    if (first) return "true";
    return ss.str();
}

const std::string write_cpp_ruleset_constructor(const std::string& langname, const semantics::Schema& schema, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << langname << "::" << ruleset.name << "::" << ruleset.name << "(const CSTNode& cst, const std::string& input): ASTNode(cst) {" << std::endl;
    bool first = true;
    for (const auto& it : ruleset.rules) {
        const semantics::Rule* rule = find_rule(schema, it);
        ss << "  " << (first ? "if" : "else if") << " (" << (rule == nullptr ? "true" : write_cpp_rule_check(*rule)) << ") node = new ";
        ss << langname << "::" << it << "(cst, input);" << std::endl;
        first = false;
    }
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_ruleset_destructor(const std::string& langname, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << langname << "::" << ruleset.name << "::~" << ruleset.name << "() {" << std::endl;
    ss << "  switch (node.index()) {" << std::endl;
    for (uint16_t i = 0; i < ruleset.rules.size(); i++) {
        ss << "    case " << i << ": delete std::get<" << ruleset.rules[i] << "*>(node); break;" << std::endl;
    }
    ss << "  }" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_ruleset_print(const std::string& langname, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << "const std::string " << langname << "::" << ruleset.name << "::to_str() const {" << std::endl;
    ss << "  switch (node.index()) {" << std::endl;
    for (uint16_t i = 0; i < ruleset.rules.size(); i++) {
        ss << "    case " << i << ": return std::get<" << ruleset.rules[i] << "*>(node) == nullptr ? \"\" : std::get<" << ruleset.rules[i] << "*>(node)->to_str();" << std::endl;
    }
    ss << "  }" << std::endl;
    ss << "  return \"\";" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

const std::string write_cpp_ruleset_json(const std::string& langname, const semantics::Ruleset& ruleset) {
    std::ostringstream ss;
    ss << "const std::string " << langname << "::" << ruleset.name << "::to_json() const {" << std::endl;
    ss << "  std::ostringstream ss;" << std::endl;
    ss << "  ss << \"{\\\"$\\\":\\\"" << ruleset.name << "\\\"\";" << std::endl;
    ss << "  ss << \",\\\"node\\\":\" << std::visit([](auto&& it) -> std::string { return it != nullptr ? it->to_json() : std::string(\"null\"); }, this->node);" << std::endl;
    ss << "  json_write_errors(ss, this->errors);" << std::endl;
    ss << "  ss << '}';" << std::endl;
    ss << "  return ss.str();" << std::endl;
    ss << '}' << std::endl;
    return ss.str();
}

/*
    CPP
*/

const std::string write_cpp(const std::string& langname, const semantics::Schema& schema, const semantics::writer::Config& config) {
    std::ostringstream support;
    std::ostringstream ss;
    uint16_t count = 0;

    for (const auto& rule : schema.rules) {
        if (rule.index() == 0) {
            const auto& it = std::get<semantics::Rule>(rule);
            ss << write_cpp_rule_constructor(langname, it, config, support, count);
            ss << write_cpp_rule_destructor(langname, it);
            ss << write_cpp_rule_print(langname, it);
            ss << write_cpp_rule_nodes(langname, it);
            ss << write_cpp_rule_json(langname, it);
            ss << write_cpp_rule_errors(langname, it);
            ss << std::endl;
        }
        else {
            const auto& it = std::get<semantics::Ruleset>(rule);
            ss << write_cpp_ruleset_constructor(langname, schema, it);
            ss << write_cpp_ruleset_destructor(langname, it);
            ss << write_cpp_ruleset_print(langname, it);
            ss << write_cpp_ruleset_nodes(langname, it);
            ss << write_cpp_ruleset_json(langname, it);
            ss << write_cpp_ruleset_errors(langname, it);
            ss << std::endl;
        }
    }

    if (schema.root.has_value()) {
        const auto& it = *schema.root;
        ss << write_cpp_rule_constructor(langname, it, config, support, count);
        ss << write_cpp_rule_destructor(langname, it);
        ss << write_cpp_rule_print(langname, it);
        ss << write_cpp_rule_nodes(langname, it);
        ss << write_cpp_rule_json(langname, it);
        ss << write_cpp_rule_errors(langname, it);
        ss << std::endl;
    }

    std::ostringstream out;
    out << support.str();
    out << ss.str();
    return out.str();
}

/*
    Build
*/

const std::string write_build(const std::string langname, const semantics::Rule& grammar_rule) {
    std::ostringstream ss;
    ss << "const " << langname << "::" << grammar_rule.name << " " << langname << "::build(std::string input) {" << std::endl;
    ss << "  auto cst = std::make_shared<CSTNode>(" << langname << "::parse(input));" << std::endl;
    ss << "  auto ast = " << grammar_rule.name << "(*cst, input);" << std::endl;
    ss << "  ast.cst_owner = cst;" << std::endl;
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
    if (res.code != semantics::res_t::Code::OK) {
        delete res.schema;
        return {
            .code = semantics::writer::res_t::Code::SEMANTICS_ERROR,
            .semantics_error_code = res.code
        };
    }

    // Assert semantics contains a root rule
    if (!res.schema->root.has_value()) {
        delete res.schema;
        return {
            .code = semantics::writer::res_t::Code::NO_GRAMMAR_RULE,
            .semantics_error_code = 0
        };
    }

    auto& grammar_rule = *res.schema->root;

    // HEADER

    std::ostringstream header;

    header << "#include \"ast.h\"" << std::endl;
    header << "#include <map>" << std::endl;
    header << "#include <variant>" << std::endl;
    header << std::endl;

    header << "#define __" << langname << "_NODE(NAME) \\" << std::endl;
    header << "    NAME(const CSTNode& cst, const std::string& input); \\" << std::endl;
    header << "    ~NAME(); \\" << std::endl;
    header << "    const std::string to_str() const; \\" << std::endl;
    header << "    const std::string to_json() const; \\" << std::endl;
    header << "    const char* rule() const; \\" << std::endl;
    header << "    void collect_errors(std::vector<ASTError>& out) const; \\" << std::endl;
    header << "    void collect_nodes(std::vector<const ASTNode*>& out) const;" << std::endl;
    header << std::endl;

    header << "namespace " << langname << " {" << std::endl;
    header << std::endl;

    // > forward declarations
    header << pad(write_fwd_declarations(*res.schema), "  ", "  ");
    header << std::endl;

    // > rules
    for (const auto& rule : res.schema->rules) {
        switch (rule.index()) {
            case 0: header << pad(write_header_rule(langname, std::get<semantics::Rule>(rule)), "  ", "  "); break;
            case 1: header << pad(write_header_ruleset(langname, std::get<semantics::Ruleset>(rule)), "  ", "  "); break;
        }
        header << std::endl;
    }
    header << pad(write_header_rule(langname, grammar_rule), "  ", "  ");
    header << std::endl;

    // > build
    header << "  const " << grammar_rule.name << " build(std::string input);" << std::endl;

    header << '}' << std::endl;

    // CPP

    std::ostringstream cpp;

    cpp << "#include \"util/string.h\"" << std::endl;
    cpp << "#include \"semantics/impl.h\"" << std::endl;
    cpp << std::endl;

    // > rules
    cpp << write_cpp(langname, *res.schema, config);
    cpp << std::endl;

    // > build
    cpp << write_build(langname, grammar_rule);
    cpp << std::endl;

    return {
        .code = semantics::writer::res_t::Code::OK,
        .semantics_error_code = 0,
        .schema = res.schema,
        .header = header.str(),
        .cpp = cpp.str()
    };
}
