#pragma once

#include "tree.h"

#include "schema.h"
#include "parser.h"
#ifdef RUNTIME_MODE
    #include "core/syntax/tree.h"
#endif

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

/*
    Semantics : Checks

    A check reads what the semantics of a language cannot say of a document: a reference to a
    node no rule of the ast built, which is a name written and never declared. Every check is a
    method of its own, and they are read once an ast is built, when every node which could be
    named by a reference of it is in it.

    What the checks read of an ast is what a traversal of it says: the texts the nodes of it
    hold, and the references of it. A node of an ast which was read at run time is walked by
    the core, and a node of a generated ast walks itself, as the parser of its language was
    written to: a language adds no check, and both say the same of a document.
*/

namespace langmaker::semantics {

    /** What checking an ast says of it: whether every check held, and what they found. */
    struct Checked {
        bool ok = true;
        std::vector<err::AST::Error> errors = {};
    };

    /** The checks of an ast, and what a traversal of it says to them. */
    struct Checker {

        /** The text of the document the ast was read from, which the values of it are read of. */
        const std::string& input;

        /** The texts the nodes of the ast hold, by the rule they are of, and by the prop of it
            they hold them in: a reference to a node of a rule is resolved against them. A node
            says its own text with no prop, which is the key of nothing. */
        std::map<std::string, std::map<std::string, std::set<std::string>>> names = {};

        /** A reference of the ast: the text it is written with, and the expression it names. */
        struct Reference {
            /** The ast expression it is resolved by. */
            std::string expression = {};
            /** The text it is written with. */
            std::string name = {};
            /** Whether the expression read a node of the ast. */
            bool resolved = false;
            uint32_t start = 0;
            uint32_t end = 0;
        };

        /** The references of the ast, which the checks below read. */
        std::vector<Reference> references = {};

        /** What the checks of the ast found, which a reader of it is told. */
        std::vector<err::AST::Error> errors = {};

        Checker(const std::string& input): input(input) {}

        // The checks, one method to each of them

        /**
            The references of the ast whose expression reads no node: a name which is written,
            and never declared, which is what the semantics of a language cannot read.
        */
        void unresolved_references() {
            for (const auto& one : this->references) {
                if (one.resolved || this->legacy_resolved(one.expression, one.name)) continue;

                this->errors.push_back({
                    .code = err::AST::UNRESOLVED_REF,
                    .refs = { one.name, one.expression },
                    .start = one.start,
                    .end = one.end
                });
            }
        }

        /** Whether a reference written as the path of a rule and a prop, as they were before
            ast expressions, names a node: a path of names which is no expression is read so.

            The kind the path is written with is the kind the reference was written for, and a
            name which is no name of a node of that kind is one of another kind of the same ast:
            a case of a ruleset names a rule or a ruleset, so a reference written for one of them
            names either. */
        bool legacy_resolved(const std::string& expression, const std::string& name) const {
            if (expression.empty() || expression.find_first_of(" \t\r\n()=!*^$'\"") != std::string::npos) return false;
            const size_t dot = expression.find('.');
            const std::string kind = dot == std::string::npos ? expression : expression.substr(0, dot);
            const std::string key = dot == std::string::npos ? std::string() : expression.substr(dot + 1);
            if (key.empty()) return false;

            if (this->declares(kind, key, name)) return true;
            for (const auto& one : this->names) {
                if (one.first == kind) continue;
                const auto prop = one.second.find(key);
                if (prop != one.second.end() && prop->second.count(name) > 0) return true;
            }
            return false;
        }

        /** Whether a node of a kind of the ast holds a name in a prop of it. */
        bool declares(const std::string& kind, const std::string& key, const std::string& name) const {
            const auto found = this->names.find(kind);
            if (found == this->names.end()) return false;

            const auto prop = found->second.find(key);
            return prop != found->second.end() && prop->second.count(name) > 0;
        }

        // What a traversal of an ast says to the checks

        /** A text a node of the ast holds, which a reference to a node of its rule resolves to. */
        void named(const char* kind, const char* key, const std::string& text) {
            const std::string name = trimmed(text);
            if (name.empty()) return;

            this->names[kind == nullptr ? "" : kind][key == nullptr ? "" : key].insert(name);
        }

        /** The text of the document a node, or a value of one, holds. */
        std::string text_of(const uint32_t start, const uint32_t end) const {
            if (end <= start || end > this->input.size()) return "";
            return this->input.substr(start, end - start);
        }

        /** A reference of the ast, which is the value a `ref<>` transform read. */
        void reference(const AST::Data& data, const bool resolved) {
            this->references.push_back({
                .expression = data.path(),
                .name = trimmed(this->text_of(data.start, data.end)),
                .resolved = resolved,
                .start = data.start,
                .end = data.end
            });
        }

        /** The checks of an ast which a generated parser built, which walks itself. */
        template <typename Ast>
        Checked check(const Ast& ast) {
            this->reset();
            ast.check(*this);
            return this->checked();
        }

        /** The checks of what a traversal said of an ast, which is read once it is walked. */
        Checked checked() {
            this->unresolved_references();
            return { .ok = this->errors.empty(), .errors = this->errors };
        }

        /** An ast is checked once: what a traversal before it said is forgotten. */
        void reset() {
            this->names.clear();
            this->references.clear();
            this->errors.clear();
        }

#ifdef RUNTIME_MODE
        // The walk of an ast which was read at run time: a node says the rule it is of by the
        // index of it, so the tables of the grammar are what says what it holds

        /** The checks of an ast which was read at run time, with the tables it was read with. */
        Checked check(const AST::Node& ast, const Grammar& grammar) {
            this->reset();
            this->visit(ast, grammar);
            return this->checked();
        }

        /** What every node of an ast says of itself, and where it holds the values it holds. */
        void visit(const AST::Node& node, const Grammar& grammar) {
            const Rule& rule = grammar.rules[node.kind];
            this->named(rule.name, "", this->text_of(node.start, node.end));

            for (uint32_t at = rule.from; at < rule.to; at++) {
                const Prop& prop = grammar.props[at];
                const auto found = node.props.find(prop.key);
                if (found == node.props.end()) continue;

                // a prop holds the nodes a transform of it built, or the values it read
                const Transform* transform = prop.to > prop.from ? &grammar.transforms[prop.from] : nullptr;
                if (transform != nullptr && transform->kind == Transform::REF) {
                    this->references_prop(prop.key, found->second, *transform, node, grammar);
                    continue;
                }
                const bool nodes = transform != nullptr && transform->kind == Transform::RULE;
                this->visit_prop(rule.name, prop.key, found->second, nodes, grammar);
            }
        }

        /** What a prop of a node holds: the nodes of it, or the values of it. */
        void visit_prop(const char* kind, const char* key, const AST::Prop& prop, const bool nodes, const Grammar& grammar) {
            switch (prop.kind) {
                case AST::Prop::DATA:
                    this->value_of(kind, key, prop.value.data);
                    return;

                case AST::Prop::NODE:
                    if (prop.value.node != nullptr) this->visit(*prop.value.node, grammar);
                    return;

                case AST::Prop::VECTOR:
                    // a list of nodes holds a node for each of them
                    if (nodes) for (const auto& it : prop.value.vector) this->visit(it, grammar);
                    return;

                case AST::Prop::MAP:
                    if (nodes) for (const auto& it : prop.value.map) this->visit(it.second, grammar);
                    return;

                case AST::Prop::VALUES:
                    for (const auto& it : prop.value.values) this->value_of(kind, key, it);
                    return;

                case AST::Prop::DATA_MAP:
                    for (const auto& it : prop.value.data_map) this->value_of(kind, key, it.second);
                    return;
            }
        }

        /** The references a prop of a node holds, which the ast expression of them resolved. */
        void references_prop(const char* key, const AST::Prop& prop, const Transform& transform, const AST::Node& owner, const Grammar& grammar) {
            if (prop.kind == AST::Prop::DATA) {
                this->reference_prop(prop.value.data, transform, owner, grammar);
                return;
            }

            if (prop.kind == AST::Prop::NODE) {
                if (prop.value.node != nullptr) this->references_prop(key, prop.value.node->props.at(key), transform, owner, grammar);
                return;
            }

            if (prop.kind == AST::Prop::VECTOR) {
                for (const auto& it : prop.value.vector) {
                    const auto found = it.props.find(key);
                    if (found != it.props.end()) this->references_prop(key, found->second, transform, owner, grammar);
                }
                return;
            }

            if (prop.kind == AST::Prop::MAP) {
                for (const auto& it : prop.value.map) {
                    const auto found = it.second.props.find(key);
                    if (found != it.second.props.end()) this->references_prop(key, found->second, transform, owner, grammar);
                }
                return;
            }

            if (prop.kind == AST::Prop::VALUES) {
                for (const auto& it : prop.value.values) this->reference_prop(it, transform, owner, grammar);
                return;
            }

            if (prop.kind == AST::Prop::DATA_MAP) {
                for (const auto& it : prop.value.data_map) this->reference_prop(it.second, transform, owner, grammar);
            }
        }

        /** One reference value, resolved by its own cst context. */
        void reference_prop(const AST::Data& data, const Transform& transform, const AST::Node& owner, const Grammar& grammar) {
            Parser reader(grammar, this->input);
            const bool resolved = reader.evaluate(transform.expr_from, transform.expr_to, &owner, &data.cst);
            this->reference(data, resolved);
        }

        /** What a value a prop of a node holds says of it. */
        void value_of(const char* kind, const char* key, const AST::Data& data) {
            if (data.kind != AST::Data::STRING) return;

            this->named(kind, key, this->text_of(data.start, data.end));
        }

#endif

        // Helpers

        /** A text without the spaces it begins or ends on, which no name of a node holds. */
        static std::string trimmed(const std::string& text) {
            const size_t from = text.find_first_not_of(" \t\r\n");
            if (from == std::string::npos) return "";
            const size_t to = text.find_last_not_of(" \t\r\n");
            return text.substr(from, to - from + 1);
        }
    };

#ifdef RUNTIME_MODE
    /** The checks of the ast of a document which was read at run time. */
    inline Checked check(const AST::Node& ast, const Grammar& grammar, const std::string& input) {
        Checker checker(input);
        return checker.check(ast, grammar);
    }
#endif

    /** The checks of the ast of a document which a generated parser built. */
    template <typename Ast>
    inline Checked check(const Ast& ast, const std::string& input) {
        Checker checker(input);
        return checker.check(ast);
    }
}
