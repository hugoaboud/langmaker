#pragma once

#include <array>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <type_traits>
#include <variant>
#include <vector>
#include "ast.h"

/*
    Selectors
*/

namespace smt {

    struct Term {
        const char* rule;
        uint16_t index;
    };

    struct Prop;

    inline bool matches(const CSTNode& node, const Term& term) {
        return term.rule == nullptr
            ? node.term == term.index
            : node.rule == term.rule;
    }

    // `^` steps to the parent cst node, then the rest of the path applies to it
    inline bool is_parent(const Term& term) {
        return term.rule != nullptr && term.rule[0] == '^' && term.rule[1] == '\0';
    }

    inline const CSTNode* select(const CSTNode& cst, const Term& term) {
        if (is_parent(term)) return cst.parent;

        uint16_t index = term.index;
        for (const auto& it : cst.children) {
            if (!matches(it, term)) continue;
            if (term.rule != nullptr && index-- > 0) continue;
            return &it;
        }
        return nullptr;
    }

    inline const CSTNode* select(const CSTNode& cst, std::initializer_list<Term> path) {
        const CSTNode* node = &cst;
        for (const auto& term : path) {
            if (node == nullptr) return nullptr;
            node = select(*node, term);
        }
        return node;
    }

    // every match of a term, `index > 0` picks that single occurrence instead
    inline void select_matches(const CSTNode& node, const Term& term, std::vector<const CSTNode*>& out) {
        uint16_t index = term.index;
        for (const auto& it : node.children) {
            if (!matches(it, term)) continue;
            if (term.rule != nullptr && index > 0) {
                index--;
                continue;
            }
            out.push_back(&it);
            if (term.rule != nullptr && term.index > 0) return;
        }
    }

    inline std::vector<const CSTNode*> select_all(const CSTNode& cst, std::initializer_list<Term> path) {
        if (path.size() == 0) return {};
        std::vector<const CSTNode*> nodes = { &cst };
        // every term of the path expands to all of its matches: `a.b` collects the
        // `b` of every `a`, not only the ones of the first `a`
        for (const auto& term : path) {
            std::vector<const CSTNode*> next;
            for (const auto* node : nodes) select_matches(*node, term, next);
            if (next.size() == 0) return next;
            nodes = next;
        }
        return nodes;
    }

    /*
        Shapers
    */

    struct Prop {
        const char* rule;
        std::initializer_list<Term> path;
        const Prop* props = nullptr;
        uint16_t props_size = 0;
    };

    inline CSTNode shape(const CSTNode& cst, const Prop* props, uint16_t size) {
        CSTNode node = cst;
        node.kind = CSTNode::Kind::GROUP;
        node.rule = "";
        node.children = {};
        node.errors = {};
        for (uint16_t i = 0; i < size; i++) {
            const Prop& prop = props[i];
            CSTNode child;
            if (prop.props != nullptr) {
                child = shape(cst, prop.props, prop.props_size);
            }
            else {
                const CSTNode* selected = select(cst, prop.path);
                if (selected == nullptr) continue;
                child = *selected;
            }
            child.rule = prop.rule;
            child.term = (uint8_t) i;
            node.children.push_back(child);
        }
        return node;
    }

    inline CSTNode shape(const CSTNode& cst, std::initializer_list<Prop> props) {
        return shape(cst, props.begin(), (uint16_t) props.size());
    }

    /*
        Transformers
    */

    inline std::string text_of(const CSTNode& cst, std::initializer_list<Term> path, const std::string& input) {
        const CSTNode* node = select(cst, path);
        return node == nullptr ? "" : node->text(input);
    }

    inline int value_of(const CSTNode& cst, std::initializer_list<Term> path, const std::string& input) {
        const CSTNode* node = select(cst, path);
        return node == nullptr ? 0 : std::atoi(node->text(input).c_str());
    }

    inline bool exists(const CSTNode& cst, std::initializer_list<Term> path) {
        return select(cst, path) != nullptr;
    }

    template <typename T>
    inline T choice(const CSTNode& cst, std::initializer_list<Prop> props) {
        uint16_t i = 0;
        for (const auto& prop : props) {
            if (select(cst, prop.path) != nullptr) return (T) i;
            i++;
        }
        return (T) props.size();
    }

    template <typename T>
    inline T* rule(const CSTNode& cst, std::initializer_list<Term> path, ASTSource& source) {
        const CSTNode* node = select(cst, path);
        return node == nullptr ? nullptr : new T(*node, source);
    }

    template <typename T>
    inline T* rule_shape(CSTNode&& cst, ASTSource& source) {
        return new T(cst, source);
    }

}

/*
    AST Props
*/

#define _SMT_TEXT(NODE, ...) \
    smt::text_of(NODE, { __VA_ARGS__ }, input)

#define _SMT_VALUE(NODE, ...) \
    smt::value_of(NODE, { __VA_ARGS__ }, input)

#define _SMT_EXISTS(NODE, ...) \
    smt::exists(NODE, { __VA_ARGS__ })

#define _SMT_CHOICE(NODE, T, ...) \
    smt::choice<T>(NODE, { __VA_ARGS__ })

#define _SMT_RULE(NODE, T, ...) \
    smt::rule<T>(NODE, { __VA_ARGS__ }, source)

#define _SMT_RULE_SHAPE(NODE, T, ...) \
    smt::rule_shape<T>(smt::shape(NODE, { __VA_ARGS__ }), source)

/*
    CST Selectors
*/

#define _SMT_SELECT(NODE, NAME, ...) \
    const CSTNode* NAME = smt::select(NODE, { __VA_ARGS__ });

#define _SMT_EACH(NODE, NAME, ...) \
    for (const auto& NAME : smt::select_all(NODE, { __VA_ARGS__ }))

/*
    Generated nodes
*/

namespace smt {

    /**
        The terms a path holds. A table of fields keeps a path per alt, so a path is
        as wide as the widest selector of the project and no wider: `bundle_runtime`
        writes the value it read from the languages of a generated project, and the
        one below is the widest the parsers of this repository write. Every parser
        of a binary shares it, since the paths below them are laid out in it.
    */
#ifndef _SMT_PATH_TERMS
#define _SMT_PATH_TERMS 3
#endif

    struct Path {
        Term terms[_SMT_PATH_TERMS];
        uint8_t size = 0;
    };

    inline const CSTNode* select(const CSTNode& cst, const Path& path) {
        const CSTNode* node = &cst;
        for (uint8_t i = 0; i < path.size; i++) {
            node = select(*node, path.terms[i]);
            if (node == nullptr) return nullptr;
        }
        return node;
    }

    inline std::vector<const CSTNode*> select_all(const CSTNode& cst, const Path& path) {
        if (path.size == 0) return {};
        std::vector<const CSTNode*> nodes = { &cst };
        for (uint8_t i = 0; i < path.size; i++) {
            std::vector<const CSTNode*> next;
            for (const auto* node : nodes) select_matches(*node, path.terms[i], next);
            if (next.size() == 0) return next;
            nodes = next;
        }
        return nodes;
    }

    /*
        Rulesets

        A ruleset is a union of rules and no node of its own: `Field`s hold the
        variant itself. The cases are built by the language, which knows the cst
        selector of each one, so `build` is defined per ruleset by generated code.
    */

    template <typename U>
    struct Ruleset {
        static U build(const CSTNode& cst, ASTSource& source);
    };

    // A ruleset holds no node when no case of it matched.
    template <typename U>
    inline bool has_node(const U& value) {
        return std::visit([](auto* alt) { return alt != nullptr; }, value);
    }

    /*
        Kind of value a generated field holds
    */

    struct TextKind { using type = Text; };
    struct RefKind { using type = ASTRef*; };
    struct ValueKind { using type = int; };
    struct BoolKind { using type = bool; };
    template <typename E> struct ChoiceKind { using type = E; };
    template <typename T> struct RuleKind { using type = T*; };
    /** A ruleset: a variant of its rules, held as it is, with no node of its own. */
    template <typename U> struct UnionKind { using type = U; };

    template <typename K> struct is_rule_kind : std::false_type {};
    template <typename T> struct is_rule_kind<RuleKind<T>> : std::true_type {};

    template <typename K> struct is_ref_kind : std::false_type {};
    template <> struct is_ref_kind<RefKind> : std::true_type {};

    /*
        Cardinality of the member a generated field points at
    */

    template <typename M> struct cardinality { static constexpr uint8_t SECOND = 0x0; static constexpr uint8_t value = SECOND; };
    template <typename V> struct cardinality<std::vector<V>> { static constexpr uint8_t value = 0x1; };
    template <typename V> struct cardinality<std::map<std::string, V>> { static constexpr uint8_t value = 0x2; };

    template <typename M> struct held_type { using type = M; };
    template <typename T, typename C> struct held_type<T C::*> { using type = T; };

    template <typename M> struct card_of { static constexpr uint8_t value = cardinality<typename held_type<M>::type>::value; };

    struct Shape {
        const char* rule;
        Path path;
        const Shape* props = nullptr;
        uint16_t props_size = 0;
    };

    struct Alt {
        Path path;
        const Shape* shape = nullptr;
        uint16_t shape_size = 0;
    };

    /**
        A prop of a generated rule: where it is held, what it is read from, and the
        alternatives of its transform. The alternatives are a pack, so that a field
        holds exactly the ones the GSF writes, and no room for any other.
    */
    template <typename M, typename K, typename... A>
    struct Field {
        M member;
        const char* key;
        bool optional;
        bool check;
        ASTPath ast_path;
        Path map_key;
        std::array<Alt, sizeof...(A)> alts;
        const char* const* labels = nullptr;
        uint16_t labels_size = 0;
    };

    /**
        A field of the kind the GSF names, holding the alternatives it writes: the
        count is the pack, so a field of one alternative allocates one.
    */
    template <typename K, typename M, typename... A>
    constexpr Field<M, K, A...> field(M member, const char* key, bool optional, bool check, const ASTPath& ast_path, const Path& map_key, const char* const* labels, uint16_t labels_size, A... alts) {
        return Field<M, K, A...>{
            .member = member,
            .key = key,
            .optional = optional,
            .check = check,
            .ast_path = ast_path,
            .map_key = map_key,
            .alts = { alts... },
            .labels = labels,
            .labels_size = labels_size
        };
    }

    /*
        Shapers
    */

    template <typename P>
    inline CSTNode shape(const CSTNode& cst, const P* props, uint16_t size) {
        CSTNode node = cst;
        node.kind = CSTNode::Kind::GROUP;
        node.rule = "";
        node.children = {};
        node.errors = {};
        for (uint16_t i = 0; i < size; i++) {
            const P& prop = props[i];
            CSTNode child;
            if (prop.props != nullptr) {
                child = shape(cst, prop.props, prop.props_size);
            }
            else {
                const CSTNode* selected = select(cst, prop.path);
                if (selected == nullptr) continue;
                child = *selected;
            }
            child.rule = prop.rule;
            child.term = (uint8_t) i;
            node.children.push_back(child);
        }
        return node;
    }

    /*
        Field values
    */

    template <typename M, typename K, typename... A>
    inline typename K::type take(const Field<M, K, A...>& field, const Alt& alt, const CSTNode& node, ASTSource& source, uint8_t index);

    template <typename M, typename... A>
    inline Text take(const Field<M, TextKind, A...>&, const Alt&, const CSTNode& node, ASTSource& source, uint8_t) {
        return { span_of(node), &source };
    }

    template <typename M, typename... A>
    inline int take(const Field<M, ValueKind, A...>&, const Alt&, const CSTNode& node, ASTSource& source, uint8_t) {
        return std::atoi(node.text(source.text).c_str());
    }

    template <typename M, typename... A>
    inline bool take(const Field<M, BoolKind, A...>&, const Alt&, const CSTNode&, ASTSource&, uint8_t) {
        return true;
    }

    template <typename M, typename E, typename... A>
    inline E take(const Field<M, ChoiceKind<E>, A...>&, const Alt&, const CSTNode&, ASTSource&, uint8_t index) {
        return (E) index;
    }

    template <typename M, typename... A>
    inline ASTRef* take(const Field<M, RefKind, A...>& field, const Alt&, const CSTNode& node, ASTSource& source, uint8_t) {
        return new ASTRef(source, span_of(node), Text{ span_of(node), &source }, field.ast_path);
    }

    template <typename M, typename T, typename... A>
    inline T* take(const Field<M, RuleKind<T>, A...>&, const Alt& alt, const CSTNode& node, ASTSource& source, uint8_t) {
        if (alt.shape == nullptr) return new T(node, source);
        CSTNode shaped = shape(node, alt.shape, alt.shape_size);
        return new T(shaped, source);
    }

    template <typename M, typename U, typename... A>
    inline U take(const Field<M, UnionKind<U>, A...>&, const Alt&, const CSTNode& node, ASTSource& source, uint8_t) {
        return Ruleset<U>::build(node, source);
    }

    /*
        Field builders
    */

    template <typename Self, typename M, typename K, typename... A>
    inline bool build_field(Self& self, const Field<M, K, A...>& field, const CSTNode& cst, ASTSource& source) {
        constexpr uint8_t card = card_of<M>::value;

        if constexpr (card == 0x1) {
            if (field.alts.size() == 0) return false;
            const Alt& alt = field.alts[0];
            auto& value = self.*(field.member);
            for (const CSTNode* node : select_all(cst, alt.path)) {
                value.push_back(take(field, alt, *node, source, 0));
            }
            return true;
        }
        else if constexpr (card == 0x2) {
            if (field.alts.size() == 0) return false;
            const Alt& alt = field.alts[0];
            auto& value = self.*(field.member);
            for (const CSTNode* node : select_all(cst, alt.path)) {
                const CSTNode* key = select(*node, field.map_key);
                if (key == nullptr) continue;
                value[key->text(source.text)] = take(field, alt, *node, source, 0);
            }
            return true;
        }
        else {
            for (uint8_t i = 0; i < field.alts.size(); i++) {
                const CSTNode* node = select(cst, field.alts[i].path);
                if (node == nullptr) continue;
                self.*(field.member) = take(field, field.alts[i], *node, source, i);
                return true;
            }
            return false;
        }
    }

    template <typename Self, typename... F>
    inline const char* build_fields(Self& self, const std::tuple<F...>& fields, const CSTNode& cst, ASTSource& source) {
        const char* missing = nullptr;
        std::apply([&](const auto&... field) {
            auto step = [&](const auto& f) {
                if (missing != nullptr) return;
                if (build_field(self, f, cst, source)) return;
                if (f.optional || !f.check) return;
                missing = f.key;
            };
            (step(field), ...);
        }, fields);
        return missing;
    }

    template <typename M, typename K, typename... A>
    inline bool match_field(const Field<M, K, A...>& field, const CSTNode& cst) {
        if (field.optional || !field.check) return true;
        constexpr uint8_t card = card_of<M>::value;

        if constexpr (card == 0x1 || card == 0x2) {
            if (field.alts.size() == 0) return true;
            return select_all(cst, field.alts[0].path).size() > 0;
        }
        else {
            for (uint8_t i = 0; i < field.alts.size(); i++) {
                if (select(cst, field.alts[i].path) != nullptr) return true;
            }
            return false;
        }
    }

    template <typename... F>
    inline bool match_fields(const CSTNode& cst, const std::tuple<F...>& fields) {
        return std::apply([&](const auto&... field) {
            return (match_field(field, cst) && ...);
        }, fields);
    }

    /*
        Field releasers
    */

    template <typename U>
    inline void free_ruleset(U& value) {
        std::visit([](auto* it) { delete it; }, value);
    }

    template <typename Self, typename M, typename K, typename... A>
    inline void free_field(Self& self, const Field<M, K, A...>& field) {
        if constexpr (is_rule_kind<K>::value || is_ref_kind<K>::value) {
            constexpr uint8_t card = card_of<M>::value;
            auto& value = self.*(field.member);
            if constexpr (card == 0x1) {
                for (const auto& it : value) delete it;
            }
            else if constexpr (card == 0x2) {
                for (const auto& it : value) delete it.second;
            }
            else {
                delete value;
            }
        }
    }

    template <typename Self, typename M, typename U, typename... A>
    inline void free_field(Self& self, const Field<M, UnionKind<U>, A...>& field) {
        constexpr uint8_t card = card_of<M>::value;
        auto& value = self.*(field.member);
        if constexpr (card == 0x1) {
            for (auto& it : value) free_ruleset(it);
        }
        else if constexpr (card == 0x2) {
            for (auto& it : value) free_ruleset(it.second);
        }
        else {
            free_ruleset(value);
        }
    }

    template <typename Self, typename... F>
    inline void free_fields(Self& self, const std::tuple<F...>& fields) {
        std::apply([&](const auto&... field) { (free_field(self, field), ...); }, fields);
    }

    /*
        Field printers
    */

    template <typename M, typename... A>
    inline void print_value(std::ostringstream& ss, const Field<M, TextKind, A...>&, const Text& value) {
        ss << '\'' << value.str() << '\'';
    }

    template <typename M, typename... A>
    inline void print_value(std::ostringstream& ss, const Field<M, ValueKind, A...>&, int value) {
        ss << value;
    }

    template <typename M, typename... A>
    inline void print_value(std::ostringstream& ss, const Field<M, BoolKind, A...>&, bool value) {
        ss << (value ? "true" : "false");
    }

    template <typename M, typename E, typename... A>
    inline void print_value(std::ostringstream& ss, const Field<M, ChoiceKind<E>, A...>& field, E value) {
        ss << field.labels[(size_t) value];
    }

    template <typename M, typename T, typename... A>
    inline void print_value(std::ostringstream& ss, const Field<M, RuleKind<T>, A...>&, T* value) {
        ss << (value != nullptr ? pad(value->to_str()) : "");
    }

    template <typename M, typename U, typename... A>
    inline void print_value(std::ostringstream& ss, const Field<M, UnionKind<U>, A...>&, const U& value) {
        std::visit([&ss](auto* it) { ss << (it != nullptr ? pad(it->to_str()) : ""); }, value);
    }

    template <typename M, typename... A>
    inline void print_value(std::ostringstream& ss, const Field<M, RefKind, A...>&, ASTRef* value) {
        ss << (value != nullptr ? value->to_str() : "");
    }

    template <typename Self, typename M, typename K, typename... A>
    inline void str_field(const Self& self, const Field<M, K, A...>& field, std::ostringstream& ss) {
        constexpr uint8_t card = card_of<M>::value;

        const auto& value = self.*(field.member);
        if constexpr (card == 0x1) {
            ss << "  " << field.key << ": [";
            for (const auto& it : value) {
                print_value(ss, field, it);
                ss << ',';
            }
            ss << ']' << std::endl;
        }
        else if constexpr (card == 0x2) {
            ss << "  " << field.key << ": {";
            for (const auto& it : value) {
                ss << it.first << ": ";
                print_value(ss, field, it.second);
                ss << ',';
            }
            ss << '}' << std::endl;
        }
        else {
            ss << "  " << field.key << ": ";
            print_value(ss, field, value);
            ss << std::endl;
        }
    }

    template <typename Self, typename... F>
    inline void str_fields(const Self& self, const std::tuple<F...>& fields, std::ostringstream& ss) {
        std::apply([&](const auto&... field) { (str_field(self, field, ss), ...); }, fields);
    }

    /*
        Field json writers
    */

    template <typename M, typename... A>
    inline void json_value(std::ostringstream& ss, const Field<M, TextKind, A...>&, const Text& value) {
        ss << '"' << json_escape(value.str()) << '"';
    }

    template <typename M, typename... A>
    inline void json_value(std::ostringstream& ss, const Field<M, ValueKind, A...>&, int value) {
        ss << value;
    }

    template <typename M, typename... A>
    inline void json_value(std::ostringstream& ss, const Field<M, BoolKind, A...>&, bool value) {
        ss << (value ? "true" : "false");
    }

    template <typename M, typename E, typename... A>
    inline void json_value(std::ostringstream& ss, const Field<M, ChoiceKind<E>, A...>& field, E value) {
        ss << '"' << field.labels[(size_t) value] << '"';
    }

    template <typename M, typename T, typename... A>
    inline void json_value(std::ostringstream& ss, const Field<M, RuleKind<T>, A...>&, T* value) {
        ss << (value != nullptr ? value->to_json() : std::string("null"));
    }

    template <typename M, typename U, typename... A>
    inline void json_value(std::ostringstream& ss, const Field<M, UnionKind<U>, A...>&, const U& value) {
        std::visit([&ss](auto* it) { ss << (it != nullptr ? it->to_json() : std::string("null")); }, value);
    }

    template <typename M, typename... A>
    inline void json_value(std::ostringstream& ss, const Field<M, RefKind, A...>&, ASTRef* value) {
        ss << (value != nullptr ? value->to_json() : std::string("null"));
    }

    template <typename Self, typename M, typename K, typename... A>
    inline void json_field(const Self& self, const Field<M, K, A...>& field, std::ostringstream& ss) {
        constexpr uint8_t card = card_of<M>::value;
        const auto& value = self.*(field.member);
        ss << ",\"" << field.key << "\":";

        if constexpr (card == 0x1) {
            ss << '[';
            for (size_t i = 0; i < value.size(); i++) {
                if (i > 0) ss << ',';
                json_value(ss, field, value[i]);
            }
            ss << ']';
        }
        else if constexpr (card == 0x2) {
            ss << '{';
            for (auto it = value.begin(); it != value.end(); ++it) {
                if (it != value.begin()) ss << ',';
                ss << '"' << json_escape(it->first) << "\":";
                json_value(ss, field, it->second);
            }
            ss << '}';
        }
        else {
            json_value(ss, field, value);
        }
    }

    template <typename Self, typename... F>
    inline void json_fields(const Self& self, const std::tuple<F...>& fields, std::ostringstream& ss) {
        std::apply([&](const auto&... field) { (json_field(self, field, ss), ...); }, fields);
    }

    /*
        Field walkers
    */

    template <typename Self, typename M, typename K, typename... A>
    inline void child_field(const Self& self, const Field<M, K, A...>& field, std::vector<const ASTNode*>& out) {
        if constexpr (is_rule_kind<K>::value || is_ref_kind<K>::value) {
            constexpr uint8_t card = card_of<M>::value;
            const auto& value = self.*(field.member);
            if constexpr (card == 0x1) {
                for (const auto& it : value) if (it != nullptr) out.push_back(it);
            }
            else if constexpr (card == 0x2) {
                for (const auto& it : value) if (it.second != nullptr) out.push_back(it.second);
            }
            else {
                if (value != nullptr) out.push_back(value);
            }
        }
    }

    template <typename Self, typename M, typename U, typename... A>
    inline void child_field(const Self& self, const Field<M, UnionKind<U>, A...>& field, std::vector<const ASTNode*>& out) {
        constexpr uint8_t card = card_of<M>::value;
        const auto& value = self.*(field.member);
        const auto walk = [&out](const U& it) {
            std::visit([&out](auto* node) { if (node != nullptr) out.push_back(node); }, it);
        };
        if constexpr (card == 0x1) {
            for (const auto& it : value) walk(it);
        }
        else if constexpr (card == 0x2) {
            for (const auto& it : value) walk(it.second);
        }
        else {
            walk(value);
        }
    }

    template <typename Self, typename... F>
    inline void children_fields(const Self& self, const std::tuple<F...>& fields, std::vector<const ASTNode*>& out) {
        std::apply([&](const auto&... field) { (child_field(self, field, out), ...); }, fields);
    }

    /*
        Props by name
    */

    template <typename Self, typename M, typename K, typename... A>
    inline bool prop_text_field(const Self&, const Field<M, K, A...>&, const char*, Text&) {
        return false;
    }

    template <typename Self, typename M, typename... A>
    inline bool prop_text_field(const Self& self, const Field<M, TextKind, A...>& field, const char* key, Text& out) {
        if (std::string(field.key) != key) return false;
        if constexpr (card_of<M>::value != 0x0) return false;
        else {
            out = self.*(field.member);
            return true;
        }
    }

    template <typename Self, typename M, typename K, typename... A>
    inline bool prop_node_field(const Self& self, const Field<M, K, A...>& field, const char* key, const ASTNode*& out) {
        if constexpr (is_rule_kind<K>::value || is_ref_kind<K>::value) {
            if (std::string(field.key) != key) return false;
            if constexpr (card_of<M>::value != 0x0) return false;
            else {
                out = self.*(field.member);
                return out != nullptr;
            }
        }
        return false;
    }

    template <typename Self, typename M, typename U, typename... A>
    inline bool prop_text_field(const Self& self, const Field<M, UnionKind<U>, A...>& field, const char* key, Text& out) {
        if (std::string(field.key) != key) return false;
        if constexpr (card_of<M>::value != 0x0) return false;
        else {
            const auto& value = self.*(field.member);
            return std::visit([&](auto* it) { return it != nullptr && it->prop_text(key, out); }, value);
        }
    }

    template <typename Self, typename... F>
    inline bool prop_text(const Self& self, const std::tuple<F...>& fields, const char* key, Text& out) {
        return std::apply([&](const auto&... field) {
            return (prop_text_field(self, field, key, out) || ...);
        }, fields);
    }

    template <typename Self, typename M, typename U, typename... A>
    inline bool prop_node_field(const Self& self, const Field<M, UnionKind<U>, A...>& field, const char* key, const ASTNode*& out) {
        if (std::string(field.key) != key) return false;
        if constexpr (card_of<M>::value != 0x0) return false;
        else {
            const auto& value = self.*(field.member);
            const ASTNode* node = std::visit([](auto* it) -> const ASTNode* { return it; }, value);
            if (node == nullptr) return false;
            out = node;
            return true;
        }
    }

    template <typename Self, typename... F>
    inline bool prop_node(const Self& self, const std::tuple<F...>& fields, const char* key, const ASTNode*& out) {
        return std::apply([&](const auto&... field) {
            return (prop_node_field(self, field, key, out) || ...);
        }, fields);
    }

    /*
        Props with their names
    */

    template <typename Self, typename M, typename... A>
    inline void prop_entry_field(const Self& self, const Field<M, TextKind, A...>& field, std::vector<FlatProp>& out) {
        constexpr uint8_t card = card_of<M>::value;
        const auto& value = self.*(field.member);
        if constexpr (card == 0x0) {
            out.push_back({ field.key, value.span, nullptr });
        }
        else if constexpr (card == 0x1) {
            uint32_t index = 0;
            for (const auto& it : value) out.push_back({ field.key, it.span, nullptr, nullptr, index++ });
        }
        else if constexpr (card == 0x2) {
            for (const auto& it : value) out.push_back({ field.key, it.second.span, nullptr, it.first.c_str() });
        }
    }

    template <typename Self, typename M, typename K, typename... A>
    inline void prop_entry_field(const Self& self, const Field<M, K, A...>& field, std::vector<FlatProp>& out) {
        if constexpr (!is_rule_kind<K>::value && !is_ref_kind<K>::value) return;
        else {
            constexpr uint8_t card = card_of<M>::value;
            const auto& value = self.*(field.member);
            if constexpr (card == 0x0) {
                if (value != nullptr) out.push_back({ field.key, value->span, value });
            }
            else if constexpr (card == 0x1) {
                uint32_t index = 0;
                for (const auto& it : value) {
                    if (it != nullptr) out.push_back({ field.key, it->span, it, nullptr, index });
                    index++;
                }
            }
            else if constexpr (card == 0x2) {
                for (const auto& it : value) {
                    if (it.second != nullptr) out.push_back({ field.key, it.second->span, it.second, it.first.c_str() });
                }
            }
        }
    }

    // A ruleset prop holds the case itself: the node the selector mapped is the
    // node of the prop, since the ruleset is no node of its own.
    template <typename Self, typename M, typename U, typename... A>
    inline void prop_entry_field(const Self& self, const Field<M, UnionKind<U>, A...>& field, std::vector<FlatProp>& out) {
        constexpr uint8_t card = card_of<M>::value;
        const auto& value = self.*(field.member);
        const auto push = [&out, &field](const U& it, const uint32_t index, const char* map_key) {
            const ASTNode* node = std::visit([](auto* alt) -> const ASTNode* { return alt; }, it);
            if (node != nullptr) out.push_back({ field.key, node->span, node, map_key, index });
        };
        if constexpr (card == 0x1) {
            uint32_t index = 0;
            for (const auto& it : value) push(it, index++, nullptr);
        }
        else if constexpr (card == 0x2) {
            for (const auto& it : value) push(it.second, FlatProp::NO_INDEX, it.first.c_str());
        }
        else {
            push(value, FlatProp::NO_INDEX, nullptr);
        }
    }

    template <typename Self, typename... F>
    inline void prop_fields(const Self& self, const std::tuple<F...>& fields, std::vector<FlatProp>& out) {
        std::apply([&](const auto&... field) { (prop_entry_field(self, field, out), ...); }, fields);
    }

}

/*
    Generated field macros
*/

// a path of any length: the terms are written as they are read, and it says how many
#define _SMT_P(SIZE, ...) smt::Path{ { __VA_ARGS__ }, SIZE }

// an ast selector of any length, the terms being the names it walks
#define _SMT_A(SIZE, ...) ASTPath{ { __VA_ARGS__ }, SIZE }

#define _SMT_ALT(PATH) smt::Alt{ PATH }
#define _SMT_ALT_SHAPE(PATH, SHAPE, SIZE) smt::Alt{ PATH, SHAPE, SIZE }

#define _SMT_REQ false
#define _SMT_OPT true

#define _SMT_CHECKED true
#define _SMT_UNCHECKED false

#define _SMT_NOKEY _SMT_P(0)

#define _SMT_UNPAREN(...) __VA_ARGS__

#define _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, TYPE, ASTPATH, MAPKEY, LABELS, LABELS_SIZE, ALTS) \
    smt::field<TYPE>(&CLASS::KEY, #KEY, OPTIONAL, CHECK, _SMT_UNPAREN ASTPATH, _SMT_UNPAREN MAPKEY, LABELS, LABELS_SIZE, _SMT_UNPAREN ALTS)

#define _SMT_NO_AST_PATH (_SMT_A(1, nullptr))

#define _SMT_FIELD_TEXT(CLASS, KEY, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::TextKind, (_SMT_NO_AST_PATH), (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_TEXT_MAP(CLASS, KEY, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::TextKind, (_SMT_NO_AST_PATH), (MAPKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_VALUE(CLASS, KEY, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ValueKind, (_SMT_NO_AST_PATH), (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_VALUE_MAP(CLASS, KEY, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ValueKind, (_SMT_NO_AST_PATH), (MAPKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_BOOL(CLASS, KEY, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::BoolKind, (_SMT_NO_AST_PATH), (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_BOOL_MAP(CLASS, KEY, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::BoolKind, (_SMT_NO_AST_PATH), (MAPKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_CHOICE(CLASS, KEY, ENUM, LABELS, LABELS_SIZE, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ChoiceKind<ENUM>, (_SMT_NO_AST_PATH), (_SMT_NOKEY), LABELS, LABELS_SIZE, (__VA_ARGS__))

#define _SMT_FIELD_CHOICE_MAP(CLASS, KEY, ENUM, LABELS, LABELS_SIZE, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ChoiceKind<ENUM>, (_SMT_NO_AST_PATH), (MAPKEY), LABELS, LABELS_SIZE, (__VA_ARGS__))

#define _SMT_FIELD_RULE(CLASS, KEY, RULE, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::RuleKind<RULE>, (_SMT_NO_AST_PATH), (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_RULE_MAP(CLASS, KEY, RULE, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::RuleKind<RULE>, (_SMT_NO_AST_PATH), (MAPKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_REF(CLASS, KEY, AST_PATH, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::RefKind, (AST_PATH), (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

// A ruleset is held as it is, since it is a variant of its rules and not a node
#define _SMT_FIELD_UNION(CLASS, KEY, UNION, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::UnionKind<UNION>, (_SMT_NO_AST_PATH), (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_UNION_MAP(CLASS, KEY, UNION, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::UnionKind<UNION>, (_SMT_NO_AST_PATH), (MAPKEY), nullptr, 0, (__VA_ARGS__))

/*
    Generated node macros
*/

#define _SMT_NODE(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, ASTSource& source): ASTNode(source, span_of(cst)) { \
        if (const char* missing = smt::build_fields(*this, FIELDS, cst, source)) { \
            this->push_error(err::Code::AST_MISSING_PROP, cst.start, cst.end, #NAME, missing); \
            this->push_cst_errors(cst); \
            return; \
        } \
        this->push_cst_errors(cst); \
    } \
    _SMT__NODE_REST(NAME, FIELDS)

#define _SMT_NODE_FAIL(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, ASTSource& source): ASTNode(source, span_of(cst)) { \
        if (!smt::match_fields(cst, FIELDS)) { \
            this->push_error(err::Code::AST_REQUIRED_PROPS, cst.start, cst.end, #NAME); \
            this->push_cst_errors(cst); \
            return; \
        } \
        smt::build_fields(*this, FIELDS, cst, source); \
        this->push_cst_errors(cst); \
    } \
    _SMT__NODE_REST(NAME, FIELDS)

#define _SMT_NODE_CONTINUE(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, ASTSource& source): ASTNode(source, span_of(cst)) { \
        smt::build_fields(*this, FIELDS, cst, source); \
        this->push_cst_errors(cst); \
    } \
    _SMT__NODE_REST(NAME, FIELDS)

/*
    The root node owns the text of the tree and its errors: every other node is
    built from it, and refers to it, so a tree of nodes holds the source once.
    Like any other node, it follows the on-error mode of its language.
*/
#define _SMT_ROOT_NODE(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, std::string input): ASTNode() { \
        this->owner = std::make_shared<ASTSource>(std::move(input)); \
        this->ctx = this->owner.get(); \
        this->span = span_of(cst); \
        if (const char* missing = smt::build_fields(*this, FIELDS, cst, *this->ctx)) { \
            this->push_error(err::Code::AST_MISSING_PROP, cst.start, cst.end, #NAME, missing); \
            this->push_cst_errors(cst); \
            return; \
        } \
        this->push_cst_errors(cst); \
    } \
    _SMT__NODE_REST(NAME, FIELDS)

#define _SMT_ROOT_NODE_FAIL(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, std::string input): ASTNode() { \
        this->owner = std::make_shared<ASTSource>(std::move(input)); \
        this->ctx = this->owner.get(); \
        this->span = span_of(cst); \
        if (!smt::match_fields(cst, FIELDS)) { \
            this->push_error(err::Code::AST_REQUIRED_PROPS, cst.start, cst.end, #NAME); \
            this->push_cst_errors(cst); \
            return; \
        } \
        smt::build_fields(*this, FIELDS, cst, *this->ctx); \
        this->push_cst_errors(cst); \
    } \
    _SMT__NODE_REST(NAME, FIELDS)

#define _SMT_ROOT_NODE_CONTINUE(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, std::string input): ASTNode() { \
        this->owner = std::make_shared<ASTSource>(std::move(input)); \
        this->ctx = this->owner.get(); \
        this->span = span_of(cst); \
        smt::build_fields(*this, FIELDS, cst, *this->ctx); \
        this->push_cst_errors(cst); \
    } \
    _SMT__NODE_REST(NAME, FIELDS)

#define _SMT__NODE_REST(NAME, FIELDS) \
    NAME::~NAME() { smt::free_fields(*this, FIELDS); } \
    const char* NAME::rule() const { return #NAME; } \
    const std::string NAME::to_str() const { \
        std::ostringstream ss; \
        ss << #NAME "{" << std::endl; \
        smt::str_fields(*this, FIELDS, ss); \
        ss << "}"; \
        return ss.str(); \
    } \
    const std::string NAME::to_json() const { \
        std::ostringstream ss; \
        ss << "{\"$\":\"" #NAME "\""; \
        smt::json_fields(*this, FIELDS, ss); \
        json_write_errors(ss, this->errors()); \
        ss << '}'; \
        return ss.str(); \
    } \
    void NAME::collect_children(std::vector<const ASTNode*>& out) const { \
        smt::children_fields(*this, FIELDS, out); \
    } \
    bool NAME::prop_text(const char* key, Text& out) const { \
        return smt::prop_text(*this, FIELDS, key, out); \
    } \
    bool NAME::prop_node(const char* key, const ASTNode*& out) const { \
        return smt::prop_node(*this, FIELDS, key, out); \
    } \
    void NAME::collect_props(std::vector<FlatProp>& out) const { \
        smt::prop_fields(*this, FIELDS, out); \
    }

/*
    Generated ruleset macros

    A ruleset is a variant of its rules, so it is no node: the builder of each one
    lives in `smt::Ruleset`, and a field that holds a ruleset builds it there. A
    case applies its selector to the node the ruleset was given, and the rule is
    built from the node that selector maps. An empty path is that node itself, so
    the case is a default. A case that names a cst selector of its own maps the
    node it was given with it first, and applies its path to what that maps.

    A case that names another ruleset hands it the node, and takes the case that
    ruleset built: the rules of a ruleset are rules of this one too, so the two
    unions hold the same rules, and the case of the inner one is a case of this one.
*/

#define _SMT_CASE(RULE, PATH) \
    if (const CSTNode* _node = select(cst, PATH)) return { new RULE(*_node, source) };

#define _SMT_CASE_CST(RULE, CST_PATH, PATH) \
    if (const CSTNode* _cst = select(cst, CST_PATH)) \
        if (const CSTNode* _node = select(*_cst, PATH)) return { new RULE(*_node, source) };

// A case that names another ruleset: `Union` is the union the ruleset under
// construction builds, and the rules of the inner one are rules of it as well
#define _SMT_CASE_UNION(RULE, PATH) \
    if (const CSTNode* _node = select(cst, PATH)) \
        if (const auto _case = Ruleset<RULE>::build(*_node, source); has_node(_case)) \
            return std::visit([](auto* _alt) -> Union { return _alt; }, _case);

#define _SMT_CASE_UNION_CST(RULE, CST_PATH, PATH) \
    if (const CSTNode* _cst = select(cst, CST_PATH)) \
        if (const CSTNode* _node = select(*_cst, PATH)) \
            if (const auto _case = Ruleset<RULE>::build(*_node, source); has_node(_case)) \
                return std::visit([](auto* _alt) -> Union { return _alt; }, _case);

#define _SMT_UNION(NAME, ...) \
    namespace smt { \
        template <> struct Ruleset<NAME> { \
            /** The union of rules this ruleset builds. */ \
            using Union = NAME; \
            static Union build(const CSTNode& cst, ASTSource& source) { \
                __VA_ARGS__ \
                return {}; \
            } \
        }; \
    }
