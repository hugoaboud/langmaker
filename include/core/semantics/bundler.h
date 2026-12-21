#pragma once

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "schema.h"

/*
    Semantics : Bundler

    Writes the parser of a gsf as the code of one, containing:
    - One struct for each rule of the schema, whose members are the props of the rule with
      the type of what they read, forward-declared so one may hold another, and a pointer
      where a rule holds itself. Each node says what it is, and prints itself, as
      `core/semantics/tree.h` says a node of an ast must.
    - The code which fills them out of the cst of a document, and the `parse` of it.
*/

namespace langmaker::semantics {

    namespace {

        /** The text of a name, as the code of a C++ string. */
        std::string quoted(const char* text) {
            std::ostringstream ss;
            ss << '"';
            for (const char* at = text; *at != '\0'; at++) {
                switch (*at) {
                    case '"': ss << "\\\""; break;
                    case '\\': ss << "\\\\"; break;
                    case '\n': ss << "\\n"; break;
                    case '\t': ss << "\\t"; break;
                    case '\r': ss << "\\r"; break;
                    default: ss << *at; break;
                }
            }
            ss << '"';
            return ss.str();
        }

        /** The ast of a schema, as the code which builds it again. */
        struct Writer {

            const Grammar& grammar;
            std::ostringstream out = {};

            /** The ruleset the builder of which is written, which a case of it is converted to. */
            std::string ruleset_here = {};

            Writer(const Grammar& grammar): grammar(grammar) {}

            // What the schema says of a rule and of a prop

            const Transform* first(const Prop& prop) const {
                return prop.to > prop.from ? &this->grammar.transforms[prop.from] : nullptr;
            }

            /** Whether a node of the ast is picked by an ast expression of it, which is what a
                semantic ruleset does, and a ruleset of no expression does not. */
            bool has_expressions() const {
                for (uint32_t at = 0; at < this->grammar.ruleset_count; at++) {
                    if (this->grammar.rulesets[at].semantic) return true;
                }
                for (uint32_t at = 0; at < this->grammar.ruleset_count; at++) {
                    const Ruleset& ruleset = this->grammar.rulesets[at];
                    for (uint32_t case_at = ruleset.from; case_at < ruleset.to; case_at++) {
                        const Case& item = this->grammar.cases[case_at];
                        if (item.expr_to > item.expr_from) return true;
                    }
                }
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) {
                    const Rule& rule = this->grammar.rules[at];
                    for (const uint32_t prop_at : this->props_of(rule)) {
                        const Prop& prop = this->grammar.props[prop_at];
                        for (uint32_t one = prop.from; one < prop.to; one++) {
                            if (this->grammar.transforms[one].expr_to > this->grammar.transforms[one].expr_from) return true;
                        }
                    }
                }
                return false;
            }

            /** Whether a prop holds a value read of the cst, and not a node of the ast. */
            bool value(const Prop& prop) const {
                const Transform* transform = this->first(prop);
                return transform == nullptr || transform->kind != Transform::RULE;
            }

            /** Whether a prop holds a reference: a text which names a node of the ast. */
            bool ref(const Prop& prop) const {
                const Transform* transform = this->first(prop);
                return transform != nullptr && transform->kind == Transform::REF;
            }

            /** The path of a reference, which is the rule it names, and the prop of that rule a
                name of a node is read of, as the tables of the gsf interned it. */
            std::string path_of(const Transform& transform) const {
                return transform.name_to > transform.name_from ? this->grammar.names[transform.name_from] : "";
            }

            /** The code which reads the value a prop of a node holds: a text, a number, or a
                reference, which says the path of the rule it names. */
            std::string value_of(const Transform& transform, const std::string& node) const {
                switch (transform.kind) {
                    case Transform::VALUE_OF: return "as_number(" + node + ", input)";
                    case Transform::REF: return "as_ref(" + quoted(this->path_of(transform).c_str()) + ", " + node + ")";
                    default: return "as_text(" + node + ")";
                }
            }

            /**
                The code of the json of a value a prop holds: what it is, where it was read,
                and the text of it. A reference says it is one, so a reader of the json finds
                the node it names, as an editor does.
            */
            std::string value_json(const std::string& data, const Prop& prop) const {
                // a value is written as what it is: a text, a number, a flag, or a reference
                return "value_json(ss, " + data + ", file)";
            }

            /** The first transform of a prop, when it names the branch the cst node is of. */
            const Transform* enum_of(const Prop& prop) const {
                const Transform* transform = this->first(prop);
                return transform != nullptr && transform->kind == Transform::ENUM ? transform : nullptr;
            }

            /** The enum a prop of an enum transform is held by, named after the prop it fills:
                `kind`, `Kind`. */
            std::string enum_type_of(const Prop& prop) const {
                std::string name = prop.key;
                if (!name.empty() && name[0] >= 'a' && name[0] <= 'z') name[0] = (char) (name[0] - 32);
                return name;
            }

            /** The name of a branch as C++ code writes it: in capitals, which no keyword of
                the language is, so `and` and `not` are the members `AND` and `NOT`. */
            static std::string enumerator(const char* key) {
                std::string out = "";
                for (const char* ch = key; *ch != '\0'; ch++) {
                    const char held = *ch;
                    if (held >= 'a' && held <= 'z') out += (char) (held - 32);
                    else if ((held >= 'A' && held <= 'Z') || (held >= '0' && held <= '9')) out += held;
                    else out += '_';
                }
                return out;
            }

            /** The branches of an enum, in the order the gsf writes them. */
            std::vector<const Shape*> branches(const Transform& held) const {
                std::vector<const Shape*> out = {};
                for (uint32_t at = held.from; at < held.to; at++) {
                    if (this->grammar.shapes[at].nested) continue;
                    out.push_back(&this->grammar.shapes[at]);
                }
                return out;
            }

            /** The rule a transform builds, which is a node of any kind when it names
                nothing the schema holds, and the ruleset of it when it builds one. */
            const char* built(const Transform& transform) const {
                if (transform.name_to <= transform.name_from) return "Node";
                const char* name = this->grammar.names[transform.name_from];
                if (this->grammar.find_rule(name) != nullptr) return name;
                if (this->grammar.find_ruleset(name) != nullptr) return name;
                return "Node";
            }

            /** The ruleset a transform builds, which is null when it builds a rule of one. */
            const Ruleset* ruleset_of(const Transform& transform) const {
                if (transform.kind != Transform::RULE || transform.name_to <= transform.name_from) return nullptr;
                return this->grammar.find_ruleset(this->grammar.names[transform.name_from]);
            }

            /** Whether a prop holds a node of a ruleset, which is a variant of the rules of it. */
            bool variant_of_prop(const Prop& prop) const {
                const Transform* transform = this->first(prop);
                return transform != nullptr && this->ruleset_of(*transform) != nullptr;
            }

            /**
                The rules a ruleset holds: the rules of the cases of it, and the ones of the
                rulesets the cases of it name, since a ruleset is a union of rules and a case
                which names a ruleset names the rules of it. A rule is held once.
            */
            void leaves_of(const Ruleset& ruleset, std::vector<const char*>& out) const {
                std::vector<const Ruleset*> seen = { &ruleset };
                this->leaves_in(ruleset, out, seen);
            }

            void leaves_in(const Ruleset& ruleset, std::vector<const char*>& out, std::vector<const Ruleset*>& seen) const {
                for (uint32_t at = ruleset.from; at < ruleset.to; at++) {
                    const Case& item = this->grammar.cases[at];
                    const Ruleset* inner = this->grammar.find_ruleset(item.name);

                    // a case which names a ruleset hands the node to it, and the rules of it
                    // are the ones of this ruleset as well
                    if (inner != nullptr) {
                        bool visited = false;
                        for (const Ruleset* one : seen) {
                            if (one == inner) visited = true;
                        }
                        if (visited) continue;
                        seen.push_back(inner);
                        this->leaves_in(*inner, out, seen);
                        continue;
                    }
                    if (this->grammar.find_rule(item.name) == nullptr) continue;

                    bool held = false;
                    for (const char* one : out) {
                        if (std::string(one) == item.name) held = true;
                    }
                    if (!held) out.push_back(item.name);
                }
            }

            /** The type a prop holds a node by: the rule it builds, the ruleset which holds
                the rules of it, or a node of any kind. */
            std::string node_type(const Transform& transform) const {
                const char* name = this->built(transform);
                if (this->grammar.find_ruleset(name) != nullptr) return name;
                return std::string(name) + "*";
            }

            /** The type of the member a prop is held by. */
            std::string type_of(const Prop& prop) const {
                if (this->enum_of(prop) != nullptr) return this->enum_type_of(prop);

                const Transform* transform = this->first(prop);
                const bool nodes = !this->value(prop);
                const std::string held = nodes ? this->node_type(*transform) : "langmaker::AST::Data";

                if (prop.cardinality == Prop::LIST) return "std::vector<" + held + ">";
                if (prop.cardinality == Prop::MAP) return "std::unordered_map<std::string, " + held + ">";
                return held;
            }

            /**
                The type of the parameter a prop is given to the constructor of a node by:
                a prop of one value is the value of it, and one which may hold nothing is a
                value which may hold none of it, so a node is built without it. A list and a
                map hold the many values of them, which a node is built with as they are.
            */
            std::string param_type(const Prop& prop) const {
                const std::string held = this->type_of(prop);
                if (prop.cardinality != Prop::SINGLE) return held;
                if (prop.optional) return "std::optional<" + held + ">";
                return held;
            }

            /** The value a prop of nothing holds: a node of no kind, or a value of no text. */
            static std::string empty_of(const std::string& type) {
                if (!type.empty() && type.back() == '*') return "nullptr";
                return type + "{}";
            }

            /** The value a parameter of a prop holds, as the member of it is built of it: a
                prop which may hold nothing holds none of it where the parameter holds none. */
            std::string param_value(const Prop& prop) const {
                if (prop.cardinality != Prop::SINGLE || !prop.optional) {
                    return "std::move(" + std::string(prop.key) + ")";
                }
                return "std::move(" + std::string(prop.key) + ").value_or(" + empty_of(this->type_of(prop)) + ")";
            }

            /** The node a prop holds, as the code of an expression which reads it: a prop of
                a ruleset holds a variant of the rules of it, and the node is the one it holds. */
            std::string node_of(const Prop& prop, const std::string& expr) const {
                if (!this->variant_of_prop(prop)) return expr;
                return std::string(this->built(*this->first(prop))) + "_node(" + expr + ")";
            }

            // The nodes of the ast

            void base() {
                // the json of a value a prop holds, written once for every prop of every rule
                out << "    namespace {\n\n";
                out << "        /** The json of a value a prop holds: what it is, where it was read,\n";
                out << "            and the text of it. A reference says it is one, so a reader of the\n";
                out << "            json of a tree finds the node it names. */\n";
                out << "        inline std::string data_json(const char* kind, const uint32_t start, const uint32_t end, std::string text) {\n";
                out << "            std::ostringstream ss;\n";
                out << "            ss << \"{\\\"kind\\\":\\\"\" << kind << \"\\\",\\\"start\\\":\" << start;\n";
                out << "            ss << \",\\\"end\\\":\" << end << \",\\\"text\\\":\\\"\" << json_escape(text) << \"\\\"}\";\n";
                out << "            return ss.str();\n";
                out << "        }\n";
                out << "\n";
                out << "        /** The json of a value a prop holds, as what it is. */\n";
                out << "        inline void value_json(std::ostringstream& ss, const langmaker::AST::Data& data, const std::string& file) {\n";
                out << "            switch (data.kind) {\n";
                out << "                case langmaker::AST::Data::STRING:\n";
                out << "                    if (data.value.string != nullptr && data.start == data.end) { ss << '\"' << json_escape(data.value.string) << '\"'; break; }\n";
                out << "                    ss << data_json(\"text\", data.start, data.end, data.text(file));\n";
                out << "                    break;\n";
                out << "                case langmaker::AST::Data::REF:\n";
                out << "                    ss << langmaker::AST::ref_json(data.value.string, data.start, data.end, data.text(file));\n";
                out << "                    break;\n";
                out << "                case langmaker::AST::Data::NUMBER: ss << data.value.number; break;\n";
                out << "                case langmaker::AST::Data::BOOLEAN: ss << (data.value.boolean ? \"true\" : \"false\"); break;\n";
                out << "            }\n";
                out << "        }\n";
                out << "    }\n\n";
                out << "    /** The base of every node of this ast. */\n";
                out << "    struct Node : langmaker::AST::node_t {\n";
                out << "        virtual ~Node() = default;\n";
                out << "        virtual const char* kind_str() const = 0;\n";
                out << "        virtual void collect_errors(std::vector<langmaker::err::AST::Error>& out) const = 0;\n";
                out << "        virtual std::string to_str(std::string file, uint16_t depth = 0) const = 0;\n";
                out << "        virtual std::string to_json(std::string file) const = 0;\n";
                out << "        virtual void check(langmaker::semantics::Checker& checker) const = 0;\n";
                // an ast expression reads the props of the nodes above the one it builds, so
                // a node says what a prop of it holds, whatever it holds
                if (this->has_expressions()) {
                    out << "\n";
                    out << "        /** The node a prop of this node holds, which an ast path reads. */\n";
                    out << "        virtual const Node* ast_prop(const char*) const { return nullptr; }\n";
                    out << "\n";
                    out << "        /** The text a prop of this node holds, which an ast path reads. */\n";
                    out << "        virtual bool ast_text(const char*, const std::string&, std::string&) const { return false; }\n";
                }
                out << "    };\n\n";

            }

            /** The props of a rule, once for each name written for it: what a node of the ast
                holds is read by the name of a prop, so a node holds one value of a name. */
            std::vector<uint32_t> props_of(const Rule& rule) const {
                std::vector<uint32_t> out = {};
                for (uint32_t at = rule.from; at < rule.to; at++) {
                    bool written = false;
                    for (uint32_t one = rule.from; one < at; one++) {
                        if (std::string(this->grammar.props[one].key) == this->grammar.props[at].key) written = true;
                    }
                    if (!written) out.push_back(at);
                }
                return out;
            }

            /** The structs of the rules, forward declared so one may hold another. */
            void forwards() {
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) {
                    out << "    struct " << this->grammar.rules[at].name << ";\n";
                }
                out << "\n";
            }

            /**
                The rulesets of the gsf: a ruleset is an alias for the union of the rules of
                the cases of it, which is a std::variant of the nodes of them, so a node held
                by one is checked at run time, and no node carries a kind of its own. The
                nodes of a ruleset are only forward declared here, so what a variant of them
                is read by is written with them, below the rules of the gsf.
            */
            void rulesets() {
                for (uint32_t at = 0; at < this->grammar.ruleset_count; at++) {
                    const Ruleset& ruleset = this->grammar.rulesets[at];
                    std::vector<const char*> leaves = {};
                    this->leaves_of(ruleset, leaves);

                    out << "    /** The ruleset `" << ruleset.name << "` of the gsf: the rule a case of it is. */\n";
                    out << "    using " << ruleset.name << " = std::variant<";
                    if (leaves.empty()) out << "Node*";
                    for (size_t one = 0; one < leaves.size(); one++) {
                        if (one > 0) out << ", ";
                        out << leaves[one] << "*";
                    }
                    out << ">;\n\n";
                }
            }

            /** The code which reads the node a ruleset holds, written once the rules of the
                gsf are declared: a node is one of the rules of the cases of the ruleset, so
                a node of it is read as a node of the ast, whichever case it is of. */
            void ruleset_nodes() {
                for (uint32_t at = 0; at < this->grammar.ruleset_count; at++) {
                    const Ruleset& ruleset = this->grammar.rulesets[at];
                    out << "    /** The node a `" << ruleset.name << "` holds, whichever case of it a node\n";
                    out << "        is, which is null where it holds none. */\n";
                    out << "    inline Node* " << ruleset.name << "_node(const " << ruleset.name << "& value) {\n";
                    out << "        return std::visit([](auto* one) -> Node* { return one; }, value);\n";
                    out << "    }\n\n";
                }
                if (this->grammar.ruleset_count > 0) {
                    out << "    /** The node of a ruleset as a case of another ruleset, which holds the\n";
                    out << "        rules of the one it is. */\n";
                    out << "    template <typename To, typename From>\n";
                    out << "    To ruleset_as(const From& value) {\n";
                    out << "        return std::visit([](auto* one) -> To { return one; }, value);\n";
                    out << "    }\n\n";
                }
            }

            void rules() {
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) {
                    const Rule& rule = this->grammar.rules[at];
                    out << "    /** The rule `" << rule.name << "` of the gsf. */\n";
                    out << "    struct " << rule.name << " : Node {\n\n";

                    for (const uint32_t prop_at : this->props_of(rule)) {
                        const Prop& prop = this->grammar.props[prop_at];
                        this->enumeration(prop);
                        out << "        " << this->type_of(prop) << ' ' << prop.key << " = {};\n";
                    }
                    if (rule.to > rule.from) out << "\n";

                    this->constructor(rule);
                    this->methods(rule);
                    out << "    };\n\n";
                }
            }

            /** The enum the member of a prop of an enum transform is held by, written above it. */
            void enumeration(const Prop& prop) {
                const Transform* enumerated = this->enum_of(prop);
                if (enumerated == nullptr) return;

                const std::string type = this->enum_type_of(prop);
                const std::vector<const Shape*> held = this->branches(*enumerated);

                out << "        /** The branch of a cst node a `" << prop.key << "` names: */\n";
                out << "        enum class " << type << " : uint8_t {\n";
                for (size_t at = 0; at < held.size(); at++) {
                    out << "            " << enumerator(held[at]->key) << (at == 0 ? " = 0x00" : "") << ",\n";
                }
                out << "        };\n\n";

                // the name of a branch is the one the gsf writes, which is what prints
                out << "        static const char* " << prop.key << "_str(" << type << " value) {\n";
                out << "            switch (value) {\n";
                for (const Shape* one : held) {
                    out << "                case " << type << "::" << enumerator(one->key) << ": return " << quoted(one->key) << ";\n";
                }
                out << "            }\n";
                out << "            return \"\";\n";
                out << "        }\n\n";
            }

            /**
                The constructor of a node: the props it holds are the arguments of it, in the
                order the gsf writes them, and a node of no prop is built of nothing. A prop
                which may hold nothing is given as a value which may hold none of it, and a
                list or a map is given as the many it holds, so a node is built of the props
                a gsf declares and of no other.
            */
            void constructor(const Rule& rule) {
                out << "        /** A node of the rule `" << rule.name << "`, out of the props of it. */\n";
                out << "        " << rule.name << "(";

                bool first = true;
                for (const uint32_t prop_at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[prop_at];
                    if (!first) out << ", ";
                    first = false;
                    out << this->param_type(prop) << ' ' << prop.key << " = {}";
                }
                out << ");\n\n";
            }

            /** What a node of the ast says of itself, and what it holds: written below it. */
            void methods(const Rule& rule) {
                out << "        const char* kind_str() const override;\n\n";
                out << "        void collect_errors(std::vector<langmaker::err::AST::Error>& out) const override;\n\n";
                out << "        std::string to_str(std::string file, uint16_t depth = 0) const override;\n\n";
                out << "        std::string to_json(std::string file) const override;\n\n";
                out << "        ~" << rule.name << "() override;\n\n";
                out << "        void check(langmaker::semantics::Checker& checker) const override;\n";

                // a node says what a prop of it holds, when an ast expression reads one
                if (!this->has_expressions()) return;
                out << "\n";
                out << "        const Node* ast_prop(const char* key) const override;\n\n";
                out << "        bool ast_text(const char* key, const std::string& input, std::string& out) const override;\n";
            }

            /**
                The code which says what a prop of a node holds, which an ast expression reads
                as a term of its path: a prop which holds a node says it, and one which holds a
                value says the text of it.
            */
            void accessors(const Rule& rule) {
                if (!this->has_expressions()) return;

                out << "    inline const Node* " << rule.name << "::ast_prop(const char* key) const {\n";
                for (const uint32_t at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[at];
                    if (this->value(prop) || prop.cardinality != Prop::SINGLE) continue;
                    out << "        if (std::string(key) == " << quoted(prop.key) << ") return " << this->node_of(prop, "this->" + std::string(prop.key)) << ";\n";
                }
                out << "        return nullptr;\n";
                out << "    }\n\n";

                out << "    inline bool " << rule.name << "::ast_text(const char* key, const std::string& input, std::string& out) const {\n";
                for (const uint32_t at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[at];
                    if (!this->value(prop) || prop.cardinality != Prop::SINGLE) continue;

                    // an enum prop reads as the name of the branch it holds
                    if (this->enum_of(prop) != nullptr) {
                        out << "        if (std::string(key) == " << quoted(prop.key) << ") {\n";
                        out << "            out = " << rule.name << "::" << prop.key << "_str(this->" << prop.key << ");\n";
                        out << "            return true;\n";
                        out << "        }\n";
                        continue;
                    }

                    out << "        if (std::string(key) == " << quoted(prop.key) << ") {\n";
                    out << "            if (this->" << prop.key << ".kind != langmaker::AST::Data::STRING) return false;\n";
                    out << "            out = this->" << prop.key << ".text(input);\n";
                    out << "            return true;\n";
                    out << "        }\n";
                }
                out << "        return false;\n";
                out << "    }\n\n";
            }

            /** The methods of every node, written once all of them are declared. */
            void bodies() {
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) this->body(this->grammar.rules[at]);
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) this->constructs(this->grammar.rules[at]);
            }

            /** The code of the constructor of a node: the arguments of it, as it holds them. */
            void constructs(const Rule& rule) {
                out << "    inline " << rule.name << "::" << rule.name << "(";

                bool first = true;
                for (const uint32_t prop_at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[prop_at];
                    if (!first) out << ", ";
                    first = false;
                    out << this->param_type(prop) << ' ' << prop.key;
                }
                out << ")";

                bool any = false;
                for (const uint32_t prop_at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[prop_at];
                    out << (any ? ", " : " : ");
                    any = true;
                    out << prop.key << "(" << this->param_value(prop) << ")";
                }
                out << " {}\n\n";
            }

            /** The code which deletes a tree of nodes: a node owns the nodes it holds, so a
                node is deleted by deleting the one which holds it, and a tree at its root. */
            void destroyers() {
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) {
                    const Rule& rule = this->grammar.rules[at];

                    out << "    inline " << rule.name << "::~" << rule.name << "() {\n";
                    for (const uint32_t prop_at : this->props_of(rule)) {
                        const Prop& prop = this->grammar.props[prop_at];
                        if (this->value(prop)) continue;

                        if (prop.cardinality == Prop::SINGLE) {
                            out << "        delete " << this->node_of(prop, "this->" + std::string(prop.key)) << ";\n";
                        }
                        else if (prop.cardinality == Prop::LIST) {
                            out << "        for (auto& it : this->" << prop.key << ") delete " << this->node_of(prop, "it") << ";\n";
                        }
                        else {
                            out << "        for (auto& it : this->" << prop.key << ") delete " << this->node_of(prop, "it.second") << ";\n";
                        }
                    }
                    out << "    }\n\n";
                }
            }

            /** What a node of the ast says of itself, and what it holds. */
            void body(const Rule& rule) {
                out << "    inline const char* " << rule.name << "::kind_str() const { return " << quoted(rule.name) << "; }\n\n";

                out << "    inline void " << rule.name << "::collect_errors(std::vector<langmaker::err::AST::Error>& out) const {\n";
                out << "            for (const auto& it : this->errors) out.push_back(it);\n";
                for (const uint32_t at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[at];
                    if (this->value(prop)) continue;
                    if (prop.cardinality == Prop::SINGLE) {
                        out << "            if (const Node* node = " << this->node_of(prop, "this->" + std::string(prop.key)) << ") node->collect_errors(out);\n";
                    }
                    else if (prop.cardinality == Prop::LIST) {
                        out << "            for (const auto& it : this->" << prop.key << ") if (const Node* node = " << this->node_of(prop, "it") << ") node->collect_errors(out);\n";
                    }
                    else {
                        out << "            for (const auto& it : this->" << prop.key << ") if (const Node* node = " << this->node_of(prop, "it.second") << ") node->collect_errors(out);\n";
                    }
                }
                out << "        }\n\n";

                out << "    inline std::string " << rule.name << "::to_str(std::string file, uint16_t depth) const {\n";
                out << "            std::ostringstream ss;\n";
                out << "            for (uint16_t i = 0; i < depth; i++) ss << \" \";\n";
                out << "            ss << " << quoted(rule.name) << " << \" [\" << this->start << \":\" << this->end << \"]\\n\";\n";
                for (const uint32_t at : this->props_of(rule)) {
                    this->print(rule.name, this->grammar.props[at]);
                }
                out << "            for (const auto& it : this->errors) ss << it.code_str() << \": \" << it.message() << \"\\n\";\n";
                out << "            return ss.str();\n";
                out << "        }\n\n";

                out << "    inline std::string " << rule.name << "::to_json(std::string file) const {\n";
                out << "            std::ostringstream ss;\n";
                out << "            ss << \"{\\\"kind\\\":\\\"\" << " << quoted(rule.name) << " << '\"';\n";
                out << "            ss << \",\\\"start\\\":\" << this->start << \",\\\"end\\\":\" << this->end;\n";
                out << "            ss << \",\\\"text\\\":\\\"\" << json_escape(langmaker::AST::node_t::text(file)) << '\"';\n";
                // a node always says the props it holds, so a reader of a tree tells a node
                // from the value of a prop, which holds a text or a reference and no props
                out << "            ss << \",\\\"props\\\":{\";\n";
                bool first = true;
                for (const uint32_t at : this->props_of(rule)) {
                    this->json(rule.name, this->grammar.props[at], first);
                    first = false;
                }
                out << "            ss << '}';\n";
                out << "            ss << '}';\n";
                out << "            return ss.str();\n";
                out << "        }\n\n";

                this->checker(rule);
                this->accessors(rule);
            }

            /**
                The code which says what a node of the ast is known by, and what the references
                of it name, which the checks of the ast read: a node is known by its own text and
                by the texts it holds, and a reference says the rule it names.
            */
            void checker(const Rule& rule) {
                const std::string kind = quoted(rule.name);

                out << "    inline void " << rule.name << "::check(langmaker::semantics::Checker& checker) const {\n";
                out << "            checker.named(" << kind << ", \"\", checker.text_of(this->start, this->end));\n";

                for (const uint32_t at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[at];
                    const Transform* transform = this->first(prop);
                    if (transform == nullptr) continue;

                    const std::string key = quoted(prop.key);
                    const std::string member = std::string("this->") + prop.key;

                    // a prop which holds nodes is checked by the nodes it holds
                    if (transform->kind == Transform::RULE) {
                        if (prop.cardinality == Prop::SINGLE) {
                            out << "            if (const Node* node = " << this->node_of(prop, member) << ") node->check(checker);\n";
                        }
                        else if (prop.cardinality == Prop::LIST) {
                            out << "            for (const auto& it : " << member << ") if (const Node* node = " << this->node_of(prop, "it") << ") node->check(checker);\n";
                        }
                        else {
                            out << "            for (const auto& it : " << member << ") if (const Node* node = " << this->node_of(prop, "it.second") << ") node->check(checker);\n";
                        }
                        continue;
                    }

                    // a reference names the node its ast expression reads, which starts on
                    // the node of the rule the reference is written in
                    if (transform->kind == Transform::REF) {
                        if (prop.cardinality == Prop::SINGLE) {
                            out << "            checker.reference(" << member << ", ast_expression(" << transform->expr_from << ", " << transform->expr_to << ", this, checker.input, &" << member << ".cst));\n";
                        }
                        else if (prop.cardinality == Prop::LIST) {
                            out << "            for (const auto& it : " << member << ") checker.reference(it, ast_expression(" << transform->expr_from << ", " << transform->expr_to << ", this, checker.input, &it.cst));\n";
                        }
                        else {
                            out << "            for (const auto& it : " << member << ") checker.reference(it.second, ast_expression(" << transform->expr_from << ", " << transform->expr_to << ", this, checker.input, &it.second.cst));\n";
                        }
                        continue;
                    }

                    // a text names the node it is held by, and a number or a flag names nothing
                    if (transform->kind != Transform::TEXT_OF) continue;

                    if (prop.cardinality == Prop::SINGLE) {
                        out << "            if (" << member << ".kind == langmaker::AST::Data::STRING) checker.named(" << kind << ", " << key
                            << ", checker.text_of(" << member << ".start, " << member << ".end));\n";
                    }
                    else if (prop.cardinality == Prop::LIST) {
                        out << "            for (const auto& it : " << member << ") if (it.kind == langmaker::AST::Data::STRING) checker.named(" << kind << ", " << key
                            << ", checker.text_of(it.start, it.end));\n";
                    }
                    else {
                        out << "            for (const auto& it : " << member << ") if (it.second.kind == langmaker::AST::Data::STRING) checker.named(" << kind << ", " << key
                            << ", checker.text_of(it.second.start, it.second.end));\n";
                    }
                }

                out << "        }\n";
            }

            /** The line which prints a prop of a node, in the text of the tree. */
            void print(const std::string& rule, const Prop& prop) {
                out << "            for (uint16_t i = 0; i < depth + 1; i++) ss << \" \";\n";

                if (this->enum_of(prop) != nullptr) {
                    out << "            ss << " << quoted(prop.key) << " << \": \" << " << rule << "::" << prop.key << "_str(this->" << prop.key << ") << \"\\n\";\n";
                    return;
                }

                if (this->value(prop) && prop.cardinality != Prop::SINGLE) {
                    // a prop of many values prints each of them, as a node of many does
                    out << "            ss << " << quoted(prop.key) << " << \": \" << this->" << prop.key << ".size() << \" values\\n\";\n";
                    if (prop.cardinality == Prop::LIST) {
                        out << "            for (const auto& it : this->" << prop.key << ") { for (uint16_t i = 0; i < depth + 1; i++) ss << \" \"; ss << it.text(file) << \"\\n\"; }\n";
                    }
                    else {
                        out << "            for (const auto& it : this->" << prop.key << ") { for (uint16_t i = 0; i < depth + 1; i++) ss << \" \"; ss << it.first << \": \" << it.second.text(file) << \"\\n\"; }\n";
                    }
                    return;
                }

                if (this->value(prop)) {
                    // a value prints as what it is: a text, a number, or a flag
                    out << "            ss << " << quoted(prop.key) << " << \": \";\n";
                    out << "            switch (this->" << prop.key << ".kind) {\n";
                    out << "                case langmaker::AST::Data::NUMBER: ss << this->" << prop.key << ".value.number; break;\n";
                    out << "                case langmaker::AST::Data::BOOLEAN: ss << (this->" << prop.key << ".value.boolean ? \"true\" : \"false\"); break;\n";
                    out << "                default: ss << '\"' << this->" << prop.key << ".text(file) << '\"'; break;\n";
                    out << "            }\n";
                    out << "            ss << \"\\n\";\n";
                    return;
                }
                if (prop.cardinality == Prop::SINGLE) {
                    out << "            ss << " << quoted(prop.key) << " << \":\\n\";\n";
                    out << "            if (const Node* node = " << this->node_of(prop, "this->" + std::string(prop.key)) << ") ss << node->to_str(file, depth + 1);\n";
                    return;
                }
                if (prop.cardinality == Prop::LIST) {
                    out << "            ss << " << quoted(prop.key) << " << \": \" << this->" << prop.key << ".size() << \" nodes\\n\";\n";
                    out << "            for (const auto& it : this->" << prop.key << ") { if (const Node* node = " << this->node_of(prop, "it") << ") ss << node->to_str(file, depth + 1); }\n";
                    return;
                }
                out << "            ss << " << quoted(prop.key) << " << \": \" << this->" << prop.key << ".size() << \" entries\\n\";\n";
                out << "            for (const auto& it : this->" << prop.key << ") { if (const Node* node = " << this->node_of(prop, "it.second") << ") ss << it.first << \":\\n\" << node->to_str(file, depth + 1); }\n";
            }

            /** The line which prints a prop of a node, in the json of the tree. */
            void json(const std::string& rule, const Prop& prop, const bool first) {
                // the key of a prop is quoted on both sides, as json says one
                out << "            ss << " << (first ? "\"\"" : "\",\"") << " << \"\\\"\" << " << quoted(prop.key) << " << \"\\\":\";\n";

                if (this->enum_of(prop) != nullptr) {
                    out << "            ss << '\"' << " << rule << "::" << prop.key << "_str(this->" << prop.key << ") << '\"';\n";
                    return;
                }

                if (this->value(prop) && prop.cardinality != Prop::SINGLE) {
                    // a prop of many values is an array of them, or an object keyed by them
                    if (prop.cardinality == Prop::LIST) {
                        out << "            ss << '[';\n";
                        out << "            for (size_t i = 0; i < this->" << prop.key << ".size(); i++) {\n";
                        out << "                if (i > 0) ss << ',';\n";
                        out << "                " << this->value_json(std::string("this->") + prop.key + "[i]", prop) << ";\n";
                        out << "            }\n";
                        out << "            ss << ']';\n";
                    }
                    else {
                        out << "            ss << '{';\n";
                        out << "            bool entry = true;\n";
                        out << "            for (const auto& it : this->" << prop.key << ") {\n";
                        out << "                ss << (entry ? \"\" : \",\") << '\"' << json_escape(it.first) << \"\\\":\";\n";
                        out << "                entry = false;\n";
                        out << "                " << this->value_json("it.second", prop) << ";\n";
                        out << "            }\n";
                        out << "            ss << '}';\n";
                    }
                    return;
                }

                if (this->value(prop)) {
                    out << "            " << this->value_json(std::string("this->") + prop.key, prop) << ";\n";
                    return;
                }
                if (prop.cardinality == Prop::SINGLE) {
                    out << "            if (const Node* node = " << this->node_of(prop, "this->" + std::string(prop.key)) << ") ss << node->to_json(file);\n";
                    out << "            else ss << \"null\";\n";
                    return;
                }
                if (prop.cardinality == Prop::LIST) {
                    out << "            ss << '[';\n";
                    out << "            for (size_t i = 0; i < this->" << prop.key << ".size(); i++) {\n";
                    out << "                if (i > 0) ss << ',';\n";
                    out << "                if (const Node* node = " << this->node_of(prop, "this->" + std::string(prop.key) + "[i]") << ") ss << node->to_json(file);\n";
                    out << "                else ss << \"null\";\n";
                    out << "            }\n";
                    out << "            ss << ']';\n";
                    return;
                }
                out << "            ss << '{';\n";
                out << "            bool entry = true;\n";
                out << "            for (const auto& it : this->" << prop.key << ") {\n";
                out << "                ss << (entry ? \"\" : \",\") << '\"' << json_escape(it.first) << \"\\\":\";\n";
                out << "                entry = false;\n";
                out << "                if (const Node* node = " << this->node_of(prop, "it.second") << ") ss << node->to_json(file);\n";
                out << "                else ss << \"null\";\n";
                out << "            }\n";
                out << "            ss << '}';\n";
            }

            // The code which fills the nodes out of a cst

            /** The helpers a generated parser reads a cst with, written once for all rules. */
            void helpers() {
                out << "    namespace {\n\n";
                out << "        /** The nodes a selector read: a selector reads a node or a few of them, so\n";
                out << "            the list of them is held where it is read, and a list which grows is\n";
                out << "            the only one which is a thing of its own to free. */\n";
                out << "        struct Nodes {\n";
                out << "            const langmaker::CST::Node* local[4] = {};\n";
                out << "            const langmaker::CST::Node** at = local;\n";
                out << "            uint32_t count = 0;\n";
                out << "            uint32_t room = 4;\n\n";
                out << "            Nodes() = default;\n";
                out << "            Nodes(std::initializer_list<const langmaker::CST::Node*> from) { for (const auto* one : from) this->push_back(one); }\n";
                out << "            Nodes(const Nodes& other) { this->add(other.begin(), other.end()); }\n";
                out << "            Nodes(Nodes&& other) noexcept { this->take(other); }\n";
                out << "            Nodes& operator=(const Nodes& other) { if (this != &other) { this->count = 0; this->add(other.begin(), other.end()); } return *this; }\n";
                out << "            Nodes& operator=(Nodes&& other) noexcept { if (this != &other) { this->count = 0; this->take(other); } return *this; }\n";
                out << "            ~Nodes() { if (this->at != this->local) delete[] this->at; }\n\n";
                out << "            uint32_t size() const { return this->count; }\n";
                out << "            bool empty() const { return this->count == 0; }\n";
                out << "            const langmaker::CST::Node* front() const { return this->at[0]; }\n";
                out << "            const langmaker::CST::Node* operator[](const uint32_t at) const { return this->at[at]; }\n";
                out << "            const langmaker::CST::Node** begin() const { return this->at; }\n";
                out << "            const langmaker::CST::Node** end() const { return this->at + this->count; }\n";
                out << "            const langmaker::CST::Node** begin() { return this->at; }\n";
                out << "            const langmaker::CST::Node** end() { return this->at + this->count; }\n\n";
                out << "            void push_back(const langmaker::CST::Node* node) {\n";
                out << "                if (this->count == this->room) this->grow();\n";
                out << "                this->at[this->count++] = node;\n";
                out << "            }\n\n";
                out << "            void add(const langmaker::CST::Node** from, const langmaker::CST::Node** to) {\n";
                out << "                for (const auto** one = from; one != to; one++) this->push_back(*one);\n";
                out << "            }\n\n";
                out << "            void insert(const langmaker::CST::Node** at, const langmaker::CST::Node** from, const langmaker::CST::Node** to) {\n";
                out << "                (void) at;\n";
                out << "                this->add(from, to);\n";
                out << "            }\n\n";
                out << "            void grow() {\n";
                out << "                const uint32_t room = this->room * 2;\n";
                out << "                const langmaker::CST::Node** kept = new const langmaker::CST::Node*[room];\n";
                out << "                for (uint32_t at = 0; at < this->count; at++) kept[at] = this->at[at];\n";
                out << "                if (this->at != this->local) delete[] this->at;\n";
                out << "                this->at = kept;\n";
                out << "                this->room = room;\n";
                out << "            }\n\n";
                out << "            void take(Nodes& other) {\n";
                out << "                if (other.at == other.local) {\n";
                out << "                    for (uint32_t at = 0; at < other.count; at++) this->local[at] = other.at[at];\n";
                out << "                    this->at = this->local;\n";
                out << "                    this->count = other.count;\n";
                out << "                    this->room = 4;\n";
                out << "                    other.count = 0;\n";
                out << "                    return;\n";
                out << "                }\n";
                out << "                this->at = other.at;\n";
                out << "                this->count = other.count;\n";
                out << "                this->room = other.room;\n";
                out << "                other.at = other.local;\n";
                out << "                other.count = 0;\n";
                out << "                other.room = 4;\n";
                out << "            }\n";
                out << "        };\n\n";

                out << "        /** The nodes which are the rule, the n-th of them when one is named. */\n";
                // a repetition is written as a group, so the rules a selector reads are
                // looked for inside the groups of a node as well
                out << "        void by_rule_in(Nodes& out, const langmaker::CST::Node& node, const char* rule, const uint16_t index) {\n";
                out << "            uint16_t occurrence = index;\n";
                out << "            for (const auto& it : node.children) {\n";
                out << "                if (it.kind == langmaker::CST::Node::Kind::GROUP && it.rule != rule) { by_rule_in(out, it, rule, index); continue; }\n";
                out << "                if (it.rule != rule) continue;\n";
                out << "                if (index == 0) { out.push_back(&it); continue; }\n";
                out << "                if (occurrence-- > 0) continue;\n";
                out << "                out.push_back(&it);\n";
                out << "                break;\n";
                out << "            }\n";
                out << "        }\n\n";

                out << "        Nodes by_rule(const Nodes& from, const char* rule, const uint16_t index) {\n";
                out << "            Nodes out = {};\n";
                out << "            for (const auto* node : from) by_rule_in(out, *node, rule, index);\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        /** The nodes of the group a rule writes as its n-th term. */\n";
                out << "        Nodes by_group(const Nodes& from, const char* rule, const uint16_t term) {\n";
                out << "            Nodes out = {};\n";
                out << "            for (const auto* node : from) {\n";
                out << "                if (node->rule != rule) continue;\n";
                out << "                for (const auto& it : node->children) {\n";
                out << "                    if (it.kind == langmaker::CST::Node::Kind::GROUP && it.term == term) out.push_back(&it);\n";
                out << "                }\n";
                out << "            }\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        /** The children of the nodes which are the n-th term of their rule. */\n";
                out << "        Nodes by_index(const Nodes& from, const uint16_t term) {\n";
                out << "            Nodes out = {};\n";
                out << "            for (const auto* node : from) {\n";
                out << "                for (const auto& it : node->children) {\n";
                out << "                    if (it.term == term) out.push_back(&it);\n";
                out << "                }\n";
                out << "            }\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        /** The parent of each node, which `^` names. */\n";
                out << "        Nodes by_parent(const Nodes& from) {\n";
                out << "            Nodes out = {};\n";
                out << "            for (const auto* node : from) {\n";
                out << "                if (node->parent != nullptr) out.push_back(node->parent);\n";
                out << "            }\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        /** The nodes in the order the cst holds them, which a list of what\n";
                out << "            every alternative of a selector read is held in. */\n";
                out << "        Nodes by_position(Nodes nodes) {\n";
                out << "            std::stable_sort(nodes.begin(), nodes.end(), [](const langmaker::CST::Node* one, const langmaker::CST::Node* other) {\n";
                out << "                return one->start < other->start;\n";
                out << "            });\n";
                out << "            return nodes;\n";
                out << "        }\n\n";

                out << "        /** What the text of a node reads as a value. */\n";
                out << "        langmaker::AST::Data as_text(const langmaker::CST::Node& node) {\n";
                out << "            langmaker::AST::Data out = {};\n";
                out << "            out.kind = langmaker::AST::Data::STRING;\n";
                out << "            out.start = node.start;\n";
                out << "            out.end = node.end;\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        /** What the text of a node reads as a value, when it is a reference to\n";
                out << "            a node of the rule the path names. */\n";
                out << "        langmaker::AST::Data as_ref(const char* path, const langmaker::CST::Node& node) {\n";
                out << "            langmaker::AST::Data out = as_text(node);\n";
                out << "            out.kind = langmaker::AST::Data::REF;\n";
                out << "            out.value.string = path;\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        langmaker::AST::Data as_number(const langmaker::CST::Node& node, const std::string& input) {\n";
                out << "            langmaker::AST::Data out = as_text(node);\n";
                out << "            out.kind = langmaker::AST::Data::NUMBER;\n";
                out << "            for (uint32_t at = node.start; at < node.end && at < input.size(); at++) {\n";
                out << "                const char ch = input[at];\n";
                out << "                if (ch < '0' || ch > '9') continue;\n";
                out << "                out.value.number = (out.value.number * 10) + (ch - '0');\n";
                out << "            }\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        langmaker::AST::Data as_flag(const bool value) {\n";
                out << "            langmaker::AST::Data out = {};\n";
                out << "            out.kind = langmaker::AST::Data::BOOLEAN;\n";
                out << "            out.value.boolean = value;\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        langmaker::AST::Data as_name(const char* name) {\n";
                out << "            langmaker::AST::Data out = {};\n";
                out << "            out.kind = langmaker::AST::Data::STRING;\n";
                out << "            out.value.string = name;\n";
                out << "            return out;\n";
                out << "        }\n\n";

                out << "        /** The key of a map entry: the text the key selector of the prop reads. */\n";
                out << "        std::string key_of(const Nodes& found, const std::string& input) {\n";
                out << "            if (found.empty()) return \"\";\n";
                out << "            const langmaker::CST::Node& node = *found.front();\n";
                out << "            return node.end > node.start ? input.substr(node.start, node.end - node.start) : \"\";\n";
                out << "        }\n\n";

                out << "        // the rules of the gsf, built out of the cst of a document\n";
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) {
                    const Rule& rule = this->grammar.rules[at];
                    out << "        " << rule.name << "* build_" << rule.name << "(const langmaker::CST::Node& cst, const std::string& input, Node* parent = nullptr);\n";
                }
                for (uint32_t at = 0; at < this->grammar.ruleset_count; at++) {
                    const char* name = this->grammar.rulesets[at].name;
                    out << "        " << name << " build_" << name << "(const langmaker::CST::Node& cst, const std::string& input, Node* parent = nullptr);\n";
                }
                out << "\n";
            }

            /**
                The ast expressions of the schema, as the tables a generated parser reads them
                with, and the code which reads them: an expression is a comparison of a path of
                the ast, and the operators which combine the comparisons written before it.
            */
            void expressions() {
                if (!this->has_expressions()) return;

                // a table holds what a case reads, and one element of a kind of its own when
                // it holds nothing, since no table of none is a table of C++
                const uint32_t term_count = this->grammar.ast_term_count;
                const uint32_t condition_count = this->grammar.condition_count;

                out << "        // the ast expressions of the gsf, read on the nodes above the one they build\n";
                out << "        const langmaker::semantics::AstTerm AST_TERMS[" << (term_count == 0 ? 1 : term_count) << "] = {\n";
                for (uint32_t at = 0; at < term_count; at++) {
                    const AstTerm& term = this->grammar.ast_terms[at];
                    out << "            { .kind = langmaker::semantics::AstTerm::" << this->ast_term_kind(term.kind) << ", .key = " << quoted(term.key) << " },\n";
                }
                if (term_count == 0) out << "            { .kind = langmaker::semantics::AstTerm::SELF },\n";
                out << "        };\n\n";

                out << "        const langmaker::semantics::AstCondition AST_CONDITIONS[" << (condition_count == 0 ? 1 : condition_count) << "] = {\n";
                for (uint32_t at = 0; at < condition_count; at++) {
                    const AstCondition& condition = this->grammar.conditions[at];
                    out << "            { .kind = langmaker::semantics::AstCondition::" << this->condition_kind(condition.kind);
                    if (condition.kind == AstCondition::TEST) {
                        out << ", .op = langmaker::semantics::AstCondition::" << (condition.op == AstCondition::EQ ? "EQ" : "NEQ");
                        out << ", .right = langmaker::semantics::AstCondition::" << (condition.right == AstCondition::RULE ? "RULE" : condition.right == AstCondition::CST ? "CST" : condition.right == AstCondition::ENUM ? "ENUM" : "TEXT");
                        out << ", .value = " << quoted(condition.value);
                    }
                    if (condition.kind == AstCondition::TEST || condition.kind == AstCondition::EXISTS) {
                        out << ", .from = " << condition.from << ", .to = " << condition.to;
                    }
                    out << " },\n";
                }
                if (condition_count == 0) out << "            { .kind = langmaker::semantics::AstCondition::TEST },\n";
                out << "        };\n\n";

                out << "        /** What a path of an ast expression read: a node of the ast, or a\n";
                out << "            text a prop of one holds. */\n";
                out << "        struct AstValue {\n";
                out << "            const Node* node = nullptr;\n";
                out << "            std::string text = {};\n";
                out << "            bool is_text = false;\n";
                out << "        };\n\n";

                out << "        /** The text of a value a prop holds, without the spaces around it. */\n";
                out << "        std::string ast_trimmed(const std::string& text) {\n";
                out << "            const size_t from = text.find_first_not_of(\" \\t\\r\\n\");\n";
                out << "            if (from == std::string::npos) return \"\";\n";
                out << "            const size_t to = text.find_last_not_of(\" \\t\\r\\n\");\n";
                out << "            return text.substr(from, to - from + 1);\n";
                out << "        }\n\n";

                out << "        /** What a term of an ast path reads, out of what the term before it read. */\n";
                out << "        void ast_step(const langmaker::semantics::AstTerm& term, const AstValue& from, std::vector<AstValue>& out, const std::string& input) {\n";
                out << "            switch (term.kind) {\n";
                out << "                case langmaker::semantics::AstTerm::PARENT:\n";
                out << "                    if (from.node != nullptr && from.node->parent != nullptr) out.push_back({ .node = static_cast<const Node*>(from.node->parent) });\n";
                out << "                    return;\n";
                out << "                case langmaker::semantics::AstTerm::ANCESTOR:\n";
                out << "                    for (const langmaker::AST::node_t* at = from.node == nullptr ? nullptr : from.node->parent; at != nullptr; at = at->parent) {\n";
                out << "                        out.push_back({ .node = static_cast<const Node*>(at) });\n";
                out << "                    }\n";
                out << "                    return;\n";
                out << "                case langmaker::semantics::AstTerm::SELF: out.push_back(from); return;\n";
                out << "                case langmaker::semantics::AstTerm::PROP: {\n";
                out << "                    if (from.node == nullptr || from.is_text) return;\n";
                out << "                    if (const Node* node = from.node->ast_prop(term.key)) { out.push_back({ .node = node }); return; }\n";
                out << "                    std::string text = {};\n";
                out << "                    if (from.node->ast_text(term.key, input, text)) out.push_back({ .text = std::move(text), .is_text = true });\n";
                out << "                    return;\n";
                out << "                }\n";
                out << "            }\n";
                out << "        }\n\n";

                out << "        /** Whether a comparison holds for one value a path read. */\n";
                out << "        bool ast_holds(const langmaker::semantics::AstCondition& condition, const AstValue& value, const std::string& input, const std::string& cst) {\n";
                out << "            if (condition.right == langmaker::semantics::AstCondition::RULE) {\n";
                out << "                if (value.node == nullptr) return false;\n";
                out << "                return std::string(value.node->kind_str()) == condition.value;\n";
                out << "            }\n";
                out << "            if (condition.right == langmaker::semantics::AstCondition::ENUM) {\n";
                out << "                return value.is_text && ast_trimmed(value.text) == condition.value;\n";
                out << "            }\n";
                out << "            const std::string text = value.is_text ? value.text : value.node == nullptr ? std::string() : value.node->text(input);\n";
                out << "            return ast_trimmed(text) == (condition.right == langmaker::semantics::AstCondition::CST ? ast_trimmed(cst) : condition.value);\n";
                out << "        }\n\n";

                out << "        /** Whether one comparison of an ast expression holds for what its path read. */\n";
                out << "        bool ast_test(const langmaker::semantics::AstCondition& condition, const Node* caller, const std::string& input, const std::vector<std::string>* cst_values, size_t& cst_at) {\n";
                out << "            std::vector<AstValue> path = {};\n";
                out << "            if (caller != nullptr) path.push_back({ .node = caller });\n";
                out << "            for (uint32_t at = condition.from; at < condition.to && !path.empty(); at++) {\n";
                out << "                std::vector<AstValue> next = {};\n";
                out << "                for (const auto& it : path) ast_step(AST_TERMS[at], it, next, input);\n";
                out << "                path.swap(next);\n";
                out << "            }\n";
                out << "            if (condition.kind == langmaker::semantics::AstCondition::EXISTS) return !path.empty();\n";
                out << "            std::string cst = {};\n";
                out << "            if (condition.right == langmaker::semantics::AstCondition::CST) {\n";
                out << "                if (cst_values != nullptr && cst_at < cst_values->size()) cst = (*cst_values)[cst_at];\n";
                out << "                cst_at++;\n";
                out << "            }\n";
                out << "            for (const auto& it : path) {\n";
                out << "                if (ast_holds(condition, it, input, cst)) return condition.op == langmaker::semantics::AstCondition::EQ;\n";
                out << "            }\n";
                out << "            return condition.op == langmaker::semantics::AstCondition::NEQ;\n";
                out << "        }\n\n";

                out << "        /** Whether the ast expression of a case holds for the node which called it. */\n";
                out << "        bool ast_expression(const uint32_t from, const uint32_t to, const Node* caller, const std::string& input, const std::vector<std::string>* cst_values = nullptr) {\n";
                out << "            std::vector<bool> held = {};\n";
                out << "            size_t cst_at = 0;\n";
                out << "            for (uint32_t at = from; at < to; at++) {\n";
                out << "                const langmaker::semantics::AstCondition& condition = AST_CONDITIONS[at];\n";
                out << "                if (condition.kind == langmaker::semantics::AstCondition::TEST || condition.kind == langmaker::semantics::AstCondition::EXISTS) { held.push_back(ast_test(condition, caller, input, cst_values, cst_at)); continue; }\n";
                out << "                if (held.size() < 2) return false;\n";
                out << "                const bool right = held.back(); held.pop_back();\n";
                out << "                const bool left = held.back(); held.pop_back();\n";
                out << "                held.push_back(condition.kind == langmaker::semantics::AstCondition::AND ? left && right : left || right);\n";
                out << "            }\n";
                out << "            return !held.empty() && held.back();\n";
                out << "        }\n\n";
            }

            /** The name a term of an ast path is written with, as the code of it. */
            static const char* ast_term_kind(const AstTerm::Kind kind) {
                switch (kind) {
                    case AstTerm::PARENT: return "PARENT";
                    case AstTerm::ANCESTOR: return "ANCESTOR";
                    case AstTerm::SELF: return "SELF";
                    case AstTerm::PROP: return "PROP";
                }
                return "SELF";
            }

            /** The name a condition of an ast expression is written with, as the code of it. */
            static const char* condition_kind(const AstCondition::Kind kind) {
                switch (kind) {
                    case AstCondition::TEST: return "TEST";
                    case AstCondition::EXISTS: return "EXISTS";
                    case AstCondition::AND: return "AND";
                    case AstCondition::OR: return "OR";
                }
                return "TEST";
            }

            /** Whether a selector holds more than one alternative, which a term separates. */
            bool alternatives(const uint32_t from, const uint32_t to) const {
                for (uint32_t at = from; at < to; at++) {
                    if (this->grammar.terms[at].kind == Term::ALTERNATIVE) return true;
                }
                return false;
            }

            /** The nodes a selector reads, from the node a rule was given, or from the one the
                case of a ruleset read before it: the first alternative which reads something is
                the one the prop it fills is filled with, unless `all` is read, which a list or a
                map is filled with. */
            void selector(
                const uint32_t from,
                const uint32_t to,
                const std::string& indent,
                const std::string& into,
                const std::string& start = "&cst",
                const bool all = false
            ) {
                if (!this->alternatives(from, to)) {
                    this->steps(from, to, indent, into, start);
                    return;
                }

                out << indent << "Nodes " << into << " = {};\n";

                uint32_t at = from;
                while (true) {
                    // the alternative which starts at `at` ends at the term which separates
                    // it from the next one, or at the last term of the selector
                    uint32_t end = at;
                    while (end < to && this->grammar.terms[end].kind != Term::ALTERNATIVE) end++;

                    if (all) {
                        // every alternative is read, and what it reads is held by the prop
                        out << indent << "{\n";
                        this->steps(at, end, indent + "    ", "next", start);
                        out << indent << "    " << into << ".insert(" << into << ".end(), next.begin(), next.end());\n";
                        out << indent << "}\n";
                    }
                    else {
                        out << indent << "if (" << into << ".empty()) {\n";
                        this->steps(at, end, indent + "    ", "next", start);
                        out << indent << "    " << into << " = std::move(next);\n";
                        out << indent << "}\n";
                    }

                    if (end >= to) break;
                    at = end + 1;
                }

                // each alternative reads the nodes of the rule it names wherever they are, so
                // the ones a list holds are put back in the order of the cst
                if (all) out << indent << into << " = by_position(std::move(" << into << "));\n";
            }

            /** The nodes the terms of one alternative of a selector read. */
            void steps(const uint32_t from, const uint32_t to, const std::string& indent, const std::string& into, const std::string& start = "&cst") {
                out << indent << "Nodes " << into << " = { " << start << " };\n";
                for (uint32_t at = from; at < to; at++) {
                    const Term& term = this->grammar.terms[at];
                    // `$` reads the node it is read from, which the nodes it walks already are
                    if (term.kind == Term::SELF) continue;
                    if (term.kind == Term::PARENT) {
                        out << indent << into << " = by_parent(" << into << ");\n";
                    }
                    else if (term.kind == Term::INDEX) {
                        out << indent << into << " = by_index(" << into << ", " << (uint32_t) term.index << ");\n";
                    }
                    else if (term.group) {
                        out << indent << into << " = by_group(" << into << ", " << quoted(term.rule) << ", " << (uint32_t) term.index << ");\n";
                    }
                    else {
                        out << indent << into << " = by_rule(" << into << ", " << quoted(term.rule) << ", " << (uint32_t) term.index << ");\n";
                    }
                }
            }

            /** The nodes a shaper reads, in the order it writes them. */
            void shaper(const uint32_t from, const uint32_t to, const std::string& indent, const std::string& into, const bool all = false) {
                out << indent << "Nodes " << into << " = {};\n";
                for (uint32_t at = from; at < to; at++) {
                    const Shape& shape = this->grammar.shapes[at];
                    if (shape.nested) {
                        out << indent << "{\n";
                        this->shaper(shape.from, shape.to, indent + "    ", "one", all);
                        out << indent << "    " << into << ".insert(" << into << ".end(), one.begin(), one.end());\n";
                        out << indent << "}\n";
                        continue;
                    }
                    out << indent << "{\n";
                    this->selector(shape.from, shape.to, indent + "    ", "one", "&cst", all);
                    out << indent << "    " << into << ".insert(" << into << ".end(), one.begin(), one.end());\n";
                    out << indent << "}\n";
                }
            }

            /** The key of a map entry, as the selector of the prop reads it of a node. */
            void map_key(const Prop& prop, const std::string& indent, const std::string& start) {
                // a map without a key selector holds its entries under the empty key, as the
                // parser of the tables reads it
                if (prop.key_to <= prop.key_from) {
                    out << indent << "Nodes key = {};\n";
                    return;
                }
                this->selector(prop.key_from, prop.key_to, indent, "key", start);
            }

            /** The cst values of the cst selectors on the right of an expression, read from START. */
            std::string cst_values(const uint32_t expr_from, const uint32_t expr_to, const std::string& indent, const std::string& start) {
                const std::string into = "cst_values_" + std::to_string(expr_from);
                out << indent << "std::vector<std::string> " << into << " = {};\n";
                for (uint32_t at = expr_from; at < expr_to; at++) {
                    const AstCondition& condition = this->grammar.conditions[at];
                    if (condition.kind != AstCondition::TEST || condition.right != AstCondition::CST) continue;
                    const std::string right = "cst_right_" + std::to_string(at);
                    this->selector(condition.cst_from, condition.cst_to, indent, right, start);
                    out << indent << "if (!" << right << ".empty()) { const auto* node = " << right << ".front(); " << into
                        << ".push_back(input.substr(node->start, node->end - node->start)); }\n";
                    out << indent << "else " << into << ".push_back(std::string());\n";
                }
                return into;
            }

            /** What one transform of a prop reads, held in the member of the node. */
            void fill_prop(const std::string& rule, const Prop& prop, const Transform& transform, const std::string& indent, const char* filled) {
                const std::string into = std::string("out->") + prop.key;
                const bool single = prop.cardinality == Prop::SINGLE;

                if (transform.kind == Transform::EXISTS) {
                    this->selector(transform.from, transform.to, indent, "found");
                    out << indent << into << " = as_flag(!found.empty());\n";
                    out << indent << filled << " = true;\n";
                    return;
                }

                // an enum names the first branch of its shaper which reads something
                if (transform.kind == Transform::ENUM) {
                    for (uint32_t branch = transform.from; branch < transform.to; branch++) {
                        const Shape& shape = this->grammar.shapes[branch];
                        if (shape.nested) continue;
                        out << indent << "if (!" << filled << ") {\n";
                        this->selector(shape.from, shape.to, indent + "    ", "found");
                        out << indent << "    if (!found.empty()) {\n";
                        out << indent << "        " << into << " = " << rule << "::" << this->enum_type_of(prop) << "::" << enumerator(shape.key) << ";\n";
                        out << indent << "        " << filled << " = true;\n";
                        out << indent << "    }\n";
                        out << indent << "}\n";
                    }
                    return;
                }

                // a list or a map reads every alternative of the selector of a prop, and a
                // prop of one node the first one which reads something
                if (transform.nested) this->shaper(transform.from, transform.to, indent, "found", !single);
                else this->selector(transform.from, transform.to, indent, "found", "&cst", !single);

                // a node of the ast is built out of the node of the cst it reads
                if (transform.kind == Transform::RULE) {
                    const std::string builder = std::string("build_") + this->grammar.names[transform.name_from];
                    // a ruleset builds the case of a node, which is a variant of the rules of
                    // it, and a rule builds the node of it, which is a pointer
                    const bool variant = this->ruleset_of(transform) != nullptr;
                    const std::string type = this->built(transform);
                    out << indent << "for (const auto* one : found) {\n";
                    if (single) out << indent << "    if (" << filled << ") break;\n";
                    out << indent << "    " << (variant ? type : type + "*") << " node = " << builder << "(*one, input, out);\n";
                    out << indent << "    if (" << (variant ? type + "_node(node)" : "node") << " == nullptr) continue;\n";
                    if (single) out << indent << "    " << into << " = node;\n";
                    else if (prop.cardinality == Prop::LIST) out << indent << "    " << into << ".push_back(node);\n";
                    else {
                        out << indent << "    {\n";
                        this->map_key(prop, indent + "        ", "one");
                        out << indent << "        " << into << "[key_of(key, input)] = node;\n";
                        out << indent << "    }\n";
                    }
                    out << indent << "    " << filled << " = true;\n";
                    out << indent << "}\n";
                    return;
                }

                // a reference keeps the cst values its expression reads of the node it names
                if (transform.kind == Transform::REF) {
                    const std::string path = quoted(this->path_of(transform).c_str());
                    if (single) {
                        out << indent << "if (!found.empty()) {\n";
                        out << indent << "    " << into << " = as_ref(" << path << ", *found.front());\n";
                        const std::string cst = this->cst_values(transform.expr_from, transform.expr_to, indent + "    ", "found.front()");
                        out << indent << "    " << into << ".cst = std::move(" << cst << ");\n";
                        out << indent << "    " << filled << " = true;\n";
                        out << indent << "}\n";
                    }
                    else {
                        out << indent << "for (const auto* one : found) {\n";
                        out << indent << "    langmaker::AST::Data value = as_ref(" << path << ", *one);\n";
                        const std::string cst = this->cst_values(transform.expr_from, transform.expr_to, indent + "    ", "one");
                        out << indent << "    value.cst = std::move(" << cst << ");\n";
                        if (prop.cardinality == Prop::LIST) out << indent << "    " << into << ".push_back(std::move(value));\n";
                        else {
                            out << indent << "    {\n";
                            this->map_key(prop, indent + "        ", "one");
                            out << indent << "        " << into << "[key_of(key, input)] = std::move(value);\n";
                            out << indent << "    }\n";
                        }
                        out << indent << "    " << filled << " = true;\n";
                        out << indent << "}\n";
                    }
                    return;
                }

                const std::string value = this->value_of(transform, "*one");
                const std::string front = this->value_of(transform, "*found.front()");

                if (single) {
                    out << indent << "if (!found.empty()) {\n";
                    out << indent << "    " << into << " = " << front << ";\n";
                    out << indent << "    " << filled << " = true;\n";
                    out << indent << "}\n";
                    return;
                }

                out << indent << "for (const auto* one : found) {\n";
                if (prop.cardinality == Prop::LIST) out << indent << "    " << into << ".push_back(" << value << ");\n";
                else {
                    out << indent << "    {\n";
                    this->map_key(prop, indent + "        ", "one");
                    out << indent << "        " << into << "[key_of(key, input)] = " << value << ";\n";
                    out << indent << "    }\n";
                }
                out << indent << "    " << filled << " = true;\n";
                out << indent << "}\n";
            }

            /** The code which fills the node of a rule, from the cst node it was given. */
            void builder(const Rule& rule) {
                const std::string indent = "            ";

                out << "        " << rule.name << "* build_" << rule.name << "(const langmaker::CST::Node& cst, const std::string& input, Node* parent) {\n";
                out << indent << rule.name << "* out = new " << rule.name << "();\n";
                out << indent << "out->start = cst.start;\n";
                out << indent << "out->end = cst.end;\n";
                // a node is linked to the one which built it before its props are filled, so an
                // ast expression of a semantic ruleset reads the nodes above the one it builds
                out << indent << "out->parent = parent;\n\n";

                for (const uint32_t at : this->props_of(rule)) {
                    const Prop& prop = this->grammar.props[at];

                    out << indent << "// " << rule.name << '.' << prop.key << "\n";
                    out << indent << "{\n";
                    out << indent << "    bool filled = false;\n";

                    // the first transform of a prop which reads something fills it, and the
                    // ones after it are read only when it read nothing
                    const uint32_t count = prop.to - prop.from;
                    for (uint32_t one = 0; one < count; one++) {
                        const Transform& transform = this->grammar.transforms[prop.from + one];
                        if (count == 1) {
                            this->fill_prop(rule.name, prop, transform, indent + "    ", "filled");
                            continue;
                        }
                        out << indent << "    if (!filled) {\n";
                        this->fill_prop(rule.name, prop, transform, indent + "        ", "filled");
                        out << indent << "    }\n";
                    }

                    if (!prop.optional) {
                        out << indent << "    if (!filled) out->errors.push_back({ .code = langmaker::err::AST::MISSING_PROP, .refs = { "
                            << quoted(rule.name) << ", " << quoted(prop.key) << " }"
                            << ", .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });\n";
                    }
                    out << indent << "}\n\n";
                }

                out << indent << "return out;\n";
                out << "        }\n\n";
            }

            /** Whether a case of a ruleset names a ruleset, which builds the case of it. */
            bool case_ruleset(const Case& item) const {
                return this->grammar.find_ruleset(item.name) != nullptr;
            }

            /** The type a case of a ruleset builds: the rule of it, or the ruleset of it. */
            std::string case_type(const Case& item) const {
                if (this->case_ruleset(item)) return item.name;
                return std::string(item.name) + "*";
            }

            /**
                The code which builds the case of a ruleset a cst node is a case of: a rule of
                the ruleset builds the node of it, which the variant of the ruleset holds, and
                a case which names another ruleset builds the case of that one.
            */
            void case_return(const std::string& indent, const Case& item) {
                const std::string type = this->case_type(item);
                out << indent << type << " node = build_" << item.name << "(*one, input, parent);\n";
                if (this->case_ruleset(item)) {
                    out << indent << "if (" << type << "_node(node) != nullptr) return ruleset_as<" << this->ruleset_here << ">(node);\n";
                }
                else {
                    out << indent << "if (node != nullptr) return node;\n";
                }
            }

            void builder(const Ruleset& ruleset) {
                const std::string indent = "            ";
                this->ruleset_here = ruleset.name;

                out << "        " << ruleset.name << " build_" << ruleset.name << "(const langmaker::CST::Node& cst, const std::string& input, Node* parent) {\n";

                for (uint32_t at = ruleset.from; at < ruleset.to; at++) {
                    const Case& item = this->grammar.cases[at];

                    out << indent << "// " << ruleset.name << " -> " << item.name << "\n";
                    out << indent << "{\n";

                    // the case reads the node itself, or the nodes a selector reads of it
                    const bool mapped = item.cst_to > item.cst_from;
                    const bool read = item.to > item.from;

                    // a semantic ruleset picks the case of a node by the ast of it: the case
                    // is read when the ast expression of it holds, and the node it builds is
                    // handed the node which called the ruleset, as the one which called it is
                    if (ruleset.semantic) {
                        if (mapped) {
                            this->selector(item.cst_from, item.cst_to, indent + "    ", "mapped");
                            out << indent << "    for (const auto* one : mapped) {\n";
                            const std::string cst = this->cst_values(item.expr_from, item.expr_to, indent + "        ", "one");
                            out << indent << "        if (!ast_expression(" << item.expr_from << ", " << item.expr_to << ", parent, input, &" << cst << ")) continue;\n";
                            this->case_return(indent + "        ", item);
                            out << indent << "    }\n";
                        }
                        else {
                            const std::string cst = this->cst_values(item.expr_from, item.expr_to, indent + "    ", "&cst");
                            out << indent << "    if (ast_expression(" << item.expr_from << ", " << item.expr_to << ", parent, input, &" << cst << ")) {\n";
                            out << indent << "        const langmaker::CST::Node* one = &cst;\n";
                            this->case_return(indent + "        ", item);
                            out << indent << "    }\n";
                        }
                        out << indent << "}\n\n";
                        continue;
                    }

                    if (mapped) {
                        this->selector(item.cst_from, item.cst_to, indent + "    ", "mapped");
                        out << indent << "    for (const auto* from : mapped) {\n";
                        out << indent << "        const langmaker::CST::Node& cst_of_case = *from;\n";
                    }
                    else {
                        out << indent << "    {\n";
                        out << indent << "        const langmaker::CST::Node& cst_of_case = cst;\n";
                    }

                    if (read) {
                        out << indent << "        {\n";
                        this->selector(item.from, item.to, indent + "            ", "read", mapped ? "&cst_of_case" : "&cst");
                        out << indent << "            for (const auto* target : read) {\n";
                        out << indent << "                const langmaker::CST::Node* one = target;\n";
                        this->case_return(indent + "                ", item);
                        out << indent << "            }\n";
                        out << indent << "        }\n";
                    }
                    else {
                        out << indent << "        const langmaker::CST::Node* one = &cst_of_case;\n";
                        this->case_return(indent + "        ", item);
                    }

                    if (mapped) out << indent << "    }\n";
                    else out << indent << "    }\n";
                    out << indent << "}\n\n";
                }

                // a ruleset which read no case of it holds none, which is the first case of it
                // with no node, the variant of it being non empty
                out << indent << "return " << ruleset.name << "();\n";
                out << "        }\n\n";
            }

            /** The builders of every rule, and of every ruleset of the schema. */
            void builders() {
                for (uint32_t at = 0; at < this->grammar.rule_count; at++) this->builder(this->grammar.rules[at]);
                for (uint32_t at = 0; at < this->grammar.ruleset_count; at++) this->builder(this->grammar.rulesets[at]);
            }

            void close() {
                out << "    }\n\n";
            }
        };
    }

    namespace bundler {
        struct res_t {
            const bool ok;
            const std::string parser = "";
            const std::vector<err::Bundle::Error> errors;
        };
    }

    /** The parser of a gsf, as the code of one: the ast of it, and what fills it. */
    inline const bundler::res_t write_semantics_parser(const char* name, const Grammar& grammar) {
        // a document is built from the root rule of a gsf, so a gsf without one has no parser
        if (grammar.root == nullptr) {
            return {
                .ok = false,
                .errors = { { .code = err::Bundle::NO_ROOT_RULE } }
            };
        }

        Writer writer(grammar);
        writer.base();
        if (writer.has_expressions()) {
            writer.out << "    namespace {\n\n";
            writer.expressions();
            writer.out << "    }\n\n";
        }
        writer.forwards();
        writer.rulesets();
        writer.rules();
        writer.ruleset_nodes();
        writer.bodies();
        writer.destroyers();
        writer.helpers();
        writer.builders();
        writer.close();

        std::ostringstream body;
        body << "// The ast of a document, written by langmaker: do not edit.\n\n";
        body << "#include <algorithm>\n";
        body << "#include <optional>\n";
        body << "#include <unordered_map>\n";
        body << "#include <variant>\n";
        body << "#include \"langmaker.h\"\n\n";
        body << "using namespace langmaker;\n\n";
        body << "namespace " << name << " {\n\n";
        body << writer.out.str();
        body << "    /** The ast of a document, built out of the cst of it. */\n";
        body << "    inline " << grammar.root->name << "* build(const langmaker::CST::Node& cst, const std::string& input = \"\") {\n";
        body << "        return build_" << grammar.root->name << "(cst, input);\n";
        body << "    }\n";
        body << "}\n";

        return { .ok = true, .parser = body.str(), .errors = {} };
    }
}
