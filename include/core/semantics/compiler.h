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
        std::vector<AstTerm> ast_terms = {};
        std::vector<AstCondition> conditions = {};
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
            start: a term separates one alternative from the next, and every one which reads
            something fills the prop, which a prop of one node is filled by the first of them.
        */
        uint32_t selectors_of(const gsf::CST& cst) {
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
        void cst_of(const gsf::CST& cst, uint32_t& from, uint32_t& to, bool& nested) {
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

        /** The text of a text of an ast expression, without the quotes it is written between. */
        static std::string unquoted(const std::string& text) {
            if (text.size() < 2) return "";
            return text.substr(1, text.size() - 2);
        }

        /** A term of the path of an ast expression: the parent of a node, any parent of it,
            the node itself, or a prop of it. */
        AstTerm ast_term(const gsf::AstStep& step) {
            AstTerm out = {};

            switch (step.kind) {
                case gsf::AstStep::Kind::ANY_PARENT: out.kind = AstTerm::ANCESTOR; return out;
                case gsf::AstStep::Kind::PARENT: out.kind = AstTerm::PARENT; return out;
                case gsf::AstStep::Kind::SELF: out.kind = AstTerm::SELF; return out;
                case gsf::AstStep::Kind::KEY:
                    out.kind = AstTerm::PROP;
                    out.key = this->given(step.key) ? this->text_of(step.key) : "";
                    return out;
            }
            return out;
        }

        /** A comparison of an ast expression: the path it reads, the operator of it, and the
            rule or the text the path is compared to. */
        AstCondition ast_test(const gsf::Test& test) {
            AstCondition out = {};
            out.kind = AstCondition::TEST;
            out.op = test.op == gsf::Test::Op::NEQ ? AstCondition::NEQ : AstCondition::EQ;

            // what the path is compared to: a rule of the ast, or a text between quotes
            if (this->given(test.rule)) {
                out.right = AstCondition::RULE;
                out.value = this->text_of(test.rule);
            }
            else if (test.cst != nullptr) {
                out.right = AstCondition::CST;
                bool nested = false;
                this->cst_of(*test.cst, out.cst_from, out.cst_to, nested);
            }
            else if (this->given(test.option)) {
                out.right = AstCondition::ENUM;
                out.value = this->text_of(test.option);
            }
            else {
                out.right = AstCondition::TEXT;
                out.value = hold(this->unquoted(this->given(test.text) ? test.text.text(this->input) : std::string()));
            }

            out.from = (uint32_t) ast_terms.size();
            for (const gsf::AstStep* one : test.steps) {
                if (one == nullptr) continue;
                ast_terms.push_back(this->ast_term(*one));
            }
            out.to = (uint32_t) ast_terms.size();
            return out;
        }

        /** The path of an ast expression, which is true when it reads anything at all. */
        AstCondition ast_path(const gsf::AstPath& path) {
            AstCondition out = {};
            out.kind = AstCondition::EXISTS;

            out.from = (uint32_t) ast_terms.size();
            for (const gsf::AstStep* one : path.steps) {
                if (one == nullptr) continue;
                ast_terms.push_back(this->ast_term(*one));
            }
            out.to = (uint32_t) ast_terms.size();
            return out;
        }

        /** The text of an ast expression, as a reader of a reference is told what it names. */
        const char* ast_text(const gsf::Expression& expression) {
            const uint32_t from = expression.start;
            const uint32_t to = expression.end < this->input.size() ? expression.end : (uint32_t) this->input.size();
            if (to <= from) return this->hold("");

            std::string text = this->input.substr(from, to - from);
            const size_t first = text.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) return this->hold("");
            const size_t last = text.find_last_not_of(" \t\r\n");
            return this->hold(text.substr(first, last - first + 1));
        }

        /**
            The conditions of an ast expression, in the order they are read: a comparison is read
            where it is written, and the operator after it once the comparisons around it are, so
            a group is read where it stands.
        */
        void expression(const gsf::Expression& expression) {
            // the operators written but not yet read: `and` and `or` hold the same precedence,
            // so an operator reads the ones written before it, which is reading from the left
            std::vector<AstCondition> operators = {};

            for (const gsf::Item* one : expression.items) {
                if (one == nullptr) continue;

                switch (one->kind) {
                    case gsf::Item::Kind::GROUP: if (one->group != nullptr) this->expression(*one->group); break;
                    case gsf::Item::Kind::AND:
                    case gsf::Item::Kind::OR: {
                        while (!operators.empty()) {
                            conditions.push_back(operators.back());
                            operators.pop_back();
                        }
                        operators.push_back({ .kind = one->kind == gsf::Item::Kind::AND ? AstCondition::AND : AstCondition::OR });
                        break;
                    }
                    case gsf::Item::Kind::TEST: if (one->test != nullptr) conditions.push_back(this->ast_test(*one->test)); break;
                    case gsf::Item::Kind::PATH: if (one->path != nullptr) conditions.push_back(this->ast_path(*one->path)); break;
                }
            }

            while (!operators.empty()) {
                conditions.push_back(operators.back());
                operators.pop_back();
            }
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
                    if (transform.rule != nullptr) out.name_from = this->names_of({ transform.rule->rule });
                    out.name_to = (uint32_t) names.size();
                    if (transform.cst != nullptr) this->cst_of(*transform.cst, out.from, out.to, out.nested);
                    return out;
                }
                case gsf::Transform::Kind::REFERENCE: {
                    // the ast expression a reference is resolved by, which starts on the node
                    // of the rule the reference is written in
                    out.kind = Transform::REF;
                    if (transform.expression != nullptr) {
                        out.name_from = (uint32_t) names.size();
                        names.push_back(this->ast_text(*transform.expression));
                        out.name_to = (uint32_t) names.size();

                        out.expr_from = (uint32_t) conditions.size();
                        this->expression(*transform.expression);
                        out.expr_to = (uint32_t) conditions.size();
                    }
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
                // a prop written twice is one prop of the name it is written with: what a node
                // of the ast holds is read by the name of a prop, so it holds one of a name
                const Prop prop = this->prop(*one);
                if (this->prop_written(from, prop.key)) continue;
                props.push_back(prop);
            }
            rules.push_back({ .name = this->text_of(rule.name), .from = from, .to = (uint32_t) props.size() });
            return (uint32_t) rules.size() - 1;
        }

        /** Whether the props of a rule hold the name this one is written with. */
        bool prop_written(const uint32_t from, const char* key) const {
            for (uint32_t at = from; at < props.size(); at++) {
                if (std::string(props[at].key) == key) return true;
            }
            return false;
        }

        /** A ruleset, and where its cases start in the list of them. */
        uint32_t ruleset(const gsf::Ruleset& ruleset) {
            const uint32_t from = (uint32_t) cases.size();

            for (const gsf::Case* one : ruleset.cases) {
                if (one == nullptr) continue;

                Case item = {};
                if (one->name != nullptr) item.name = this->text_of(one->name->rule);
                if (one->mapped != nullptr && one->mapped->shaper == nullptr) {
                    item.cst_from = this->selectors_of(*one->mapped);
                    item.cst_to = (uint32_t) terms.size();
                }
                if (one->read != nullptr && one->read->shaper == nullptr) {
                    item.from = this->selectors_of(*one->read);
                    item.to = (uint32_t) terms.size();
                }

                // a case of a semantic ruleset is picked by the ast expression it writes
                item.expr_from = (uint32_t) conditions.size();
                if (one->expression != nullptr) this->expression(*one->expression);
                item.expr_to = (uint32_t) conditions.size();

                cases.push_back(item);
            }
            rulesets.push_back({
                .name = this->text_of(ruleset.name),
                .from = from,
                .to = (uint32_t) cases.size(),
                .semantic = this->flag_of(ruleset.is_semantic)
            });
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
                .ast_terms = ast_terms.data(),
                .conditions = conditions.data(),
                .ast_term_count = (uint32_t) ast_terms.size(),
                .condition_count = (uint32_t) conditions.size(),
                .rule_count = (uint32_t) rules.size(),
                .ruleset_count = (uint32_t) rulesets.size(),
                .root = at == 0xFFFFFFFF ? nullptr : rules.data() + at
            };
        }
    };

    /** A gsf compiled, and the tables it is read by: the tables hold what the compiler kept
        of the ast, so the ast of a document is no part of them. */
    struct Compiled {

        Compiler compiler;
        Grammar grammar = {};

        /** The document the gsf was read of. */
        std::string input = {};

        Compiled(const gsf::Grammar& gsf, std::string input): input(std::move(input)) {
            this->compiler.input = this->input;
            this->grammar = this->compiler.compile(gsf);
        }

        Compiled(const Compiled&) = delete;
        Compiled& operator=(const Compiled&) = delete;

        operator const Grammar&() const { return this->grammar; }
    };

    /** Compiles the ast of a gsf document into the tables a parser reads it by. */
    inline Compiled compile(const gsf::Grammar& grammar, std::string input) {
        return Compiled(grammar, std::move(input));
    }
}
