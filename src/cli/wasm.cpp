// #include <algorithm>
// #include <cctype>
// #include <sstream>
// #include <string>
// #include <unordered_set>
// #include <variant>
// #include <vector>
// #include "semantics/parser.h"
// #include "semantics/writer.h"
// #include "util/string.h"
// #include "wasm.h"

// /*
//     Naming
// */

// static const std::string lower(const std::string& str) {
//     auto out = std::string(str);
//     for (auto& it : out) it = (char) std::tolower(it);
//     return out;
// }

// /*
//     Props

//     A prop is exposed as a plain property when it holds a single scalar, and as
//     accessor functions when it holds a node or a collection.
// */

// enum class Kind {
//     TEXT,
//     VALUE,
//     EXISTS,
//     CHOICE,
//     RULE,
//     /** A `ref` prop, which points at the node it resolved to. */
//     REF
// };

// // a reference is a node of the tree, so it is exposed as one
// static bool is_node_kind(const Kind kind) {
//     return kind == Kind::RULE || kind == Kind::REF;
// }

// static Kind prop_kind(const semantics::Prop& prop) {
//     switch (prop.variant.transforms.front().index()) {
//         case 0: return Kind::TEXT;
//         case 1: return Kind::VALUE;
//         case 2: return Kind::EXISTS;
//         case 3: return Kind::CHOICE;
//         case 4: return Kind::RULE;
//         case 5: return Kind::REF;
//     }
//     return Kind::RULE;
// }

// static const semantics::RuleTransform& prop_rule(const semantics::Prop& prop) {
//     return std::get<semantics::RuleTransform>(prop.variant.transforms.front());
// }

// static const std::string prop_enum_type(const std::string& rule, const semantics::Prop& prop) {
//     return rule + capitalize(prop.key) + "Enum";
// }

// static std::unordered_set<std::string> ruleset_names(const semantics::Schema* schema) {
//     std::unordered_set<std::string> names;
//     if (schema == nullptr) return names;
//     for (const auto& rule : schema->rules) {
//         if (rule.index() != 1) continue;
//         names.insert(std::get<semantics::Ruleset>(rule).name);
//     }
//     return names;
// }

// // a ruleset is a variant of its rules, so a prop that names one holds that
// // variant itself, and not a pointer to a node
// static bool is_ruleset_prop(const std::unordered_set<std::string>& rulesets, const semantics::Prop& prop) {
//     if (prop_kind(prop) != Kind::RULE) return false;
//     return rulesets.count(prop_rule(prop).rule) > 0;
// }

// // TS type of a single (not list nor map) prop
// static const std::string ts_prop_type(const std::string& rule, const semantics::Prop& prop) {
//     switch (prop_kind(prop)) {
//         case Kind::TEXT: return "string";
//         case Kind::VALUE: return "number";
//         case Kind::EXISTS: return "boolean";
//         case Kind::CHOICE: return prop_enum_type(rule, prop);
//         case Kind::RULE: return prop_rule(prop).rule;
//         case Kind::REF: return "ASTNode | null";
//     }
//     return "any";
// }

// // TS type of a list or map element; booleans and enums are passed as numbers
// static const std::string ts_element_type(const semantics::Prop& prop) {
//     switch (prop_kind(prop)) {
//         case Kind::TEXT: return "string";
//         case Kind::VALUE: return "number";
//         case Kind::EXISTS: return "number";
//         case Kind::CHOICE: return "number";
//         case Kind::RULE: return prop_rule(prop).rule;
//         case Kind::REF: return "ASTNode";
//     }
//     return "any";
// }

// // C++ type of a list or map element; booleans and enums are passed as numbers
// static const std::string cpp_element_type(const std::string& langname, const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets) {
//     switch (prop_kind(prop)) {
//         case Kind::TEXT: return "std::string";
//         case Kind::VALUE: return "int";
//         case Kind::EXISTS: return "int";
//         case Kind::CHOICE: return "int";
//         case Kind::RULE: {
//             const std::string rule = langname + "::" + prop_rule(prop).rule;
//             return is_ruleset_prop(rulesets, prop) ? rule : rule + '*';
//         }
//         case Kind::REF: return "ASTNode*";
//     }
//     return "int";
// }

// static const std::string cpp_element_default(const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets) {
//     switch (prop_kind(prop)) {
//         case Kind::TEXT: return "\"\"";
//         case Kind::RULE: return is_ruleset_prop(rulesets, prop) ? "{}" : "nullptr";
//         case Kind::REF: return "nullptr";
//         default: return "0";
//     }
// }

// /*
//     Accessors
// */

// static const std::string vector_name(const std::string& type) {
//     auto name = std::string(type);
//     name = name.substr(name.find_last_of(':') + 1);
//     if (name.size() > 0 && name.back() == '*') name.pop_back();
//     return name + "Vector";
// }

// static const std::string accessor_name(const std::string& langname, const std::string& rule, const std::string& suffix) {
//     return langname + '_' + lower(rule) + '_' + suffix;
// }

// static const std::string write_accessor(const std::string& ast_ns, const std::string& rule_name, const semantics::Prop& prop, const std::unordered_set<std::string>& rulesets) {
//     std::ostringstream ss;
//     const std::string node = "const " + ast_ns + "::" + rule_name + "& node";
//     const std::string fn = accessor_name(ast_ns, rule_name, prop.key);

//     switch (prop.cardinality) {
//         case semantics::Prop::LIST: {
//             if (prop_kind(prop) == Kind::RULE) {
//                 ss << "auto " << fn << '(' << node << ") { return node." << prop.key << "; }" << std::endl;
//                 break;
//             }
//             const std::string element = cpp_element_type(ast_ns, prop, rulesets);
//             ss << "std::vector<" << element << "> " << fn << '(' << node << ") {" << std::endl;
//             ss << "  std::vector<" << element << "> out;" << std::endl;
//             ss << "  for (const auto& it : node." << prop.key << ") out.push_back(it);" << std::endl;
//             ss << "  return out;" << std::endl;
//             ss << '}' << std::endl;
//             break;
//         }
//         case semantics::Prop::MAP: {
//             const std::string element = cpp_element_type(ast_ns, prop, rulesets);
//             ss << "std::vector<std::string> " << fn << "_keys(" << node << ") {" << std::endl;
//             ss << "  std::vector<std::string> out;" << std::endl;
//             ss << "  for (const auto& it : node." << prop.key << ") out.push_back(it.first);" << std::endl;
//             ss << "  return out;" << std::endl;
//             ss << '}' << std::endl;
//             ss << element << ' ' << fn << "_at(" << node << ", const std::string& key) {" << std::endl;
//             ss << "  const auto it = node." << prop.key << ".find(key);" << std::endl;
//             ss << "  if (it == node." << prop.key << ".end()) return " << cpp_element_default(prop, rulesets) << ';' << std::endl;
//             ss << "  return it->second;" << std::endl;
//             ss << '}' << std::endl;
//             break;
//         }
//         case semantics::Prop::SINGLE: {
//             if (prop_kind(prop) == Kind::REF) {
//                 ss << "ASTNode* " << fn << '(' << node << ") { return node." << prop.key << "; }" << std::endl;
//                 break;
//             }
//             ss << "auto " << fn << '(' << node << ") { return node." << prop.key << "; }" << std::endl;
//             break;
//         }
//     }
//     return ss.str();
// }

// static const std::string write_ruleset_accessors(const std::string& ast_ns, const semantics::Schema& schema, const semantics::Ruleset& ruleset) {
//     std::ostringstream ss;
//     const std::string node = "const " + ast_ns + "::" + ruleset.name + "& node";
//     // a case that names another ruleset holds the rules of that one
//     const auto rules = semantics::ruleset_rules(schema, ruleset);

//     ss << "std::string " << accessor_name(ast_ns, ruleset.name, "kind") << '(' << node << ") {" << std::endl;
//     ss << "  switch (node.index()) {" << std::endl;
//     for (size_t i = 0; i < rules.size(); i++) {
//         ss << "    case " << i << ": return \"" << rules[i] << "\";" << std::endl;
//     }
//     ss << "  }" << std::endl;
//     ss << "  return \"\";" << std::endl;
//     ss << '}' << std::endl;

//     for (size_t i = 0; i < rules.size(); i++) {
//         const std::string& rule = rules[i];
//         ss << ast_ns << "::" << rule << "* " << accessor_name(ast_ns, ruleset.name, "as_" + lower(rule)) << '(' << node << ") {" << std::endl;
//         ss << "  const auto* it = std::get_if<" << i << ">(&node);" << std::endl;
//         ss << "  return it == nullptr ? nullptr : *it;" << std::endl;
//         ss << '}' << std::endl;
//     }
//     return ss.str();
// }

// /*
//     Bindings
// */

// static const std::string write_bindings(const std::string& langname, const semantics::Schema* schema, const wasm::Config& config, const std::string& cpp, const std::vector<std::string>& vectors) {
//     const std::string ast_ns = config.ast_ns.size() > 0 ? config.ast_ns : langname;
//     static const std::vector<std::variant<semantics::Rule, semantics::Ruleset>> no_rules = {};
//     const auto& rules = schema == nullptr ? no_rules : schema->rules;
//     const auto rulesets = ruleset_names(schema);

//     std::ostringstream ss;
//     ss << "/* Generated by langmaker from the GSF definition. Do not edit. */" << std::endl;
//     ss << std::endl;
//     ss << "#include <emscripten/bind.h>" << std::endl;
//     ss << "#include <memory>" << std::endl;
//     ss << "#include <string>" << std::endl;
//     ss << "#include <variant>" << std::endl;
//     ss << "#include <vector>" << std::endl;
//     ss << "#include \"" << (config.header_path.size() > 0 ? config.header_path : langname + ".h") << '\"' << std::endl;
//     ss << std::endl;
//     ss << "using namespace emscripten;" << std::endl;
//     ss << std::endl;
//     ss << "namespace {" << std::endl;
//     ss << std::endl;

//     ss << "struct FlatError { std::string code; std::string message; uint32_t pos; uint32_t line; uint32_t column; uint32_t start; uint32_t end; };" << std::endl;
//     ss << std::endl;
//     ss << "/* CST */" << std::endl;
//     ss << std::endl;
//     ss << "std::vector<CSTNode*> cst_children(const CSTNode& node) {" << std::endl;
//     ss << "  std::vector<CSTNode*> out;" << std::endl;
//     ss << "  for (size_t i = 0; i < node.children.size(); i++) out.push_back(const_cast<CSTNode*>(&node.children[i]));" << std::endl;
//     ss << "  return out;" << std::endl;
//     ss << '}' << std::endl;
//     ss << std::endl;
//     ss << "std::vector<FlatError> cst_errors(const CSTNode& node) {" << std::endl;
//     ss << "  std::vector<FlatError> out;" << std::endl;
//     // an error of the cst is about the text nothing read, which is not in the tree
//     ss << "  for (const auto& it : node.errors) out.push_back({ err::name(it.code), it.message(), it.pos, 0, 0, it.pos, it.pos });" << std::endl;
//     ss << "  return out;" << std::endl;
//     ss << '}' << std::endl;
//     ss << "std::string cst_text(const CSTNode& node, const std::string& input) { return node.text(input); }" << std::endl;
//     ss << "std::string cst_to_str(const CSTNode& node, const std::string& input) { return node.to_str(input); }" << std::endl;
//     ss << "std::string cst_to_json(const CSTNode& node, const std::string& input) { return node.to_json(input); }" << std::endl;
//     ss << std::endl;

//     if (schema != nullptr) {
//         ss << "/* AST */" << std::endl;
//         ss << std::endl;
//         ss << "struct WasmProp { std::string key; uint32_t start; uint32_t end; bool node; std::string item; };" << std::endl;
//         ss << std::endl;
//         // the item of a prop that holds many: the key of a map entry, or the index
//         // of a list one, so that each item of a collection has a name of its own
//         ss << "std::string prop_item(const FlatProp& prop) {" << std::endl;
//         ss << "  if (prop.map_key != nullptr) return prop.map_key;" << std::endl;
//         ss << "  if (prop.index == FlatProp::NO_INDEX) return \"\";" << std::endl;
//         ss << "  return std::to_string(prop.index);" << std::endl;
//         ss << '}' << std::endl;
//         ss << std::endl;
//         ss << "std::vector<FlatError> ast_errors_of(const ASTNode& node, bool all) {" << std::endl;
//         ss << "  std::vector<FlatError> out;" << std::endl;
//         ss << "  for (const auto& it : (all ? node.all_errors() : node.errors())) {" << std::endl;
//         ss << "    out.push_back({ err::name(it.code), it.message(), 0, it.line, it.column, it.start, it.end });" << std::endl;
//         ss << "  }" << std::endl;
//         ss << "  return out;" << std::endl;
//         ss << '}' << std::endl;
//         ss << "std::vector<WasmProp> props_of(const ASTNode& node) {" << std::endl;
//         ss << "  std::vector<FlatProp> items;" << std::endl;
//         ss << "  node.collect_props(items);" << std::endl;
//         ss << "  std::vector<WasmProp> out;" << std::endl;
//         ss << "  for (const auto& it : items) out.push_back({ it.key, it.span.start, it.span.end, it.node != nullptr, prop_item(it) });" << std::endl;
//         ss << "  return out;" << std::endl;
//         ss << '}' << std::endl;
//         // a prop that holds a node hands it out by its place in the prop list
//         ss << "ASTNode* prop_node_at(const ASTNode& node, uint32_t index) {" << std::endl;
//         ss << "  std::vector<FlatProp> items;" << std::endl;
//         ss << "  node.collect_props(items);" << std::endl;
//         ss << "  if (index >= items.size()) return nullptr;" << std::endl;
//         ss << "  return const_cast<ASTNode*>(items[index].node);" << std::endl;
//         ss << '}' << std::endl;
//         ss << "std::vector<FlatError> ast_errors(const ASTNode& node) { return ast_errors_of(node, false); }" << std::endl;
//         ss << "std::vector<FlatError> ast_all_errors(const ASTNode& node) { return ast_errors_of(node, true); }" << std::endl;
//         ss << "std::vector<ASTNode*> ast_nodes(const ASTNode& node) {" << std::endl;
//         ss << "  const auto items = node.all_nodes();" << std::endl;
//         ss << "  std::vector<ASTNode*> out;" << std::endl;
//         ss << "  for (const auto& it : items) out.push_back(const_cast<ASTNode*>(it));" << std::endl;
//         ss << "  return out;" << std::endl;
//         ss << "}" << std::endl;
//         ss << std::endl;
//         ss << "std::vector<ASTNode*> ast_children(const ASTNode& node) {" << std::endl;
//         ss << "  std::vector<const ASTNode*> items;" << std::endl;
//         ss << "  node.collect_children(items);" << std::endl;
//         ss << "  std::vector<ASTNode*> out;" << std::endl;
//         ss << "  for (const auto& it : items) out.push_back(const_cast<ASTNode*>(it));" << std::endl;
//         ss << "  return out;" << std::endl;
//         ss << "}" << std::endl;
//         ss << std::endl;
//     }

//     ss << "/* Entry points */" << std::endl;
//     ss << std::endl;
//     if (schema != nullptr) {
//         ss << ast_ns << "::" << schema->root->name << "* parse(const std::string& input) {" << std::endl;
//         if (config.ast_from_cst) {
//             ss << "  CSTNode cst = " << langname << "::parse(input);" << std::endl;
//             ss << "  cst_set_parents(cst);" << std::endl;
//             ss << "  auto* ast = new " << ast_ns << "::" << schema->root->name << "(cst, input);" << std::endl;
//             ss << "  ast::link_refs(*ast);" << std::endl;
//             ss << "  return ast;" << std::endl;
//         }
//         else {
//             ss << "  return new " << ast_ns << "::" << schema->root->name << '(' << langname << "::build(input));" << std::endl;
//         }
//         ss << '}' << std::endl;
//     }
//     ss << "CSTNode* parse_cst(const std::string& input) {" << std::endl;
//     ss << "  auto* cst = new CSTNode(" << langname << "::parse(input));" << std::endl;
//     ss << "  cst_set_parents(*cst);" << std::endl;
//     ss << "  return cst;" << std::endl;
//     ss << '}' << std::endl;
//     ss << std::endl;

//     if (cpp.size() > 0) {
//         ss << "/* Accessors */" << std::endl;
//         ss << std::endl;
//         ss << cpp;
//         ss << std::endl;
//     }

//     ss << "} // namespace" << std::endl;
//     ss << std::endl;

//     // > bindings

//     ss << "EMSCRIPTEN_BINDINGS(" << langname << ") {" << std::endl;
//     ss << std::endl;

//     ss << "  enum_<CSTNode::Kind>(\"CSTKind\")" << std::endl;
//     ss << "    .value(\"GRAMMAR\", CSTNode::Kind::GRAMMAR)" << std::endl;
//     ss << "    .value(\"LITERAL\", CSTNode::Kind::LITERAL)" << std::endl;
//     ss << "    .value(\"GROUP\", CSTNode::Kind::GROUP)" << std::endl;
//     ss << "    .value(\"RULE\", CSTNode::Kind::RULE);" << std::endl;
//     ss << std::endl;
//     if (schema != nullptr) {
//         ss << "  value_object<WasmProp>(\"FlatProp\")" << std::endl;
//         ss << "    .field(\"key\", &WasmProp::key)" << std::endl;
//         ss << "    .field(\"start\", &WasmProp::start)" << std::endl;
//         ss << "    .field(\"end\", &WasmProp::end)" << std::endl;
//         ss << "    .field(\"node\", &WasmProp::node)" << std::endl;
//         ss << "    .field(\"item\", &WasmProp::item);" << std::endl;
//         ss << std::endl;
//     }
//     ss << "  value_object<FlatError>(\"FlatError\")" << std::endl;
//     ss << "    .field(\"code\", &FlatError::code)" << std::endl;
//     ss << "    .field(\"message\", &FlatError::message)" << std::endl;
//     ss << "    .field(\"pos\", &FlatError::pos)" << std::endl;
//     ss << "    .field(\"line\", &FlatError::line)" << std::endl;
//     ss << "    .field(\"column\", &FlatError::column)" << std::endl;
//     ss << "    .field(\"start\", &FlatError::start)" << std::endl;
//     ss << "    .field(\"end\", &FlatError::end);" << std::endl;
//     ss << std::endl;

//     // > choice enums

//     for (const auto& rule : rules) {
//         if (rule.index() != 0) continue;
//         const auto& it = std::get<semantics::Rule>(rule);
//         for (const auto& prop : it.props) {
//             if (prop.second.cardinality != semantics::Prop::SINGLE) continue;
//             if (prop_kind(prop.second) != Kind::CHOICE) continue;
//             const auto& shaper = std::get<semantics::ChoiceTransform>(prop.second.variant.transforms.front()).shaper;
//             const std::string type = ast_ns + "::" + it.name + "::" + capitalize(prop.second.key) + "Enum";
//             ss << "  enum_<" << type << ">(\"" << prop_enum_type(it.name, prop.second) << "\")" << std::endl;
//             for (const auto& label : shaper.props) {
//                 ss << "    .value(\"" << label.first << "\", " << type << "::" << label.first << ')' << std::endl;
//             }
//             ss << "    .value(\"NONE\", " << type << "::NONE);" << std::endl;
//             ss << std::endl;
//         }
//     }

//     // > value objects



//     // > vectors

//     ss << "  register_vector<CSTNode*>(\"CSTNodeVector\");" << std::endl;
//     ss << "  register_vector<FlatError>(\"FlatErrorVector\");" << std::endl;
//     if (schema != nullptr) {
//         ss << "  register_vector<WasmProp>(\"FlatPropVector\");" << std::endl;
//         ss << "  register_vector<ASTNode*>(\"ASTNodeVector\");" << std::endl;
//     }
//     for (const auto& it : vectors) {
//         if (it == "std::string") { ss << "  register_vector<std::string>(\"StringVector\");" << std::endl; continue; }
//         if (it == "int") { ss << "  register_vector<int>(\"IntVector\");" << std::endl; continue; }
//         // references are nodes, and their vector is registered with them
//         if (it == "ASTNode*") continue;
//         ss << "  register_vector<" << it << ">(\"" << vector_name(it) << "\");" << std::endl;
//     }
//     ss << std::endl;

//     // > CST class

//     ss << "  class_<CSTNode>(\"CSTNode\")" << std::endl;
//     ss << "    .property(\"kind\", &CSTNode::kind)" << std::endl;
//     ss << "    .property(\"rule\", &CSTNode::rule)" << std::endl;
//     ss << "    .property(\"term\", &CSTNode::term)" << std::endl;
//     ss << "    .property(\"start\", &CSTNode::start)" << std::endl;
//     ss << "    .property(\"end\", &CSTNode::end)" << std::endl;
//     ss << "    .function(\"children\", &cst_children)" << std::endl;
//     ss << "    .function(\"errors\", &cst_errors)" << std::endl;
//     ss << "    .function(\"text\", &cst_text)" << std::endl;
//     ss << "    .function(\"toStr\", &cst_to_str)" << std::endl;
//     ss << "    .function(\"toJson\", &cst_to_json);" << std::endl;
//     ss << std::endl;

//     // > AST base class

//     if (schema != nullptr) {
//     ss << "  class_<ASTNode>(\"ASTNode\")" << std::endl;
//     ss << "    .function(\"toStr\", +[](const ASTNode& node) -> std::string { return node.to_str(); })" << std::endl;
//     ss << "    .function(\"toJson\", +[](const ASTNode& node) -> std::string { return node.to_json(); })" << std::endl;
//     ss << "    .function(\"hasErrors\", +[](const ASTNode& node) -> bool { return node.has_errors(); })" << std::endl;
//     ss << "    .function(\"rule\", +[](const ASTNode& node) -> std::string { return node.rule(); })" << std::endl;
//     // the tree keeps no cst: a node knows where it is in the text it came from
//     ss << "    .function(\"start\", +[](const ASTNode& node) -> uint32_t { return node.span.start; })" << std::endl;
//     ss << "    .function(\"end\", +[](const ASTNode& node) -> uint32_t { return node.span.end; })" << std::endl;
//     ss << "    .function(\"text\", +[](const ASTNode& node) -> std::string { return node.text(); })" << std::endl;
//     // a reference node points at the node its selector names
//     ss << "    .function(\"isRef\", +[](const ASTNode& node) -> bool { return node.as_ref() != nullptr; })" << std::endl;
//     ss << "    .function(\"refValue\", +[](const ASTNode& node) -> std::string { return node.as_ref() == nullptr ? std::string() : node.as_ref()->value.str(); })" << std::endl;
//     ss << "    .function(\"refPath\", +[](const ASTNode& node) -> std::string { return node.as_ref() == nullptr ? std::string() : node.as_ref()->path.to_str(); })" << std::endl;
//     ss << "    .function(\"refTarget\", +[](const ASTNode& node) -> ASTNode* { return node.as_ref() == nullptr ? nullptr : const_cast<ASTNode*>(node.as_ref()->target); }, allow_raw_pointers())" << std::endl;
//     ss << "    .function(\"props\", &props_of)" << std::endl;
//     ss << "    .function(\"errors\", &ast_errors)" << std::endl;
//     ss << "    .function(\"allErrors\", &ast_all_errors)" << std::endl;
//     ss << "    .function(\"nodes\", &ast_nodes)" << std::endl;
//     ss << "    .function(\"children\", &ast_children);" << std::endl;
//     ss << std::endl;
//     }

//     // > node classes

//     for (const auto& rule : rules) {
//         if (rule.index() == 0) {
//             const auto& it = std::get<semantics::Rule>(rule);
//             ss << "  class_<" << ast_ns << "::" << it.name << ", base<ASTNode>>(\"" << it.name << "\")" << std::endl;
//             for (const auto& prop : it.props) {
//                 const auto& it2 = prop.second;
//                 if (it2.cardinality == semantics::Prop::MAP) {
//                     ss << "    .function(\"" << it2.key << "Keys\", &" << accessor_name(ast_ns, it.name, it2.key + "_keys") << ')' << std::endl;
//                     if (is_node_kind(prop_kind(it2)) && !is_ruleset_prop(rulesets, it2)) {
//                         ss << "    .function(\"" << it2.key << "At\", &" << accessor_name(ast_ns, it.name, it2.key + "_at") << ", allow_raw_pointers())" << std::endl;
//                     }
//                     else {
//                         ss << "    .function(\"" << it2.key << "At\", &" << accessor_name(ast_ns, it.name, it2.key + "_at") << ')' << std::endl;
//                     }
//                     continue;
//                 }
//                 if (it2.cardinality == semantics::Prop::LIST) {
//                     ss << "    .function(\"" << it2.key << "\", &" << accessor_name(ast_ns, it.name, it2.key) << ')' << std::endl;
//                     continue;
//                 }
//                 if (is_node_kind(prop_kind(it2))) {
//                     // a ruleset is a variant held as it is, so it is no raw pointer
//                     if (is_ruleset_prop(rulesets, it2)) {
//                         ss << "    .function(\"" << it2.key << "\", &" << accessor_name(ast_ns, it.name, it2.key) << ')' << std::endl;
//                         continue;
//                     }
//                     ss << "    .function(\"" << it2.key << "\", &" << accessor_name(ast_ns, it.name, it2.key) << ", allow_raw_pointers())" << std::endl;
//                     continue;
//                 }
//                 ss << "    .property(\"" << it2.key << "\", &" << ast_ns << "::" << it.name << "::" << it2.key << ')' << std::endl;
//             }
//             ss << "    ;" << std::endl;
//             ss << std::endl;
//             continue;
//         }

//         // a ruleset is a variant of its rules and no node: it is registered
//         // with the accessors that tell a case from the others
//         const auto& it = std::get<semantics::Ruleset>(rule);
//         ss << "  class_<" << ast_ns << "::" << it.name << ">(\"" << it.name << "\")" << std::endl;
//         ss << "    .function(\"kind\", &" << accessor_name(ast_ns, it.name, "kind") << ')' << std::endl;
//         // the accessors are those of the rules the ruleset builds, in the order the
//         // union holds them, so a case that names another ruleset is its rules
//         for (const auto& alt : semantics::ruleset_rules(*schema, it)) {
//             ss << "    .function(\"as" << capitalize(alt) << "\", &" << accessor_name(ast_ns, it.name, "as_" + lower(alt)) << ", allow_raw_pointers())" << std::endl;
//         }
//         ss << "    ;" << std::endl;
//         ss << std::endl;
//     }

//     // > root rule

//     if (schema != nullptr) {
//     ss << "  class_<" << ast_ns << "::" << schema->root->name << ", base<ASTNode>>(\"" << schema->root->name << "\")" << std::endl;
//     for (const auto& prop : schema->root->props) {
//         const auto& it = prop.second;
//         if (it.cardinality == semantics::Prop::MAP) {
//             ss << "    .function(\"" << it.key << "Keys\", &" << accessor_name(ast_ns, schema->root->name, it.key + "_keys") << ')' << std::endl;
//             if (is_node_kind(prop_kind(it)) && !is_ruleset_prop(rulesets, it)) {
//                 ss << "    .function(\"" << it.key << "At\", &" << accessor_name(ast_ns, schema->root->name, it.key + "_at") << ", allow_raw_pointers())" << std::endl;
//             }
//             else {
//                 ss << "    .function(\"" << it.key << "At\", &" << accessor_name(ast_ns, schema->root->name, it.key + "_at") << ')' << std::endl;
//             }
//             continue;
//         }
//         if (it.cardinality == semantics::Prop::LIST) {
//             ss << "    .function(\"" << it.key << "\", &" << accessor_name(ast_ns, schema->root->name, it.key) << ')' << std::endl;
//             continue;
//         }
//         if (is_node_kind(prop_kind(it))) {
//             if (is_ruleset_prop(rulesets, it)) {
//                 ss << "    .function(\"" << it.key << "\", &" << accessor_name(ast_ns, schema->root->name, it.key) << ')' << std::endl;
//                 continue;
//             }
//             ss << "    .function(\"" << it.key << "\", &" << accessor_name(ast_ns, schema->root->name, it.key) << ", allow_raw_pointers())" << std::endl;
//             continue;
//         }
//         ss << "    .property(\"" << it.key << "\", &" << ast_ns << "::" << schema->root->name << "::" << it.key << ')' << std::endl;
//     }
//     ss << "    ;" << std::endl;
//     ss << std::endl;
//     }

//     // > entry points

//     if (schema != nullptr) {
//         ss << "  function(\"parse\", &parse, allow_raw_pointers());" << std::endl;
//         ss << "  function(\"propNode\", &prop_node_at, allow_raw_pointers());" << std::endl;
//     }
//     ss << "  function(\"parseCst\", &parse_cst, allow_raw_pointers());" << std::endl;
//     ss << '}' << std::endl;
//     return ss.str();
// }

// /*
//     Typescript
// */

// static const std::string write_ts_node(const semantics::Rule& rule, const std::unordered_set<std::string>& rulesets) {
//     std::ostringstream ss;
//     ss << "export interface " << rule.name << " extends ASTNode {" << std::endl;
//     for (const auto& prop : rule.props) {
//         const auto& it = prop.second;
//         if (it.cardinality == semantics::Prop::MAP) {
//             ss << "  " << it.key << "Keys(): Vector<string>;" << std::endl;
//             const bool nullable = prop_kind(it) == Kind::RULE && !is_ruleset_prop(rulesets, it);
//             ss << "  " << it.key << "At(key: string): " << ts_element_type(it) << (nullable ? " | null" : "") << ';' << std::endl;
//             continue;
//         }
//         if (it.cardinality == semantics::Prop::LIST) {
//             ss << "  " << it.key << "(): Vector<" << ts_element_type(it) << ">;" << std::endl;
//             continue;
//         }
//         if (is_node_kind(prop_kind(it)) && !is_ruleset_prop(rulesets, it)) {
//             ss << "  " << it.key << "(): " << ts_prop_type(rule.name, it) << " | null;" << std::endl;
//             continue;
//         }
//         if (is_ruleset_prop(rulesets, it)) {
//             // a ruleset is a variant of its rules, and no node of its own
//             ss << "  " << it.key << "(): " << ts_element_type(it) << ';' << std::endl;
//             continue;
//         }
//         ss << "  " << it.key << ": " << ts_prop_type(rule.name, it) << ';' << std::endl;
//     }
//     ss << "}" << std::endl;
//     return ss.str();
// }

// static const std::string write_ts_ruleset(const semantics::Schema& schema, const semantics::Ruleset& ruleset) {
//     std::ostringstream ss;
//     // a case that names another ruleset holds the rules of that one
//     const auto rules = semantics::ruleset_rules(schema, ruleset);
//     // a ruleset is a variant of its rules, not a node: it has no AST methods
//     ss << "export interface " << ruleset.name << " {" << std::endl;
//     ss << "  kind(): ";
//     for (size_t i = 0; i < rules.size(); i++) {
//         if (i > 0) ss << " | ";
//         ss << '"' << rules[i] << '"';
//     }
//     ss << " | \"\";" << std::endl;
//     for (const auto& it : rules) {
//         ss << "  as" << capitalize(it) << "(): " << it << " | null;" << std::endl;
//     }
//     ss << "}" << std::endl;
//     return ss.str();
// }

// static const std::string write_ts(const std::string& langname, const semantics::Schema* schema) {
//     static const std::vector<std::variant<semantics::Rule, semantics::Ruleset>> no_rules = {};
//     const auto& rules = schema == nullptr ? no_rules : schema->rules;
//     const auto rulesets = ruleset_names(schema);

//     std::ostringstream ss;
//     ss << "/* Generated by langmaker from the GSF definition. Do not edit. */" << std::endl;
//     ss << std::endl;
//     ss << "export enum CSTKind { GRAMMAR = 0, LITERAL = 1, GROUP = 2, RULE = 3 }" << std::endl;
//     ss << std::endl;
//     ss << "export interface FlatProp {" << std::endl;
//     ss << "  /** The name the GSF gives this prop, e.g. 'name'. */" << std::endl;
//     ss << "  key: string;" << std::endl;
//     ss << "  /** The range of the value in the text: a text prop, or a node. */" << std::endl;
//     ss << "  start: number;" << std::endl;
//     ss << "  end: number;" << std::endl;
//     ss << "  /** True when the prop holds a node, false when it holds a text. */" << std::endl;
//     ss << "  node: boolean;" << std::endl;
//     ss << "  /** The item of a prop that holds many: its map key or its list index, else ''. */" << std::endl;
//     ss << "  item: string;" << std::endl;
//     ss << "}" << std::endl;
//     ss << std::endl;
//     ss << "export interface FlatError {" << std::endl;
//     ss << "  /** The name of the error code, e.g. 'CST_REQUIRED_TERM'. */" << std::endl;
//     ss << "  code: string;" << std::endl;
//     ss << "  message: string;" << std::endl;
//     ss << "  /** Where the error is in the text, when it was found while parsing it. */" << std::endl;
//     ss << "  pos: number;" << std::endl;
//     ss << "  /** Where the error is, when it was found in the tree. */" << std::endl;
//     ss << "  line: number;" << std::endl;
//     ss << "  column: number;" << std::endl;
//     ss << "  /** The text the error is about, in bytes: equal when nothing is there. */" << std::endl;
//     ss << "  start: number;" << std::endl;
//     ss << "  end: number;" << std::endl;
//     ss << "}" << std::endl;
//     ss << std::endl;

//     for (const auto& rule : rules) {
//         if (rule.index() != 0) continue;
//         const auto& it = std::get<semantics::Rule>(rule);
//         for (const auto& prop : it.props) {
//             if (prop.second.cardinality != semantics::Prop::SINGLE) continue;
//             if (prop_kind(prop.second) != Kind::CHOICE) continue;
//             const auto& shaper = std::get<semantics::ChoiceTransform>(prop.second.variant.transforms.front()).shaper;
//             ss << "export enum " << prop_enum_type(it.name, prop.second) << " { ";
//             for (size_t i = 0; i < shaper.props.size(); i++) {
//                 ss << shaper.props[i].first << " = " << i << ", ";
//             }
//             ss << "NONE = " << shaper.props.size() << " }" << std::endl;
//             ss << std::endl;
//         }
//     }

//     ss << "/** Handle over a C++ vector, call delete() when you are done with it. */" << std::endl;
//     ss << "export interface Vector<T> {" << std::endl;
//     ss << "  size(): number;" << std::endl;
//     ss << "  get(index: number): T;" << std::endl;
//     ss << "  delete(): void;" << std::endl;
//     ss << "}" << std::endl;
//     ss << std::endl;
//     ss << "export interface CSTError {" << std::endl;

//     ss << "export interface CSTNode {" << std::endl;
//     ss << "  kind: CSTKind;" << std::endl;
//     ss << "  rule: string;" << std::endl;
//     ss << "  term: number;" << std::endl;
//     ss << "  start: number;" << std::endl;
//     ss << "  end: number;" << std::endl;
//     ss << "  children(): Vector<CSTNode>;" << std::endl;
//     ss << "  errors(): Vector<CSTError>;" << std::endl;
//     ss << "  /** input: the string that was given to parseCst() */" << std::endl;
//     ss << "  text(input: string): string;" << std::endl;
//     ss << "  toStr(input: string): string;" << std::endl;
//     ss << "  toJson(input: string): string;" << std::endl;
//     ss << "  delete(): void;" << std::endl;
//     ss << "}" << std::endl;
//     ss << std::endl;
//     if (schema != nullptr) {
//     ss << "export interface ASTNode {" << std::endl;
//     ss << "  toStr(): string;" << std::endl;
//     ss << "  toJson(): string;" << std::endl;
//     ss << "  hasErrors(): boolean;" << std::endl;
//     ss << "  /** The AST rule this node was built from. */" << std::endl;
//     ss << "  rule(): string;" << std::endl;
//     ss << "  /** Where this node is in the text, in bytes. */" << std::endl;
//     ss << "  start(): number;" << std::endl;
//     ss << "  end(): number;" << std::endl;
//     ss << "  /** The text this node holds. */" << std::endl;
//     ss << "  text(): string;" << std::endl;
//     ss << "  /** A reference names another node: `refTarget` is null until it is linked. */" << std::endl;
//     ss << "  isRef(): boolean;" << std::endl;
//     ss << "  refValue(): string;" << std::endl;
//     ss << "  refPath(): string;" << std::endl;
//     ss << "  refTarget(): ASTNode | null;" << std::endl;
//     ss << "  /** The props this node holds, with the names the GSF gives them. */" << std::endl;
//     ss << "  props(): Vector<FlatProp>;" << std::endl;
//     ss << "  errors(): Vector<FlatError>;" << std::endl;
//     ss << "  allErrors(): Vector<FlatError>;" << std::endl;
//     ss << "  /** This node and its descendants, breadth first. */" << std::endl;
//     ss << "  nodes(): Vector<ASTNode>;" << std::endl;
//     ss << "  /** The nodes this node holds directly, the way the GSF names them. */" << std::endl;
//     ss << "  children(): Vector<ASTNode>;" << std::endl;
//     ss << "  delete(): void;" << std::endl;
//     ss << "}" << std::endl;
//     ss << std::endl;

//     for (const auto& rule : rules) {
//         switch (rule.index()) {
//             case 0: ss << write_ts_node(std::get<semantics::Rule>(rule), rulesets); break;
//             case 1: ss << write_ts_ruleset(*schema, std::get<semantics::Ruleset>(rule)); break;
//         }
//         ss << std::endl;
//     }
//     }

//     if (schema != nullptr) ss << write_ts_node(*schema->root, rulesets) << std::endl;

//     ss << "export interface " << capitalize(langname) << " {" << std::endl;
//     if (schema != nullptr) {
//         ss << "  /** Parses the input and returns the AST root. */" << std::endl;
//         ss << "  parse(input: string): " << schema->root->name << ';' << std::endl;
//     }
//     ss << "  /** Parses the input and returns the CST root. */" << std::endl;
//     ss << "  parseCst(input: string): CSTNode;" << std::endl;
//     ss << "}" << std::endl;
//     ss << std::endl;
//     ss << "/** Loads " << langname << ".mjs (and " << langname << ".wasm) and returns the typed module. */" << std::endl;
//     ss << "export default async function load(module: string = \"./" << langname << ".mjs\"): Promise<" << capitalize(langname) << "> {" << std::endl;
//     ss << "  const factory = (await import(module)) as { default: () => Promise<unknown> };" << std::endl;
//     ss << "  return (await factory.default()) as " << capitalize(langname) << ';' << std::endl;
//     ss << '}' << std::endl;
//     return ss.str();
// }

// /*
//     Module
// */

// const wasm::res_t wasm::write_module(const std::string& langname, const semantics::Schema& schema, const wasm::Config& config) {
//     if (!schema.root.has_value()) {
//         return {
//             .code = err::Code::WASM_NO_ROOT_RULE,
//             .cpp = "",
//             .ts = ""
//         };
//     }

//     const std::string ast_ns = config.ast_ns.size() > 0 ? config.ast_ns : langname;
//     const auto rulesets = ruleset_names(&schema);

//     // registered vectors: the element types returned by the accessors
//     std::vector<std::string> vectors = {};
//     std::ostringstream accessors;

//     const auto write_rule_accessors = [&](const semantics::Rule& rule) {
//         for (const auto& prop : rule.props) {
//             const auto& it = prop.second;
//             if (it.cardinality == semantics::Prop::SINGLE && !is_node_kind(prop_kind(it))) continue;
//             accessors << write_accessor(ast_ns, rule.name, it, rulesets);
//             if (it.cardinality == semantics::Prop::MAP) {
//                 vectors.push_back("std::string");
//                 continue;
//             }
//             if (it.cardinality == semantics::Prop::LIST) {
//                 vectors.push_back(cpp_element_type(ast_ns, it, rulesets));
//             }
//         }
//     };

//     for (const auto& rule : schema.rules) {
//         if (rule.index() == 0) {
//             write_rule_accessors(std::get<semantics::Rule>(rule));
//             continue;
//         }
//         accessors << write_ruleset_accessors(ast_ns, schema, std::get<semantics::Ruleset>(rule));
//     }
//     write_rule_accessors(*schema.root);

//     std::vector<std::string> unique;
//     for (const auto& it : vectors) {
//         if (std::find(unique.begin(), unique.end(), it) != unique.end()) continue;
//         unique.push_back(it);
//     }

//     return {
//         .code = err::Code::OK,
//         .cpp = write_bindings(langname, &schema, config, accessors.str(), unique),
//         .ts = write_ts(langname, &schema)
//     };
// }

// const wasm::res_t wasm::write_cst_module(const std::string& langname, const Config& config) {
//     return {
//         .code = err::Code::OK,
//         .cpp = write_bindings(langname, nullptr, config, "", {}),
//         .ts = write_ts(langname, nullptr)
//     };
// }
