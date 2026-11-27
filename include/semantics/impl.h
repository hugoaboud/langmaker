#pragma once

#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <memory>
#include <string>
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
