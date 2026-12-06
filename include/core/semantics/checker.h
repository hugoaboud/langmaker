#pragma once

#include "tree.h"

#include "schema.h"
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

        /** A reference of the ast: the text it is written with, and the path of what it names. */
        struct Reference {
            /** The rule of the node it names. */
            std::string kind = {};
            /** The prop of that rule its name is read of, when the gsf names one. */
            std::string key = {};
            /** The text it is written with. */
            std::string name = {};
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
            The references of the ast which name no node of it: a name which is written, and
            never declared, which is what the semantics of a language cannot read. A reference
            is resolved by a node of the rule it names which holds the text of it in the prop
            of the path, or, when the path names no prop, in a prop a node is named by.
        */
        void unresolved_references() {
            for (const auto& one : this->references) {
                if (this->resolved(one)) continue;

                this->errors.push_back({
                    .code = err::AST::UNRESOLVED_REF,
                    .refs = { one.name, one.key.empty() ? one.kind : one.kind + "." + one.key },
                    .start = one.start,
                    .end = one.end
                });
            }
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
        void reference(const AST::Data& data) {
            const std::string path = data.path();
            const size_t dot = path.find('.');

            this->references.push_back({
                .kind = dot == std::string::npos ? path : path.substr(0, dot),
                .key = dot == std::string::npos ? std::string() : path.substr(dot + 1),
                .name = trimmed(this->text_of(data.start, data.end)),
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

        /** Whether a reference names a node of the ast. */
        bool resolved(const Reference& reference) const {
            const auto kind = this->names.find(reference.kind);
            if (kind == this->names.end()) return false;

            // the path of a reference names the prop of a node its name is read of
            if (!reference.key.empty()) {
                const auto prop = kind->second.find(reference.key);
                return prop != kind->second.end() && prop->second.count(reference.name) > 0;
            }

            // a path of one name names a node by what a reader of a tree knows it as: a prop
            // it is named by, or its own text
            for (const char* key : { "", "name", "key", "id" }) {
                const auto prop = kind->second.find(key);
                if (prop != kind->second.end() && prop->second.count(reference.name) > 0) return true;
            }
            return false;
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
                    for (const auto& it : prop.value.vector) {
                        // a list of values holds a node for each of them, its value inside
                        if (nodes) this->visit(it, grammar);
                        else this->visit_value(kind, key, it);
                    }
                    return;

                case AST::Prop::MAP:
                    for (const auto& it : prop.value.map) {
                        if (nodes) this->visit(it.second, grammar);
                        else this->visit_value(kind, key, it.second);
                    }
                    return;
            }
        }

        /** What a value a prop of a node holds says of it. */
        void value_of(const char* kind, const char* key, const AST::Data& data) {
            // a reference says what it names, and a text says a name of the node it is held by
            if (data.kind == AST::Data::REF) {
                this->reference(data);
                return;
            }
            if (data.kind != AST::Data::STRING) return;

            this->named(kind, key, this->text_of(data.start, data.end));
        }

        /** The value a list of values holds, which is kept in a node of its own. */
        void visit_value(const char* kind, const char* key, const AST::Node& node) {
            const auto found = node.props.find(key);
            if (found != node.props.end() && found->second.kind == AST::Prop::DATA) this->value_of(kind, key, found->second.value.data);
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
