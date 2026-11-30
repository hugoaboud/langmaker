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

    inline const CSTNode* select(const CSTNode& cst, const Term& term) {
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

    inline std::vector<const CSTNode*> select_all(const CSTNode& cst, std::initializer_list<Term> path) {
        std::vector<const CSTNode*> res;
        if (path.size() == 0) return res;
        const CSTNode* node = &cst;
        for (size_t i = 0; i < path.size()-1; i++) {
            node = select(*node, *(path.begin()+i));
            if (node == nullptr) return res;
        }
        const Term& last = *(path.end()-1);
        uint16_t index = last.index;
        for (const auto& it : node->children) {
            if (!matches(it, last)) continue;
            if (last.rule != nullptr && index > 0) {
                index--;
                continue;
            }
            res.push_back(&it);
        }
        return res;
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
    inline T* rule(const CSTNode& cst, std::initializer_list<Term> path, const std::string& input) {
        const CSTNode* node = select(cst, path);
        return node == nullptr ? nullptr : new T(*node, input);
    }

    template <typename T>
    inline T* rule_shape(CSTNode&& cst, const std::string& input) {
        auto node = std::make_shared<CSTNode>(std::move(cst));
        T* res = new T(*node, input);
        res->cst_owner = node;
        return res;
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
    smt::rule<T>(NODE, { __VA_ARGS__ }, input)

#define _SMT_RULE_SHAPE(NODE, T, ...) \
    smt::rule_shape<T>(smt::shape(NODE, { __VA_ARGS__ }), input)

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

    struct Path {
        Term terms[8];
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
        std::vector<const CSTNode*> res;
        if (path.size == 0) return res;
        const CSTNode* node = &cst;
        for (uint8_t i = 0; i < path.size-1; i++) {
            node = select(*node, path.terms[i]);
            if (node == nullptr) return res;
        }
        const Term& last = path.terms[path.size-1];
        uint16_t index = last.index;
        for (const auto& it : node->children) {
            if (!matches(it, last)) continue;
            if (last.rule != nullptr && index > 0) {
                index--;
                continue;
            }
            res.push_back(&it);
        }
        return res;
    }

    /*
        Kind of value a generated field holds
    */

    struct TextKind { using type = std::string; };
    struct ValueKind { using type = int; };
    struct BoolKind { using type = bool; };
    template <typename E> struct ChoiceKind { using type = E; };
    template <typename T> struct RuleKind { using type = T*; };

    template <typename K> struct is_rule_kind : std::false_type {};
    template <typename T> struct is_rule_kind<RuleKind<T>> : std::true_type {};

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

    template <typename M, typename K>
    struct Field {
        M member;
        const char* key;
        bool optional;
        bool check;
        Path map_key;
        std::array<Alt, 4> alts;
        uint8_t alt_count;
        const char* const* labels = nullptr;
        uint16_t labels_size = 0;
    };

    constexpr uint8_t alt_count(std::initializer_list<Alt> alts) {
        return (uint8_t) alts.size();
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

    template <typename M, typename K>
    inline typename K::type take(const Field<M, K>& field, const Alt& alt, const CSTNode& node, const std::string& input, uint8_t index);

    template <typename M>
    inline std::string take(const Field<M, TextKind>&, const Alt&, const CSTNode& node, const std::string& input, uint8_t) {
        return node.text(input);
    }

    template <typename M>
    inline int take(const Field<M, ValueKind>&, const Alt&, const CSTNode& node, const std::string& input, uint8_t) {
        return std::atoi(node.text(input).c_str());
    }

    template <typename M>
    inline bool take(const Field<M, BoolKind>&, const Alt&, const CSTNode&, const std::string&, uint8_t) {
        return true;
    }

    template <typename M, typename E>
    inline E take(const Field<M, ChoiceKind<E>>&, const Alt&, const CSTNode&, const std::string&, uint8_t index) {
        return (E) index;
    }

    template <typename M, typename T>
    inline T* take(const Field<M, RuleKind<T>>&, const Alt& alt, const CSTNode& node, const std::string& input, uint8_t) {
        if (alt.shape == nullptr) return new T(node, input);
        auto owned = std::make_shared<CSTNode>(shape(node, alt.shape, alt.shape_size));
        T* res = new T(*owned, input);
        res->cst_owner = owned;
        return res;
    }

    /*
        Field builders
    */

    template <typename Self, typename M, typename K>
    inline bool build_field(Self& self, const Field<M, K>& field, const CSTNode& cst, const std::string& input) {
        constexpr uint8_t card = card_of<M>::value;

        if constexpr (card == 0x1) {
            if (field.alt_count == 0) return false;
            const Alt& alt = field.alts[0];
            auto& value = self.*(field.member);
            for (const CSTNode* node : select_all(cst, alt.path)) {
                value.push_back(take(field, alt, *node, input, 0));
            }
            return true;
        }
        else if constexpr (card == 0x2) {
            if (field.alt_count == 0) return false;
            const Alt& alt = field.alts[0];
            auto& value = self.*(field.member);
            for (const CSTNode* node : select_all(cst, alt.path)) {
                const CSTNode* key = select(*node, field.map_key);
                if (key == nullptr) continue;
                value[key->text(input)] = take(field, alt, *node, input, 0);
            }
            return true;
        }
        else {
            for (uint8_t i = 0; i < field.alt_count; i++) {
                const CSTNode* node = select(cst, field.alts[i].path);
                if (node == nullptr) continue;
                self.*(field.member) = take(field, field.alts[i], *node, input, i);
                return true;
            }
            return false;
        }
    }

    template <typename Self, typename... F>
    inline const char* build_fields(Self& self, const std::tuple<F...>& fields, const CSTNode& cst, const std::string& input) {
        const char* missing = nullptr;
        std::apply([&](const auto&... field) {
            auto step = [&](const auto& f) {
                if (missing != nullptr) return;
                if (build_field(self, f, cst, input)) return;
                if (f.optional || !f.check) return;
                missing = f.key;
            };
            (step(field), ...);
        }, fields);
        return missing;
    }

    template <typename M, typename K>
    inline bool match_field(const Field<M, K>& field, const CSTNode& cst) {
        if (field.optional || !field.check) return true;
        constexpr uint8_t card = card_of<M>::value;

        if constexpr (card == 0x1 || card == 0x2) {
            if (field.alt_count == 0) return true;
            return select_all(cst, field.alts[0].path).size() > 0;
        }
        else {
            for (uint8_t i = 0; i < field.alt_count; i++) {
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

    template <typename Self, typename M, typename K>
    inline void free_field(Self& self, const Field<M, K>& field) {
        if constexpr (is_rule_kind<K>::value) {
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

    template <typename Self, typename... F>
    inline void free_fields(Self& self, const std::tuple<F...>& fields) {
        std::apply([&](const auto&... field) { (free_field(self, field), ...); }, fields);
    }

    /*
        Field printers
    */

    template <typename M>
    inline void print_value(std::ostringstream& ss, const Field<M, TextKind>&, const std::string& value) {
        ss << '\'' << value << '\'';
    }

    template <typename M>
    inline void print_value(std::ostringstream& ss, const Field<M, ValueKind>&, int value) {
        ss << value;
    }

    template <typename M>
    inline void print_value(std::ostringstream& ss, const Field<M, BoolKind>&, bool value) {
        ss << (value ? "true" : "false");
    }

    template <typename M, typename E>
    inline void print_value(std::ostringstream& ss, const Field<M, ChoiceKind<E>>& field, E value) {
        ss << field.labels[(size_t) value];
    }

    template <typename M, typename T>
    inline void print_value(std::ostringstream& ss, const Field<M, RuleKind<T>>&, T* value) {
        ss << (value != nullptr ? pad(value->to_str()) : "");
    }

    template <typename Self, typename M, typename K>
    inline void str_field(const Self& self, const Field<M, K>& field, std::ostringstream& ss) {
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

    template <typename M>
    inline void json_value(std::ostringstream& ss, const Field<M, TextKind>&, const std::string& value) {
        ss << '"' << json_escape(value) << '"';
    }

    template <typename M>
    inline void json_value(std::ostringstream& ss, const Field<M, ValueKind>&, int value) {
        ss << value;
    }

    template <typename M>
    inline void json_value(std::ostringstream& ss, const Field<M, BoolKind>&, bool value) {
        ss << (value ? "true" : "false");
    }

    template <typename M, typename E>
    inline void json_value(std::ostringstream& ss, const Field<M, ChoiceKind<E>>& field, E value) {
        ss << '"' << field.labels[(size_t) value] << '"';
    }

    template <typename M, typename T>
    inline void json_value(std::ostringstream& ss, const Field<M, RuleKind<T>>&, T* value) {
        ss << (value != nullptr ? value->to_json() : std::string("null"));
    }

    template <typename Self, typename M, typename K>
    inline void json_field(const Self& self, const Field<M, K>& field, std::ostringstream& ss) {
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

    template <typename Self, typename M, typename K>
    inline void error_field(const Self& self, const Field<M, K>& field, std::vector<ASTError>& out) {
        if constexpr (is_rule_kind<K>::value) {
            constexpr uint8_t card = card_of<M>::value;
            const auto& value = self.*(field.member);
            if constexpr (card == 0x1) {
                for (const auto& it : value) if (it != nullptr) it->collect_errors(out);
            }
            else if constexpr (card == 0x2) {
                for (const auto& it : value) if (it.second != nullptr) it.second->collect_errors(out);
            }
            else {
                if (value != nullptr) value->collect_errors(out);
            }
        }
    }

    template <typename Self, typename... F>
    inline void errors_fields(const Self& self, const std::tuple<F...>& fields, std::vector<ASTError>& out) {
        std::apply([&](const auto&... field) { (error_field(self, field, out), ...); }, fields);
    }

    template <typename Self, typename M, typename K>
    inline void node_field(const Self& self, const Field<M, K>& field, std::vector<const ASTNode*>& out) {
        if constexpr (is_rule_kind<K>::value) {
            constexpr uint8_t card = card_of<M>::value;
            const auto& value = self.*(field.member);
            if constexpr (card == 0x1) {
                for (const auto& it : value) if (it != nullptr) it->collect_nodes(out);
            }
            else if constexpr (card == 0x2) {
                for (const auto& it : value) if (it.second != nullptr) it.second->collect_nodes(out);
            }
            else {
                if (value != nullptr) value->collect_nodes(out);
            }
        }
    }

    template <typename Self, typename... F>
    inline void nodes_fields(const Self& self, const std::tuple<F...>& fields, std::vector<const ASTNode*>& out) {
        std::apply([&](const auto&... field) { (node_field(self, field, out), ...); }, fields);
    }

    /*
        Unions
    */

    template <typename T, typename Node, typename... F>
    inline void try_bind(Node& self, const CSTNode& cst, const std::string& input, const std::tuple<F...>& fields, bool& matched) {
        if (matched) return;
        if (!match_fields(cst, fields)) return;
        self.node = new T(cst, input);
        matched = true;
    }

    template <typename Node>
    inline void free_variant(Node& self) {
        std::visit([](auto&& it) { delete it; }, self.node);
    }

}

/*
    Generated field macros
*/

#define _SMT_P0() smt::Path{ {}, 0 }
#define _SMT_P1(RULE, INDEX) smt::Path{ { {RULE, INDEX} }, 1 }
#define _SMT_P2(R1, I1, R2, I2) smt::Path{ { {R1, I1}, {R2, I2} }, 2 }
#define _SMT_P3(R1, I1, R2, I2, R3, I3) smt::Path{ { {R1, I1}, {R2, I2}, {R3, I3} }, 3 }

#define _SMT_ALT(PATH) smt::Alt{ PATH }
#define _SMT_ALT_SHAPE(PATH, SHAPE, SIZE) smt::Alt{ PATH, SHAPE, SIZE }

#define _SMT_REQ false
#define _SMT_OPT true

#define _SMT_CHECKED true
#define _SMT_UNCHECKED false

#define _SMT_NOKEY smt::Path{ {}, 0 }

#define _SMT_UNPAREN(...) __VA_ARGS__

#define _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, TYPE, MAPKEY, LABELS, LABELS_SIZE, ALTS) \
    smt::Field<decltype(&CLASS::KEY), TYPE>{ \
        .member = &CLASS::KEY, \
        .key = #KEY, \
        .optional = OPTIONAL, \
        .check = CHECK, \
        .map_key = _SMT_UNPAREN MAPKEY, \
        .alts = { _SMT_UNPAREN ALTS }, \
        .alt_count = smt::alt_count({ _SMT_UNPAREN ALTS }), \
        .labels = LABELS, \
        .labels_size = LABELS_SIZE \
    }

#define _SMT_FIELD_TEXT(CLASS, KEY, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::TextKind, (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_TEXT_MAP(CLASS, KEY, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::TextKind, (MAPKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_VALUE(CLASS, KEY, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ValueKind, (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_VALUE_MAP(CLASS, KEY, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ValueKind, (MAPKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_BOOL(CLASS, KEY, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::BoolKind, (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_BOOL_MAP(CLASS, KEY, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::BoolKind, (MAPKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_CHOICE(CLASS, KEY, ENUM, LABELS, LABELS_SIZE, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ChoiceKind<ENUM>, (_SMT_NOKEY), LABELS, LABELS_SIZE, (__VA_ARGS__))

#define _SMT_FIELD_CHOICE_MAP(CLASS, KEY, ENUM, LABELS, LABELS_SIZE, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::ChoiceKind<ENUM>, (MAPKEY), LABELS, LABELS_SIZE, (__VA_ARGS__))

#define _SMT_FIELD_RULE(CLASS, KEY, RULE, OPTIONAL, CHECK, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::RuleKind<RULE>, (_SMT_NOKEY), nullptr, 0, (__VA_ARGS__))

#define _SMT_FIELD_RULE_MAP(CLASS, KEY, RULE, OPTIONAL, CHECK, MAPKEY, ...) \
    _SMT__FIELD(CLASS, KEY, OPTIONAL, CHECK, smt::RuleKind<RULE>, (MAPKEY), nullptr, 0, (__VA_ARGS__))

/*
    Generated node macros
*/

#define _SMT_NODE(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, const std::string& input): ASTNode(cst) { \
        if (const char* missing = smt::build_fields(*this, FIELDS, cst, input)) { \
            ast_error(this->errors, cst.start, std::string(#NAME) + "." + missing + ": no match"); \
            return; \
        } \
    } \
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
        json_write_errors(ss, this->errors); \
        ss << '}'; \
        return ss.str(); \
    } \
    void NAME::collect_errors(std::vector<ASTError>& out) const { \
        ASTNode::collect_errors(out); \
        smt::errors_fields(*this, FIELDS, out); \
    } \
    void NAME::collect_nodes(std::vector<const ASTNode*>& out) const { \
        ASTNode::collect_nodes(out); \
        smt::nodes_fields(*this, FIELDS, out); \
    }

#define _SMT_NODE_FAIL(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, const std::string& input): ASTNode(cst) { \
        if (!smt::match_fields(cst, FIELDS)) { \
            ast_error(this->errors, cst.start, #NAME ": required props did not resolve"); \
            return; \
        } \
        smt::build_fields(*this, FIELDS, cst, input); \
    } \
    _SMT__NODE_REST(NAME, FIELDS)

#define _SMT_NODE_CONTINUE(NAME, FIELDS) \
    NAME::NAME(const CSTNode& cst, const std::string& input): ASTNode(cst) { \
        smt::build_fields(*this, FIELDS, cst, input); \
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
        json_write_errors(ss, this->errors); \
        ss << '}'; \
        return ss.str(); \
    } \
    void NAME::collect_errors(std::vector<ASTError>& out) const { \
        ASTNode::collect_errors(out); \
        smt::errors_fields(*this, FIELDS, out); \
    } \
    void NAME::collect_nodes(std::vector<const ASTNode*>& out) const { \
        ASTNode::collect_nodes(out); \
        smt::nodes_fields(*this, FIELDS, out); \
    }

#define _SMT_CASE(RULE, FIELDS) smt::try_bind<RULE>(*this, cst, input, FIELDS, _matched);

#define _SMT_UNION(NAME, ...) \
    NAME::NAME(const CSTNode& cst, const std::string& input): ASTNode(cst) { \
        bool _matched = false; \
        __VA_ARGS__ \
    } \
    NAME::~NAME() { smt::free_variant(*this); } \
    const char* NAME::rule() const { return #NAME; } \
    const std::string NAME::to_str() const { \
        return std::visit([](auto&& it) -> std::string { return it != nullptr ? it->to_str() : std::string(""); }, this->node); \
    } \
    const std::string NAME::to_json() const { \
        std::ostringstream ss; \
        ss << "{\"$\":\"" #NAME "\""; \
        ss << ",\"node\":" << std::visit([](auto&& it) -> std::string { return it != nullptr ? it->to_json() : std::string("null"); }, this->node); \
        json_write_errors(ss, this->errors); \
        ss << '}'; \
        return ss.str(); \
    } \
    void NAME::collect_errors(std::vector<ASTError>& out) const { \
        ASTNode::collect_errors(out); \
        std::visit([&out](auto&& it) { if (it != nullptr) it->collect_errors(out); }, this->node); \
    } \
    void NAME::collect_nodes(std::vector<const ASTNode*>& out) const { \
        ASTNode::collect_nodes(out); \
        std::visit([&out](auto&& it) { if (it != nullptr) it->collect_nodes(out); }, this->node); \
    }
