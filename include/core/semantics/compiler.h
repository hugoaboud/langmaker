#pragma once

#include "schema.h"

#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "langs/gsf.h"

namespace langmaker::semantics {

    /** A group of a rule is named `rule_3` in a selector, and holds no rule of its own. */
    inline bool split_group(const std::string& name, std::string& rule, uint16_t& index) {
        const size_t at = name.rfind('_');
        if (at == std::string::npos || at == 0 || at + 1 >= name.size()) return false;

        const std::string digits = name.substr(at + 1);
        if (digits.find_first_not_of("0123456789") != std::string::npos) return false;

        rule = name.substr(0, at);
        index = (uint16_t) std::stoul(digits);
        return true;
    }

    /**
        Compiles a gsf into the tables a parser reads it by: every term of every
        selector and every prop of every rule takes a place in one list, so a rule, a
        selector and a shaper are a range of them.
    */
    struct Compiler {

        std::vector<Term> terms = {};
        std::vector<Transform> transforms = {};
        std::vector<Prop> props = {};
        std::vector<Rule> rules = {};
        std::vector<Case> cases = {};
        std::vector<Ruleset> rulesets = {};
        std::vector<Shape> shapes = {};
        std::vector<const char*> names = {};

        /** The text of the terms and of the names, kept where a growing list cannot move it. */
        std::deque<std::string> texts = {};

        const char* hold(const std::string& text) {
            texts.push_back(text);
            return texts.back().c_str();
        }

        /** The terms of a selector, and where they start in the list of them. */
        uint32_t selector(const GSF::Selector& selector) {
            const uint32_t from = (uint32_t) terms.size();
            for (const auto& it : selector.terms) {
                if (it.parent) { terms.push_back({ .kind = Term::PARENT }); continue; }
                if (it.rule.empty()) { terms.push_back({ .kind = Term::INDEX, .index = it.index }); continue; }

                std::string rule = "";
                uint16_t index = it.index;
                if (split_group(it.rule, rule, index)) {
                    terms.push_back({ .kind = Term::RULE, .rule = hold(rule), .index = index, .group = true });
                    continue;
                }
                terms.push_back({ .kind = Term::RULE, .rule = hold(it.rule), .index = it.index });
            }
            return from;
        }

        /** The props of a shaper, and where they start in the list of them. */
        uint32_t shape(const GSF::Shaper& shaper) {
            const uint32_t from = (uint32_t) shapes.size();
            // the places are reserved first, so a shaper inside a prop stays below it
            shapes.resize(from + shaper.props.size());

            for (size_t i = 0; i < shaper.props.size(); i++) {
                const auto& [key, ref] = shaper.props[i];
                Shape out = { .key = hold(key) };
                if (ref.index() == 0) {
                    out.from = selector(std::get<GSF::Selector>(ref));
                    out.to = (uint32_t) terms.size();
                }
                else {
                    out.from = shape(*std::get<std::shared_ptr<GSF::Shaper>>(ref));
                    out.to = (uint32_t) shapes.size();
                    out.nested = true;
                }
                shapes[from + i] = out;
            }
            return from;
        }

        /** The names of a path, and where they start in the list of them. */
        uint32_t names_of(const std::vector<std::string>& path) {
            const uint32_t from = (uint32_t) names.size();
            for (const auto& it : path) names.push_back(hold(it));
            return from;
        }

        Transform transform(const GSF::Transform& transform) {
            switch (transform.index()) {
                case 0: {
                    const auto& it = std::get<GSF::TextOfTransform>(transform);
                    return { .kind = Transform::TEXT_OF, .from = selector(it.selector), .to = (uint32_t) terms.size() };
                }
                case 1: {
                    const auto& it = std::get<GSF::ValueOfTransform>(transform);
                    return { .kind = Transform::VALUE_OF, .from = selector(it.selector), .to = (uint32_t) terms.size() };
                }
                case 2: {
                    const auto& it = std::get<GSF::ExistsTransform>(transform);
                    return { .kind = Transform::EXISTS, .from = selector(it.selector), .to = (uint32_t) terms.size() };
                }
                case 3: {
                    const auto& it = std::get<GSF::ChoiceTransform>(transform);
                    return { .kind = Transform::CHOICE, .from = shape(it.shaper), .to = (uint32_t) shapes.size(), .nested = true };
                }
                case 4: {
                    // the rule it names, and the cst node it builds the node of it from
                    const auto& it = std::get<GSF::RuleTransform>(transform);
                    Transform out;
                    out.kind = Transform::RULE;
                    out.name_from = names_of({ it.rule });
                    out.name_to = (uint32_t) names.size();
                    if (it.cst_ref.index() == 0) {
                        out.from = selector(std::get<GSF::Selector>(it.cst_ref));
                        out.to = (uint32_t) terms.size();
                        return out;
                    }
                    out.from = shape(*std::get<std::shared_ptr<GSF::Shaper>>(it.cst_ref));
                    out.to = (uint32_t) shapes.size();
                    out.nested = true;
                    return out;
                }
                case 5: {
                    // the path of the reference, and the text it is written with
                    const auto& it = std::get<GSF::RefTransform>(transform);
                    Transform out;
                    out.kind = Transform::REF;
                    out.name_from = names_of(it.path);
                    out.name_to = (uint32_t) names.size();
                    out.from = selector(it.selector);
                    out.to = (uint32_t) terms.size();
                    return out;
                }
            }
            return {};
        }

        Prop prop(const std::string& key, const GSF::Prop& prop) {
            Prop out;
            out.key = hold(key);
            out.cardinality = prop.cardinality == GSF::Prop::LIST ? Prop::LIST
                : prop.cardinality == GSF::Prop::MAP ? Prop::MAP
                : Prop::SINGLE;
            out.optional = prop.optional;

            // a map reads the key of each entry with a selector of its own
            if (prop.map_selector.has_value()) {
                out.key_from = selector(*prop.map_selector);
                out.key_to = (uint32_t) terms.size();
            }

            out.from = (uint32_t) transforms.size();
            for (const auto& it : prop.variant.transforms) transforms.push_back(transform(it));
            out.to = (uint32_t) transforms.size();
            return out;
        }

        /** A rule, and where its props start in the list of them. */
        uint32_t rule(const GSF::Rule& rule) {
            const uint32_t from = (uint32_t) props.size();
            for (const auto& [key, one] : rule.props) props.push_back(prop(key, one));
            rules.push_back({ .name = hold(rule.name), .from = from, .to = (uint32_t) props.size() });
            return (uint32_t) rules.size() - 1;
        }

        /** A ruleset, and where its cases start in the list of them. */
        uint32_t ruleset(const GSF::Ruleset& ruleset) {
            const uint32_t from = (uint32_t) cases.size();
            for (const auto& it : ruleset.rules) {
                Case item = {};
                item.name = hold(it.name);
                item.cst_from = selector(it.cst_selector);
                item.cst_to = (uint32_t) terms.size();
                item.from = selector(it.selector);
                item.to = (uint32_t) terms.size();
                cases.push_back(item);
            }
            rulesets.push_back({ .name = hold(ruleset.name), .from = from, .to = (uint32_t) cases.size() });
            return (uint32_t) rulesets.size() - 1;
        }

        /** Compiles every rule, every ruleset, and the props and terms they hold. */
        Grammar compile(const GSF::Grammar& grammar) {
            names.push_back("");
            texts.push_back("");

            for (const auto& item : grammar.rules) {
                if (item.index() == 0) rule(std::get<GSF::Rule>(item));
                else ruleset(std::get<GSF::Ruleset>(item));
            }

            const uint32_t root = grammar.root.has_value() ? rule(*grammar.root) : 0xFFFFFFFF;

            return {
                .terms = terms.data(),
                .transforms = transforms.data(),
                .props = props.data(),
                .rules = rules.data(),
                .cases = cases.data(),
                .rulesets = rulesets.data(),
                .shapes = shapes.data(),
                .names = names.data(),
                .rule_count = (uint32_t) rules.size(),
                .ruleset_count = (uint32_t) rulesets.size(),
                .root = root == 0xFFFFFFFF ? nullptr : rules.data() + root
            };
        }
    };

    /** A gsf compiled, and the tables it is read by: it lives as long as they do. */
    struct Compiled {

        Compiler compiler;
        Grammar grammar = {};
        GSF::Grammar gsf = {};

        Compiled(GSF::Grammar read): gsf(std::move(read)) {
            this->grammar = compiler.compile(this->gsf);
        }

        Compiled(const Compiled&) = delete;
        Compiled& operator=(const Compiled&) = delete;

        operator const Grammar&() const { return this->grammar; }
    };

    /** Compiles the ast of a gsf document into the tables a parser reads it by. */
    inline Compiled compile(GSF::Grammar grammar) {
        return Compiled(std::move(grammar));
    }
}
