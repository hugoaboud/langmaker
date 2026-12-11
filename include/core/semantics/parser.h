#pragma once

#include "tree.h"

#include "schema.h"
#ifdef RUNTIME_MODE
    #include "core/syntax/tree.h"
#endif

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

/*
    Semantics : Spider parser

    Builds the ast of a document out of the cst of it, with the tables a gsf was
    compiled into. A prop of a rule is filled by the first transform of it which
    reads something of the cst node the rule was given.
*/

/*
    What a prop of a node holds, and where it was read from. A generated semantics
    embeds these in the rule it was generated for; the parser of a gsf in memory uses
    them as they are.
*/

// The node a rule of the schema builds out of the node of the cst it was given
#define __SEMANTICS_NODE(KIND, START, END) \
    [&] { \
        AST::Node __node; \
        __node.kind = (uint8_t) (KIND); \
        __node.start = (uint32_t) (START); \
        __node.end = (uint32_t) (END); \
        return __node; \
    }()

// A prop holding a value: a text read, a number, a flag, or the name a choice picked
#define __SEMANTICS_DATA(KIND, START, END) \
    [&] { \
        AST::Prop __prop; \
        new (&__prop.value.data) AST::Data(); \
        __prop.kind = AST::Prop::DATA; \
        __prop.value.data.kind = AST::Data::KIND; \
        __prop.value.data.start = (uint32_t) (START); \
        __prop.value.data.end = (uint32_t) (END); \
        return __prop; \
    }()

#define __SEMANTICS_TEXT(START, END) __SEMANTICS_DATA(STRING, START, END)

// A reference says the path of the rule it names, which is the rule and the prop of it a name
// is read of: a check resolves it against the nodes of the ast
#define __SEMANTICS_REF(PATH, START, END) \
    [&] { \
        AST::Prop __prop = __SEMANTICS_DATA(STRING, START, END); \
        __prop.value.data.kind = AST::Data::REF; \
        __prop.value.data.value.string = (PATH); \
        return __prop; \
    }()

#define __SEMANTICS_NUMBER(VALUE, START, END) \
    [&] { \
        AST::Prop __prop = __SEMANTICS_DATA(NUMBER, START, END); \
        __prop.value.data.value.number = (int64_t) (VALUE); \
        return __prop; \
    }()

#define __SEMANTICS_FLAG(VALUE) \
    [&] { \
        AST::Prop __prop = __SEMANTICS_DATA(BOOLEAN, 0, 0); \
        __prop.value.data.value.boolean = (VALUE); \
        return __prop; \
    }()

// A name the gsf interned, such as the branch a choice picked: its text is the name
#define __SEMANTICS_NAME(NAME) \
    [&] { \
        AST::Prop __prop = __SEMANTICS_DATA(STRING, 0, 0); \
        __prop.value.data.value.string = (NAME); \
        return __prop; \
    }()

// A prop holding a node of the schema, which the prop owns
#define __SEMANTICS_NODE_PROP(CHILD) \
    [&] { \
        AST::Prop __prop; \
        new (&__prop.value.node) AST::Node*(new AST::Node(std::move(CHILD))); \
        __prop.kind = AST::Prop::NODE; \
        return __prop; \
    }()

// A prop holding the nodes of a list, or those of a map by their key
#define __SEMANTICS_VECTOR_PROP() \
    [&] { \
        AST::Prop __prop; \
        new (&__prop.value.vector) AST::Prop::Nodes(); \
        __prop.kind = AST::Prop::VECTOR; \
        return __prop; \
    }()

#define __SEMANTICS_MAP_PROP() \
    [&] { \
        AST::Prop __prop; \
        new (&__prop.value.map) AST::Prop::Entries(); \
        __prop.kind = AST::Prop::MAP; \
        return __prop; \
    }()

// A prop holding the values of a list, or those of a map by their key
#define __SEMANTICS_VALUES_PROP() \
    [&] { \
        AST::Prop __prop; \
        new (&__prop.value.values) AST::Prop::Values(); \
        __prop.kind = AST::Prop::VALUES; \
        return __prop; \
    }()

#define __SEMANTICS_DATA_MAP_PROP() \
    [&] { \
        AST::Prop __prop; \
        new (&__prop.value.data_map) AST::Prop::DataEntries(); \
        __prop.kind = AST::Prop::DATA_MAP; \
        return __prop; \
    }()

#ifdef RUNTIME_MODE
// On runtime mode, the parser walks the tables a gsf was compiled into. A generated
// semantics embeds the macros above in the rules it was generated for, and holds its
// own nodes, so it needs no parser of tables.

namespace langmaker::semantics {

    struct res_t {
        const bool ok = false;
        const AST::Node* ast = nullptr;
        const std::vector<err::AST::Error> errors = {};
    };

    /** The parser of a compiled gsf: the spider of a document, from the cst of it. */
    struct Parser {

        const Grammar& grammar;
        const std::string& input;

        Parser(const Grammar& grammar, const std::string& input): grammar(grammar), input(input) {}

        /** What a path of an ast expression read: a node of the ast, or the value a prop holds. */
        struct AstValue {
            const AST::Node* node = nullptr;
            const AST::Data* data = nullptr;
        };

        /**
            The node a rule builds out of the cst node it was given.

            The node which called a rule is the one it is built for: it is set before the props
            of the rule are filled, so the ast expression of a semantic ruleset reads the nodes
            above the one it builds.
        */
        AST::Node build(const Rule& rule, const CST::Node& node, const AST::Node* parent = nullptr) {
            AST::Node out = __SEMANTICS_NODE(rule_index(rule), node.start, node.end);
            out.parent = parent;

            for (uint32_t at = rule.from; at < rule.to; at++) {
                const Prop& prop = grammar.props[at];
                if (fill(prop, node, out)) continue;
                // a prop nothing filled is an error, unless the gsf says it is optional
                if (prop.optional) continue;
                out.errors.push_back({
                    .code = err::AST::MISSING_PROP,
                    .refs = { rule.name, prop.key },
                    .start = node.start,
                    .end = node.start
                });
            }
            return out;
        }

        /** Fills a prop with the first transform of it which reads something. */
        bool fill(const Prop& prop, const CST::Node& node, AST::Node& out) {
            for (uint32_t at = prop.from; at < prop.to; at++) {
                if (apply(prop, grammar.transforms[at], node, out)) return true;
            }
            return false;
        }

        bool apply(const Prop& prop, const Transform& transform, const CST::Node& node, AST::Node& out) {
            switch (transform.kind) {
                case Transform::TEXT_OF:
                case Transform::VALUE_OF:
                case Transform::REF: return read(prop, transform, node, out);
                case Transform::EXISTS: return exists(prop, transform, node, out);
                case Transform::ENUM: return enumerate(prop, transform, node, out);
                case Transform::RULE: return build_prop(prop, transform, node, out);
            }
            return false;
        }

        // Props which hold a value

        /** The text, the value, or the reference of every node a selector reads. */
        bool read(const Prop& prop, const Transform& transform, const CST::Node& node, AST::Node& out) {
            std::vector<const CST::Node*> found;
            select(transform.from, transform.to, node, found, prop.cardinality != Prop::SINGLE);
            if (found.empty()) return false;

            if (prop.cardinality == Prop::SINGLE) {
                out.props[prop.key] = value(transform, *found.front());
                return true;
            }

            // a list or a map of values holds the value read of each of them
            AST::Prop items = prop.cardinality == Prop::LIST ? __SEMANTICS_VALUES_PROP() : __SEMANTICS_DATA_MAP_PROP();

            for (const auto* one : found) {
                AST::Prop item = value(transform, *one);
                if (prop.cardinality == Prop::LIST) items.value.values.push_back(item.value.data);
                else items.value.data_map[key_of(prop, *one)] = item.value.data;
            }

            out.props[prop.key] = std::move(items);
            return true;
        }

        /** What each cst selector on the right of an expression reads, in condition order. */
        std::vector<std::string> cst_values(const uint32_t from, const uint32_t to, const CST::Node& node) {
            std::vector<std::string> out = {};
            for (uint32_t at = from; at < to; at++) {
                const AstCondition& condition = grammar.conditions[at];
                if (condition.kind != AstCondition::TEST || condition.right != AstCondition::CST) continue;
                std::vector<const CST::Node*> found = {};
                select(condition.cst_from, condition.cst_to, node, found);
                out.push_back(found.empty() ? std::string() : found.front()->text(this->input));
            }
            return out;
        }

        /** The value a node holds, read the way the transform reads it. */
        AST::Prop value(const Transform& transform, const CST::Node& node) {
            switch (transform.kind) {
                case Transform::VALUE_OF: return __SEMANTICS_NUMBER(number_of(node), node.start, node.end);
                // the path of a reference is interned by the compiler, so it is held by the
                // tables, which an ast is read as long as: a table written by hand may hold
                // none, and a reference of it names no rule
                case Transform::REF: {
                    const bool named = this->grammar.names != nullptr && transform.name_from < transform.name_to;
                    AST::Prop out = __SEMANTICS_REF(named ? this->grammar.names[transform.name_from] : "", node.start, node.end);
                    out.value.data.cst = this->cst_values(transform.expr_from, transform.expr_to, node);
                    return out;
                }
                default: return __SEMANTICS_TEXT(node.start, node.end);
            }
        }

        /** Whether a selector reads anything at all. */
        bool exists(const Prop& prop, const Transform& transform, const CST::Node& node, AST::Node& out) {
            std::vector<const CST::Node*> found;
            select(transform.from, transform.to, node, found);
            out.props[prop.key] = __SEMANTICS_FLAG(found.size() > 0);
            return true;
        }

        /** The name of the first prop of a shaper which reads something. */
        bool enumerate(const Prop& prop, const Transform& transform, const CST::Node& node, AST::Node& out) {
            std::vector<const CST::Node*> found;

            for (uint32_t at = transform.from; at < transform.to; at++) {
                const Shape& shape = grammar.shapes[at];
                if (shape.nested) continue;
                found.clear();
                select(shape.from, shape.to, node, found);
                if (found.empty()) continue;
                out.props[prop.key] = __SEMANTICS_NAME(shape.key);
                return true;
            }
            return false;
        }

        // Props which hold nodes

        /** The node a rule, or a case of a ruleset, builds out of what a selector reads. */
        bool build_prop(const Prop& prop, const Transform& transform, const CST::Node& node, AST::Node& out) {
            std::vector<const CST::Node*> found;
            const bool all = prop.cardinality != Prop::SINGLE;
            if (transform.nested) shape(transform.from, transform.to, node, found, all);
            else select(transform.from, transform.to, node, found, all);
            if (found.empty()) return false;

            const char* name = grammar.names[transform.name_from];

            AST::Prop nodes = prop.cardinality == Prop::LIST ? __SEMANTICS_VECTOR_PROP()
                : prop.cardinality == Prop::MAP ? __SEMANTICS_MAP_PROP()
                : __SEMANTICS_NODE_PROP(AST::Node());

            bool built = false;
            for (const auto* one : found) {
                AST::Node node_of;
                if (!build_case(name, *one, node_of, &out)) continue;

                built = true;
                if (nodes.kind == AST::Prop::NODE) { *nodes.value.node = std::move(node_of); break; }
                if (nodes.kind == AST::Prop::VECTOR) nodes.value.vector.push_back(std::move(node_of));
                else nodes.value.map[key_of(prop, *one)] = std::move(node_of);
            }

            if (!built) return false;
            out.props[prop.key] = std::move(nodes);
            return true;
        }

        /** The node a rule, or the case of a ruleset which reads something, builds. */
        bool build_case(const char* name, const CST::Node& node, AST::Node& out, const AST::Node* caller = nullptr) {
            const Rule* rule = grammar.find_rule(name);
            if (rule != nullptr) {
                out = build(*rule, node, caller);
                return true;
            }

            const Ruleset* ruleset = grammar.find_ruleset(name);
            if (ruleset == nullptr) return false;

            // a semantic ruleset picks the case of a node by the ast of it, and a ruleset by
            // a selector of the cst node it was handed
            if (ruleset->semantic) return build_semantic(*ruleset, node, out, caller);

            for (uint32_t at = ruleset->from; at < ruleset->to; at++) {
                const Case& item = grammar.cases[at];

                std::vector<const CST::Node*> mapped = {};
                if (item.cst_to > item.cst_from) select(item.cst_from, item.cst_to, node, mapped);
                else mapped.push_back(&node);

                for (const auto* one : mapped) {
                    std::vector<const CST::Node*> read = {};
                    if (item.to > item.from) select(item.from, item.to, *one, read);
                    else read.push_back(one);

                    for (const auto* target : read) {
                        if (build_case(item.name, *target, out, caller)) return true;
                    }
                }
            }
            return false;
        }

        /** The node the first case of a semantic ruleset whose ast expression holds builds. */
        bool build_semantic(const Ruleset& ruleset, const CST::Node& node, AST::Node& out, const AST::Node* caller) {
            for (uint32_t at = ruleset.from; at < ruleset.to; at++) {
                const Case& item = grammar.cases[at];

                // the case builds the node it was handed, or the one its selector reads of it
                std::vector<const CST::Node*> mapped = {};
                if (item.cst_to > item.cst_from) select(item.cst_from, item.cst_to, node, mapped);
                else mapped.push_back(&node);

                for (const auto* one : mapped) {
                    const std::vector<std::string> cst = this->cst_values(item.expr_from, item.expr_to, *one);
                    if (!evaluate(item.expr_from, item.expr_to, caller, &cst)) continue;
                    if (build_case(item.name, *one, out, caller)) return true;
                }
            }
            return false;
        }

        // Ast expressions

        /**
            Whether the ast expression of a case holds. Its terms are read in the order they
            were kept in: a comparison is put on a stack of values, and an operator takes the
            two above it and puts the one of the two, so a group is read where it stands.
        */
        bool evaluate(const uint32_t from, const uint32_t to, const AST::Node* caller, const std::vector<std::string>* cst_values = nullptr) {
            std::vector<bool> held = {};
            size_t cst_at = 0;

            for (uint32_t at = from; at < to; at++) {
                const AstCondition& condition = grammar.conditions[at];
                if (condition.kind == AstCondition::TEST || condition.kind == AstCondition::EXISTS) {
                    held.push_back(this->test(condition, caller, cst_values, cst_at));
                    continue;
                }
                if (held.size() < 2) return false;

                const bool right = held.back();
                held.pop_back();
                const bool left = held.back();
                held.pop_back();

                held.push_back(condition.kind == AstCondition::AND ? left && right : left || right);
            }
            return !held.empty() && held.back();
        }

        /** Whether a comparison holds for what the path of it read, which starts on the node
            which called the ruleset. */
        bool test(const AstCondition& condition, const AST::Node* caller, const std::vector<std::string>* cst_values, size_t& cst_at) {
            std::vector<AstValue> path = {};
            if (caller != nullptr) path.push_back({ .node = caller });

            for (uint32_t at = condition.from; at < condition.to && !path.empty(); at++) {
                std::vector<AstValue> next = {};
                for (const auto& it : path) this->step(grammar.ast_terms[at], it, next);
                path.swap(next);
            }

            // a path of an expression which has no comparison holds when it reads anything
            if (condition.kind == AstCondition::EXISTS) return !path.empty();

            // a cst right value is read of the cst node the expression was read for
            std::string cst = {};
            if (condition.right == AstCondition::CST) {
                if (cst_values != nullptr && cst_at < cst_values->size()) cst = (*cst_values)[cst_at];
                cst_at++;
            }

            // `==` holds when something the path read is the rule, the text, or the cst text
            // of it, and `!=` holds when nothing is
            for (const auto& it : path) {
                if (this->holds(condition, it, cst)) return condition.op == AstCondition::EQ;
            }
            return condition.op == AstCondition::NEQ;
        }

        /** The values a term of an ast path reads, out of the one the term before it read. */
        void step(const AstTerm& term, const AstValue& from, std::vector<AstValue>& out) {
            switch (term.kind) {
                case AstTerm::PARENT:
                    if (from.node != nullptr && from.node->parent != nullptr) {
                        out.push_back({ .node = static_cast<const AST::Node*>(from.node->parent) });
                    }
                    return;
                case AstTerm::ANCESTOR:
                    for (const AST::node_t* at = from.node == nullptr ? nullptr : from.node->parent; at != nullptr; at = at->parent) {
                        out.push_back({ .node = static_cast<const AST::Node*>(at) });
                    }
                    return;

                // `$` is the node the path read: a step which reads it leaves the walk where it is
                case AstTerm::SELF: out.push_back(from); return;

                case AstTerm::PROP: {
                    if (from.node == nullptr) return;

                    const auto found = from.node->props.find(term.key);
                    if (found == from.node->props.end()) return;

                    // a prop holds a node, or a text: a number and a flag are no name of one
                    const AST::Prop& prop = found->second;
                    if (prop.kind == AST::Prop::NODE) {
                        if (prop.value.node != nullptr) out.push_back({ .node = prop.value.node });
                        return;
                    }
                    if (prop.kind == AST::Prop::DATA && prop.value.data.kind == AST::Data::STRING) {
                        out.push_back({ .data = &prop.value.data });
                    }
                    return;
                }
            }
        }

        /** Whether a comparison holds for one value the path of it read. */
        bool holds(const AstCondition& condition, const AstValue& value, const std::string& cst) {
            // a rule is the kind of a node of the ast, which no value is
            if (condition.right == AstCondition::RULE) {
                if (value.node == nullptr) return false;
                return std::string(grammar.rules[value.node->kind].name) == condition.value;
            }

            // an enum option is the name a prop holds, with no text of the document
            if (condition.right == AstCondition::ENUM) {
                return value.data != nullptr
                    && value.data->kind == AST::Data::STRING
                    && value.data->value.string != nullptr
                    && trimmed(value.data->value.string) == condition.value;
            }

            // a text is the value a prop holds, or the text of the node it holds
            const std::string text = value.data != nullptr ? value.data->text(input)
                : value.node != nullptr ? value.node->text(input)
                : std::string();
            return trimmed(text) == (condition.right == AstCondition::CST ? trimmed(cst) : condition.value);
        }

        /** A shaper: the nodes its props read, in the order it writes them. */
        void shape(const uint32_t from, const uint32_t to, const CST::Node& node, std::vector<const CST::Node*>& out, const bool all = false) {
            for (uint32_t at = from; at < to; at++) {
                const Shape& prop = grammar.shapes[at];
                if (prop.nested) { shape(prop.from, prop.to, node, out, all); continue; }
                select(prop.from, prop.to, node, out, all);
            }
        }

        // Selectors

        /**
            Every cst node a path of terms reads, in the order they appear.

            The alternatives of a selector are read in the order they are written: a selector of
            one alternative is the selector it is, and the first alternative which reads
            something is the one a prop of one node is filled with. `all` reads every one of
            them, which is what a list or a map does: they hold what each alternative reads,
            in the order the cst holds the nodes of it.
        */
        void select(const uint32_t from, const uint32_t to, const CST::Node& node, std::vector<const CST::Node*>& out, const bool all = false) {
            // a selector of one alternative holds no alternative to read after the one it is
            bool many = false;
            for (uint32_t one = from; one < to && !many; one++) many = grammar.terms[one].kind == Term::ALTERNATIVE;

            std::vector<const CST::Node*> held = {};
            uint32_t at = from;

            while (true) {
                // the alternative which starts at `at` ends at the term which separates it
                // from the next one, or at the last term of the selector
                uint32_t end = at;
                while (end < to && grammar.terms[end].kind != Term::ALTERNATIVE) end++;

                std::vector<const CST::Node*> path = { &node };
                for (uint32_t one = at; one < end && !path.empty(); one++) {
                    std::vector<const CST::Node*> read = {};
                    for (const auto* it : path) select(grammar.terms[one], *it, read);
                    path.swap(read);
                }

                if (!path.empty()) {
                    held.insert(held.end(), path.begin(), path.end());
                    if (!all) break;
                }
                if (end >= to) break;
                at = end + 1;
            }

            // each alternative reads the nodes of the rule it names wherever they are, so the
            // ones a list holds are put back in the order of the cst
            if (all && many) {
                std::stable_sort(held.begin(), held.end(), [](const CST::Node* one, const CST::Node* other) {
                    return one->start < other->start;
                });
            }
            out.insert(out.end(), held.begin(), held.end());
        }

        /** The nodes a term of a selector reads out of the children of a node. */
        static void select(const Term& term, const CST::Node& node, std::vector<const CST::Node*>& out) {
            if (term.kind == Term::PARENT) {
                if (node.parent != nullptr) out.push_back(node.parent);
                return;
            }

            // `$` is the node it is read from: a step which reads it leaves the walk where it is
            if (term.kind == Term::SELF) {
                out.push_back(&node);
                return;
            }

            // an occurrence other than the first reads that one, and only that one; the
            // index of a group is the term it is, not an occurrence of the rule
            const bool once = term.kind == Term::RULE && term.index > 0 && !term.group;
            const bool through = term.kind == Term::RULE && !term.group;
            uint16_t occurrence = term.index;

            for (const auto& it : node.children) {
                // a rule written inside a group is read as the rule it is: the group is
                // looked through, as the code written of a parser looks through it
                if (through && it.kind == CST::Node::Kind::GROUP && it.rule != term.rule) {
                    select(term, it, out);
                    continue;
                }
                if (!matches(term, node, it)) continue;
                if (!once) { out.push_back(&it); continue; }
                if (occurrence-- > 0) continue;
                out.push_back(&it);
                return;
            }
        }

        static bool matches(const Term& term, const CST::Node& parent, const CST::Node& child) {
            switch (term.kind) {
                case Term::INDEX: return child.term == term.index;
                case Term::RULE:
                    // `rule_3` names the group of the fourth term of `rule`
                    if (term.group) {
                        return child.kind == CST::Node::Kind::GROUP
                            && child.term == term.index
                            && std::string(parent.rule) == term.rule;
                    }
                    return std::string(child.rule) == term.rule;
                case Term::PARENT:
                case Term::SELF:
                case Term::ALTERNATIVE: return false;
            }
            return false;
        }

        /** The key of a map entry: the text the key selector reads. */
        std::string key_of(const Prop& prop, const CST::Node& node) {
            if (prop.key_to <= prop.key_from) return "";

            std::vector<const CST::Node*> found = {};
            select(prop.key_from, prop.key_to, node, found);
            if (found.empty()) return "";
            return found.front()->text(this->input);
        }

        // Helpers

        /** A text without the spaces it begins or ends on, which no rule or text is named with. */
        static std::string trimmed(const std::string& text) {
            const size_t from = text.find_first_not_of(" \t\r\n");
            if (from == std::string::npos) return "";
            const size_t to = text.find_last_not_of(" \t\r\n");
            return text.substr(from, to - from + 1);
        }

        /** The index of a rule of the schema, which is the kind of the nodes it builds. */
        uint8_t rule_index(const Rule& rule) const {
            return (uint8_t) (&rule - this->grammar.rules);
        }

        /** The number a cst node holds, zero when it holds none. */
        int64_t number_of(const CST::Node& node) const {
            int64_t value = 0;

            for (uint32_t at = node.start; at < node.end && at < this->input.size(); at++) {
                const char ch = this->input[at];
                if (ch < '0' || ch > '9') continue;
                value = (value * 10) + (ch - '0');
            }
            return value;
        }
    };

    /** Reads the cst of a document with a compiled gsf, and builds the ast of it. */
    inline const res_t parse(const Grammar& grammar, const CST::Node& cst, const std::string& input) {
        if (grammar.root == nullptr) return { .ok = false, .ast = nullptr, .errors = {} };

        Parser parser(grammar, input);
        AST::Node* ast = new AST::Node(parser.build(*grammar.root, cst));
        ast->link_parents();

        std::vector<err::AST::Error> errors = {};
        ast->collect_errors(errors);

        return {
            .ok = errors.empty(),
            .ast = ast,
            .errors = std::move(errors)
        };
    }
}

#endif

