#pragma once

#include "schema.h"

#include <cstdint>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "gsf.h"

/*
    Semantics : Compiler

    Reads the ast of a gsf, which the generated parser of `gsf.gsf` builds out of the cst
    of a document, and writes the tables a parser of it reads: every term of every selector
    and every prop of every rule takes a place in one list, so a rule, a selector and a
    shaper are a range of them.
*/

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

        /** The document the ast was read of: every text of it is a place in this one. */
        std::string input = {};

        const char* hold(const std::string& text) {
            texts.push_back(text);
            return texts.back().c_str();
        }

        /** The text a place of the ast holds. */
        const char* text_of(const AST::Data& data) {
            return hold(data.text(this->input));
        }

        bool given(const AST::Data& data) const {
            return data.end > data.start;
        }

        /** Whether a flag of the ast stands: a flag which was not written is not one. */
        bool flag_of(const AST::Data& data) const {
            return data.kind == AST::Data::BOOLEAN && data.value.boolean;
        }

        /** The occurrence a step names, which is the first of them when none is written. */
        uint16_t index_of(const gsf::Step& step) const {
            return this->given(step.index) ? (uint16_t) step.index.value.number : (uint16_t) 0;
        }

        /** The terms of a selector, and where they start in the list of them. */
        uint32_t selector(const gsf::Selector& selector) {
            const uint32_t from = (uint32_t) terms.size();

            for (const gsf::Step* one : selector.steps) {
                if (one == nullptr) continue;

                if (one->kind == gsf::Step::Kind::PARENT) {
                    terms.push_back({ .kind = Term::PARENT });
                    continue;
                }
                // `$` reads the node the step before it read, which a selector of an
                // alternative reads as a fallback
                if (one->kind == gsf::Step::Kind::SELF) {
                    terms.push_back({ .kind = Term::SELF });
                    continue;
                }
                if (one->kind == gsf::Step::Kind::INDEX) {
                    terms.push_back({ .kind = Term::INDEX, .index = this->index_of(*one) });
                    continue;
                }

                // `rule_3` is the group a rule writes as its fourth term, and no rule at all
                std::string rule = "";
                uint16_t index = this->index_of(*one);
                if (split_group(one->rule.text(this->input), rule, index)) {
                    terms.push_back({ .kind = Term::RULE, .rule = hold(rule), .index = index, .group = true });
                    continue;
                }
                terms.push_back({ .kind = Term::RULE, .rule = this->text_of(one->rule), .index = index });
            }
            return from;
        }

        /**
            The alternatives of a cst which are selectors, as the terms of them, and where they
            start: a term separates one alternative from the next, and the first one which reads
            something is the one a prop is filled with.
        */
        uint32_t selectors_of(const gsf::Cst& cst) {
            const uint32_t from = (uint32_t) terms.size();

            bool first = true;
            for (const gsf::Selector* one : cst.selectors) {
                if (one == nullptr) continue;
                if (!first) terms.push_back({ .kind = Term::ALTERNATIVE });
                first = false;
                this->selector(*one);
            }

            return from;
        }

        /** What a cst of the ast reads: the terms of the selectors of it, or the props of a shaper. */
        void cst_of(const gsf::Cst& cst, uint32_t& from, uint32_t& to, bool& nested) {
            if (cst.shaper != nullptr) {
                from = this->shape(*cst.shaper);
                to = (uint32_t) shapes.size();
                nested = true;
                return;
            }
            from = this->selectors_of(cst);
            to = (uint32_t) terms.size();
        }

        /** The props of a shaper, and where they start in the list of them. */
        uint32_t shape(const gsf::Shaper& shaper) {
            const uint32_t from = (uint32_t) shapes.size();
            // the places are reserved first, so a shaper inside an entry stays below it
            shapes.resize(from + shaper.entries.size());

            for (size_t i = 0; i < shaper.entries.size(); i++) {
                const gsf::Entry* one = shaper.entries[i];
                if (one == nullptr) continue;

                Shape out = { .key = this->text_of(one->key) };
                if (one->cst != nullptr) this->cst_of(*one->cst, out.from, out.to, out.nested);
                shapes[from + i] = out;
            }
            return from;
        }

        /** The names of a path, and where they start in the list of them. */
        uint32_t names_of(const std::vector<AST::Data>& path) {
            const uint32_t from = (uint32_t) names.size();
            for (const auto& it : path) names.push_back(this->text_of(it));
            return from;
        }

        /** The path of a reference, interned as one name: the rule it names, and the prop of
            that rule a name of a node is read of, written `Type.prop`. */
        uint32_t path_of(const std::vector<AST::Data>& path) {
            std::string held = {};

            for (const auto& it : path) {
                const std::string name = this->text_of(it);
                if (name.empty()) continue;
                held += (held.empty() ? "" : ".") + name;
            }

            const uint32_t at = (uint32_t) names.size();
            names.push_back(this->hold(held));
            return at;
        }

        Transform transform(const gsf::Transform& transform) {
            Transform out = {};

            switch (transform.kind) {
                case gsf::Transform::Kind::TEXT_OF:
                case gsf::Transform::Kind::VALUE_OF:
                case gsf::Transform::Kind::EXISTS: {
                    out.kind = transform.kind == gsf::Transform::Kind::VALUE_OF ? Transform::VALUE_OF
                        : transform.kind == gsf::Transform::Kind::EXISTS ? Transform::EXISTS
                        : Transform::TEXT_OF;
                    if (transform.cst != nullptr) this->cst_of(*transform.cst, out.from, out.to, out.nested);
                    return out;
                }
                case gsf::Transform::Kind::ENUM: {
                    // the branches of an enum are the entries of a shaper, unless it names
                    // one selector, which is then the one branch it holds
                    out.kind = Transform::ENUM;
                    out.nested = true;
                    if (transform.cst != nullptr && transform.cst->shaper != nullptr) {
                        out.from = this->shape(*transform.cst->shaper);
                        out.to = (uint32_t) shapes.size();
                        return out;
                    }

                    Shape held = { .key = hold("value") };
                    if (transform.cst != nullptr) this->cst_of(*transform.cst, held.from, held.to, held.nested);
                    out.from = (uint32_t) shapes.size();
                    shapes.push_back(held);
                    out.to = (uint32_t) shapes.size();
                    return out;
                }
                case gsf::Transform::Kind::NODE: {
                    // the rule it builds, and the cst node it builds the node of it from
                    out.kind = Transform::RULE;
                    out.name_from = this->names_of({ transform.rule });
                    out.name_to = (uint32_t) names.size();
                    if (transform.cst != nullptr) this->cst_of(*transform.cst, out.from, out.to, out.nested);
                    return out;
                }
                case gsf::Transform::Kind::REFERENCE: {
                    // the path of the reference, as one name: the rule it names, and the prop
                    // of that rule a name of a node is read of, which an ast says of it
                    out.kind = Transform::REF;
                    out.name_from = this->path_of(transform.path == nullptr ? std::vector<AST::Data>() : transform.path->names);
                    out.name_to = out.name_from + 1;
                    if (transform.cst != nullptr) this->cst_of(*transform.cst, out.from, out.to, out.nested);
                    return out;
                }
            }
            return out;
        }

        Prop prop(const gsf::Prop& prop) {
            Prop out = {};
            out.key = this->text_of(prop.key);
            out.cardinality = prop.cardinality == gsf::Prop::Cardinality::LIST ? Prop::LIST
                : prop.cardinality == gsf::Prop::Cardinality::MAP ? Prop::MAP
                : Prop::SINGLE;
            out.optional = this->flag_of(prop.optional);

            // a map reads the key of each entry with a selector of its own
            if (prop.key_selector != nullptr) {
                out.key_from = this->selector(*prop.key_selector);
                out.key_to = (uint32_t) terms.size();
            }

            out.from = (uint32_t) transforms.size();
            if (prop.variant != nullptr) {
                for (const gsf::Transform* one : prop.variant->transforms) {
                    if (one == nullptr) continue;
                    transforms.push_back(this->transform(*one));
                }
            }
            out.to = (uint32_t) transforms.size();
            return out;
        }

        /** A rule, and where its props start in the list of them. */
        uint32_t rule(const gsf::Rule& rule) {
            const uint32_t from = (uint32_t) props.size();
            for (const gsf::Prop* one : rule.props) {
                if (one == nullptr) continue;
                props.push_back(this->prop(*one));
            }
            rules.push_back({ .name = this->text_of(rule.name), .from = from, .to = (uint32_t) props.size() });
            return (uint32_t) rules.size() - 1;
        }

        /** A ruleset, and where its cases start in the list of them. */
        uint32_t ruleset(const gsf::Ruleset& ruleset) {
            const uint32_t from = (uint32_t) cases.size();

            for (const gsf::Case* one : ruleset.cases) {
                if (one == nullptr) continue;

                Case item = {};
                item.name = this->text_of(one->name);
                if (one->mapped != nullptr && one->mapped->shaper == nullptr) {
                    item.cst_from = this->selectors_of(*one->mapped);
                    item.cst_to = (uint32_t) terms.size();
                }
                if (one->read != nullptr && one->read->shaper == nullptr) {
                    item.from = this->selectors_of(*one->read);
                    item.to = (uint32_t) terms.size();
                }
                cases.push_back(item);
            }
            rulesets.push_back({ .name = this->text_of(ruleset.name), .from = from, .to = (uint32_t) cases.size() });
            return (uint32_t) rulesets.size() - 1;
        }

        /** Compiles every rule, every ruleset, and the props and terms they hold. */
        Grammar compile(const gsf::Grammar& grammar) {
            // the first name and the first text are the ones of nothing, which a prop
            // without a name of its own reads
            names.push_back("");
            texts.push_back("");

            // the root rule of the gsf is the one written between brackets, and it is
            // compiled after the others, as the document it reads is built from it
            const gsf::Rule* root = nullptr;
            for (const gsf::Rule* one : grammar.rules) {
                if (one == nullptr) continue;
                if (this->flag_of(one->is_root)) {
                    if (root == nullptr) root = one;
                    continue;
                }
                rule(*one);
            }
            for (const gsf::Ruleset* one : grammar.rulesets) {
                if (one != nullptr) ruleset(*one);
            }

            const uint32_t at = root == nullptr ? 0xFFFFFFFF : rule(*root);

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
                .root = at == 0xFFFFFFFF ? nullptr : rules.data() + at
            };
        }
    };

    /** A gsf compiled, and the tables it is read by: it lives as long as they do. */
    struct Compiled {

        Compiler compiler;
        Grammar grammar = {};

        /** The ast the gsf was written as, and the document it was read of. */
        gsf::Grammar gsf = {};
        std::string input = {};

        Compiled(gsf::Grammar read, std::string input): gsf(read), input(std::move(input)) {
            this->compiler.input = this->input;
            this->grammar = this->compiler.compile(this->gsf);
        }

        Compiled(const Compiled&) = delete;
        Compiled& operator=(const Compiled&) = delete;

        operator const Grammar&() const { return this->grammar; }
    };

    /** Compiles the ast of a gsf document into the tables a parser reads it by. */
    inline Compiled compile(gsf::Grammar grammar, std::string input) {
        return Compiled(grammar, std::move(input));
    }
}
