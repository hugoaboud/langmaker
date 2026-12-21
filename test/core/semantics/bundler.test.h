#pragma once
#include "test.h"

#include "core/semantics/bundler.h"
#include "core/semantics/schema.h"

#include <deque>
#include <string>
#include <utility>
#include <vector>

/*
    The bundler writes the tables of a semantics schema as the code of a parser of a gsf,
    so every test here builds a schema by hand, writes it, and reads the code which was
    written: no gsf is read anywhere, as the bundler reads the tables a compiler made.
*/

using namespace langmaker;

namespace semantics_bundler_test {

    /** The tables of a schema, built a term, a prop and a rule at a time. */
    struct Schema {

        /** The text of the names, kept where a growing list cannot move it. */
        std::deque<std::string> texts = {};

        std::vector<semantics::Term> terms = {};
        std::vector<semantics::Transform> transforms = {};
        std::vector<semantics::Prop> props = {};
        std::vector<semantics::Rule> rules = {};
        std::vector<semantics::Case> cases = {};
        std::vector<semantics::Ruleset> rulesets = {};
        std::vector<semantics::Shape> shapes = {};
        std::vector<semantics::AstTerm> ast_terms = {};
        std::vector<semantics::AstCondition> conditions = {};
        std::vector<const char*> names = {};

        const char* hold(const std::string& text) {
            this->texts.push_back(text);
            return this->texts.back().c_str();
        }

        /** The terms of a selector, and where they start in the list of them. */
        uint32_t selector(const std::vector<semantics::Term>& steps) {
            const uint32_t from = (uint32_t) this->terms.size();
            for (const auto& it : steps) this->terms.push_back(it);
            return from;
        }

        /** A branch of a shaper, and where it starts in the list of them. */
        uint32_t shape(const std::string& key, const uint32_t from) {
            const uint32_t at = (uint32_t) this->shapes.size();
            this->shapes.push_back({ .key = this->hold(key), .from = from, .to = (uint32_t) this->terms.size() });
            return at;
        }

        // The transforms of a prop

        /** A transform which reads the terms written since `from`. */
        semantics::Transform reading(const semantics::Transform::Kind kind, const uint32_t from) {
            semantics::Transform out = {};
            out.kind = kind;
            out.from = from;
            out.to = (uint32_t) this->terms.size();
            return out;
        }

        semantics::Transform text_of(const uint32_t from) {
            return this->reading(semantics::Transform::TEXT_OF, from);
        }

        semantics::Transform value_of(const uint32_t from) {
            return this->reading(semantics::Transform::VALUE_OF, from);
        }

        semantics::Transform exists(const uint32_t from) {
            return this->reading(semantics::Transform::EXISTS, from);
        }

        /** An enum: the branches of the shaper written since `from`. */
        semantics::Transform enumerated(const uint32_t from) {
            semantics::Transform out = {};
            out.kind = semantics::Transform::ENUM;
            out.from = from;
            out.to = (uint32_t) this->shapes.size();
            out.nested = true;
            return out;
        }

        /** A transform which builds the node of a rule out of the props of a shaper. */
        semantics::Transform shaper_of(const std::string& rule, const uint32_t from) {
            semantics::Transform out = {};
            out.kind = semantics::Transform::RULE;
            out.name_from = (uint32_t) this->names.size();
            this->names.push_back(this->hold(rule));
            out.name_to = (uint32_t) this->names.size();
            out.from = from;
            out.to = (uint32_t) this->shapes.size();
            out.nested = true;
            return out;
        }

        /** A transform which builds the node of a rule out of the terms written since `from`. */
        semantics::Transform node(const std::string& rule, const uint32_t from) {
            semantics::Transform out = {};
            out.kind = semantics::Transform::RULE;
            out.name_from = (uint32_t) this->names.size();
            this->names.push_back(this->hold(rule));
            out.name_to = (uint32_t) this->names.size();
            out.from = from;
            out.to = (uint32_t) this->terms.size();
            return out;
        }

        /** A reference: the ast expression it names, and the cst it reads the text of. */
        semantics::Transform ref(const std::string& expression, const uint32_t from, const std::vector<semantics::AstCondition>& list = {}) {
            semantics::Transform out = {};
            out.kind = semantics::Transform::REF;
            out.name_from = (uint32_t) this->names.size();
            this->names.push_back(this->hold(expression));
            out.name_to = (uint32_t) this->names.size();
            out.from = from;
            out.to = (uint32_t) this->terms.size();
            out.expr_from = (uint32_t) this->conditions.size();
            for (const auto& it : list) this->conditions.push_back(it);
            out.expr_to = (uint32_t) this->conditions.size();
            return out;
        }

        /** One prop of a rule, with the transforms which fill it. A map reads the keys of
            its entries with the terms written since `key_from`. */
        uint32_t prop(
            const std::string& key,
            const std::vector<semantics::Transform>& read,
            const semantics::Prop::Cardinality cardinality = semantics::Prop::SINGLE,
            const bool optional = false,
            const uint32_t key_from = 0
        ) {
            semantics::Prop out = {};
            out.key = this->hold(key);
            out.cardinality = cardinality;
            out.optional = optional;
            out.key_from = key_from;
            out.key_to = cardinality == semantics::Prop::MAP ? (uint32_t) this->terms.size() : key_from;
            out.from = (uint32_t) this->transforms.size();
            for (const auto& it : read) this->transforms.push_back(it);
            out.to = (uint32_t) this->transforms.size();
            this->props.push_back(out);
            return (uint32_t) this->props.size() - 1;
        }

        /** A rule, with the props written since `from`. */
        uint32_t rule(const std::string& name, const uint32_t from) {
            semantics::Rule out = {};
            out.name = this->hold(name);
            out.from = from;
            out.to = (uint32_t) this->props.size();
            this->rules.push_back(out);
            return (uint32_t) this->rules.size() - 1;
        }

        /** A case which builds its rule out of the node the ruleset was handed. */
        uint32_t case_of(const std::string& name) {
            return this->case_of(name, 0, 0, 0, 0);
        }

        /** A case which reads the node it builds out of the terms written since `from`. */
        uint32_t case_of(const std::string& name, const uint32_t from) {
            return this->case_of(name, from, (uint32_t) this->terms.size(), 0, 0);
        }

        /** A case which is handed the node the terms of `cst_from`..`cst_to` read, and reads
            the node it builds out of the terms of `from`..`read_to`. */
        uint32_t case_of(
            const std::string& name,
            const uint32_t from,
            const uint32_t read_to,
            const uint32_t cst_from,
            const uint32_t cst_to
        ) {
            semantics::Case out = {};
            out.name = this->hold(name);
            out.cst_from = cst_from;
            out.cst_to = cst_to;
            out.from = from;
            out.to = read_to;
            this->cases.push_back(out);
            return (uint32_t) this->cases.size() - 1;
        }

        /** A ruleset, with the cases written since `from`. */
        uint32_t ruleset(const std::string& name, const uint32_t from, const bool semantic = false) {
            semantics::Ruleset out = {};
            out.name = this->hold(name);
            out.from = from;
            out.to = (uint32_t) this->cases.size();
            out.semantic = semantic;
            this->rulesets.push_back(out);
            return (uint32_t) this->rulesets.size() - 1;
        }

        // The ast expressions of a semantic ruleset

        /** The terms of the path of an ast expression, and where they start in the list. */
        uint32_t ast_path(const std::vector<semantics::AstTerm>& path) {
            const uint32_t from = (uint32_t) this->ast_terms.size();
            for (const auto& it : path) this->ast_terms.push_back(it);
            return from;
        }

        /** A comparison of an ast expression: what its path reads, and what it is compared to. */
        semantics::AstCondition compares(
            const std::vector<semantics::AstTerm>& path,
            const semantics::AstCondition::Right right,
            const std::string& value,
            const semantics::AstCondition::Op op = semantics::AstCondition::EQ
        ) {
            semantics::AstCondition out = {};
            out.kind = semantics::AstCondition::TEST;
            out.op = op;
            out.right = right;
            out.value = this->hold(value);
            out.from = this->ast_path(path);
            out.to = (uint32_t) this->ast_terms.size();
            return out;
        }

        /** A comparison of a path to a rule of the ast. */
        semantics::AstCondition compares_rule(const std::vector<semantics::AstTerm>& path, const std::string& rule) {
            return this->compares(path, semantics::AstCondition::RULE, rule);
        }

        /** A path with no comparison, which holds when it reads anything. */
        semantics::AstCondition path_exists(const std::vector<semantics::AstTerm>& path) {
            semantics::AstCondition out = {};
            out.kind = semantics::AstCondition::EXISTS;
            out.from = this->ast_path(path);
            out.to = (uint32_t) this->ast_terms.size();
            return out;
        }

        /** The operator of two comparisons. */
        static semantics::AstCondition operator_of(const semantics::AstCondition::Kind kind) {
            return { .kind = kind };
        }

        /** A case of a semantic ruleset: the rule it builds, and the expression which picks it. */
        uint32_t semantic_case_of(const std::string& name, const std::vector<semantics::AstCondition>& expression) {
            const uint32_t from = (uint32_t) this->conditions.size();
            for (const auto& it : expression) this->conditions.push_back(it);

            semantics::Case out = {};
            out.name = this->hold(name);
            out.expr_from = from;
            out.expr_to = (uint32_t) this->conditions.size();
            this->cases.push_back(out);
            return (uint32_t) this->cases.size() - 1;
        }

        /** The tables, as the view a bundler reads: they live as long as the schema does. */
        semantics::Grammar grammar(const uint32_t root) const {
            return {
                .terms = this->terms.data(),
                .transforms = this->transforms.data(),
                .props = this->props.data(),
                .rules = this->rules.data(),
                .cases = this->cases.data(),
                .rulesets = this->rulesets.data(),
                .shapes = this->shapes.data(),
                .names = this->names.data(),
                .ast_terms = this->ast_terms.data(),
                .conditions = this->conditions.data(),
                .ast_term_count = (uint32_t) this->ast_terms.size(),
                .condition_count = (uint32_t) this->conditions.size(),
                .rule_count = (uint32_t) this->rules.size(),
                .ruleset_count = (uint32_t) this->rulesets.size(),
                .root = root >= this->rules.size() ? nullptr : &this->rules[root]
            };
        }
    };

    /** Whether the code which was written holds a text. */
    bool holds(const std::string& code, const std::string& text) {
        return code.find(text) != std::string::npos;
    }

    /** The code which was written, with the spaces and the lines of it as one: what a case says
        of the code of a parser is said of the words of it, and not of the place they are in. */
    std::string squeezed(const std::string& code) {
        std::string out = {};

        bool spaced = false;
        for (const char ch : code) {
            if (ch == ' ' || ch == '\t' || ch == '\n') {
                spaced = true;
                continue;
            }
            if (spaced && !out.empty()) out += ' ';
            spaced = false;
            out += ch;
        }
        return out;
    }

    /** The code of the parser a schema was written as, or nothing when it was refused. */
    std::string written(const Schema& schema, const uint32_t root, const char* name = "test") {
        const semantics::bundler::res_t parser = semantics::write_semantics_parser(name, schema.grammar(root));
        if (!parser.ok) return "";
        return parser.parser;
    }

    /** A step of a selector: the rule it reads, the n-th term of the node, or the parent.
        The rule a step names is held as it is written, so a literal is what is given. */
    semantics::Term step(const char* rule, const uint16_t index = 0) {
        return { .kind = semantics::Term::RULE, .rule = rule, .index = index };
    }

    /** A step which reads the group a rule writes as its n-th term, named `rule_3`. */
    semantics::Term group_step(const char* rule, const uint16_t index) {
        return { .kind = semantics::Term::RULE, .rule = rule, .index = index, .group = true };
    }

    semantics::Term at(const uint16_t index) {
        return { .kind = semantics::Term::INDEX, .index = index };
    }

    semantics::Term parent() {
        return { .kind = semantics::Term::PARENT };
    }

    /** `/`: the terms after it are the next alternative of the selector. */
    semantics::Term alternative() {
        return { .kind = semantics::Term::ALTERNATIVE };
    }

    /** `$`: the node it is read from. */
    semantics::Term self() {
        return { .kind = semantics::Term::SELF };
    }

    /** `^`: the parent of the node an ast expression is read from. */
    semantics::AstTerm ast_parent() {
        return { .kind = semantics::AstTerm::PARENT };
    }

    /** `^*`: every parent of the node an ast expression is read from. */
    semantics::AstTerm ast_ancestor() {
        return { .kind = semantics::AstTerm::ANCESTOR };
    }

    /** `$`: the node an ast expression is read from. */
    semantics::AstTerm ast_self() {
        return { .kind = semantics::AstTerm::SELF };
    }

    /** A prop of the node an ast expression read last. */
    semantics::AstTerm ast_prop(const char* key) {
        semantics::AstTerm out = {};
        out.kind = semantics::AstTerm::PROP;
        out.key = key;
        return out;
    }

    qb_suite(semantics_bundler, "semantics > bundler", {

        qb_describe("The code of a parser", {

            qb_test("the code is the one of a header, in a namespace of its own", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(code.empty() == false)
                qb_assert(holds(code, "// The ast of a document, written by langmaker: do not edit."))
                qb_assert(holds(code, "#include \"langmaker.h\""))
                qb_assert(holds(code, "using namespace langmaker;"))
                qb_assert(holds(code, "namespace test {"))
            })

            qb_test("the parser builds a document from the root rule", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "inline Word* build(const langmaker::CST::Node& cst, const std::string& input = \"\") {"))
                qb_assert(holds(code, "return build_Word(cst, input);"))
            })

            qb_test("the name of the schema names the namespace of the parser", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root, "peg");
                qb_assert(holds(code, "namespace peg {"))
            })
        })

        qb_describe("The nodes of the ast", {

            qb_test("a rule is a struct of its own, which says what it is", {
                Schema schema;
                const uint32_t root = schema.rule("Word", 0);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "struct Word : Node {"))
                qb_assert(holds(code, "const char* kind_str() const override;"))
                qb_assert(holds(code, "inline const char* Word::kind_str() const { return \"Word\"; }"))
            })

            qb_test("every rule is forward declared before the ones which may hold it", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("word", { schema.node("Word", 0) });
                const uint32_t text = schema.rule("Text", first);
                schema.rule("Word", (uint32_t) schema.props.size());

                const std::string code = written(schema, text);
                qb_assert(holds(code, "struct Word;"))
                qb_assert(holds(code, "struct Text;"))
                // the forward declarations stand before the nodes which hold them
                qb_assert(code.find("struct Word;") < code.find("struct Text : Node {"))
            })

            qb_test("a prop of a value is a place in the document", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "langmaker::AST::Data text = {};"))
            })

            qb_test("a prop of a list holds many nodes", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("words", { schema.node("Word", 0) }, semantics::Prop::LIST);
                const uint32_t text = schema.rule("Text", first);
                schema.rule("Word", (uint32_t) schema.props.size());

                const std::string code = written(schema, text);
                qb_assert(holds(code, "std::vector<Word*> words = {};"))
            })

            qb_test("a prop of a map holds the nodes by their key", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("entries", { schema.node("Word", 0) }, semantics::Prop::MAP);
                const uint32_t text = schema.rule("Text", first);
                schema.rule("Word", (uint32_t) schema.props.size());

                const std::string code = written(schema, text);
                qb_assert(holds(code, "std::unordered_map<std::string, Word*> entries = {};"))
            })

            qb_test("an enum names the branch the cst node was of", {
                Schema schema;
                const uint32_t letter = schema.selector({ step("letter") });
                const uint32_t digit = schema.selector({ step("digit") });
                const uint32_t shape = schema.shape("letter", letter);
                schema.shape("digit", digit);

                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("kind", { schema.enumerated(shape) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "enum class Kind : uint8_t {"))
                qb_assert(holds(code, "LETTER = 0x00,"))
                qb_assert(holds(code, "DIGIT,"))
                qb_assert(holds(code, "static const char* kind_str(Kind value) {"))
                qb_assert(holds(code, "case Kind::LETTER: return \"letter\";"))
                // the node holds the branch, and the builder writes the one it read
                qb_assert(holds(code, "Kind kind = {};"))
                qb_assert(holds(code, "out->kind = Word::Kind::LETTER;"))
                qb_assert(holds(code, "ss << \"kind\" << \": \" << Word::kind_str(this->kind) << \"\\n\";"))
            })

            qb_test("the alternatives of a selector are read in the order they are written", {
                Schema schema;
                const uint32_t from = schema.selector({ step("name"), alternative(), step("id"), alternative(), self() });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(from) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = squeezed(written(schema, root));
                // the first alternative which reads something is the one the prop is filled
                // with, and a step of `$` reads the node itself, which reads anything
                qb_assert(holds(code, "Nodes found = {};"))
                qb_assert(holds(code, "if (found.empty()) { Nodes next = { &cst }; next = by_rule(next, \"name\", 0); found = std::move(next); }"))
                qb_assert(holds(code, "if (found.empty()) { Nodes next = { &cst }; next = by_rule(next, \"id\", 0); found = std::move(next); }"))
                qb_assert(holds(code, "if (found.empty()) { Nodes next = { &cst }; found = std::move(next); }"))
            })

            qb_test("a list reads every alternative of its selector, in the order of the cst", {
                Schema schema;
                const uint32_t from = schema.selector({ step("premise_val"), alternative(), step("promise_block"), step("premise_val") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("values", { schema.node("Value", from) }, semantics::Prop::LIST);
                const uint32_t root = schema.rule("Root", first);

                const std::string code = squeezed(written(schema, root));
                // every alternative is read, and not only the first one which reads something
                qb_assert(holds(code, "Nodes found = {};"))
                qb_assert(holds(code, "{ Nodes next = { &cst }; next = by_rule(next, \"premise_val\", 0); found.insert(found.end(), next.begin(), next.end()); }"))
                qb_assert(holds(code, "{ Nodes next = { &cst }; next = by_rule(next, \"promise_block\", 0); next = by_rule(next, \"premise_val\", 0); found.insert(found.end(), next.begin(), next.end()); }"))
                // what both of them read is held in the order the cst holds it
                qb_assert(holds(code, "found = by_position(std::move(found));"))
            })

            qb_test("the alternatives of an entry of a shaper are read in the order they are written", {
                Schema schema;
                const uint32_t name = schema.selector({ step("name"), alternative(), step("id") });
                const uint32_t first_shape = schema.shape("name", name);

                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("node", { schema.shaper_of("Word", first_shape) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = squeezed(written(schema, root));
                // the nodes an entry of a shaper reads are the ones of the alternative which
                // reads something, and no others
                qb_assert(holds(code, "Nodes one = {}; if (one.empty()) { Nodes next = { &cst }; next = by_rule(next, \"name\", 0); one = std::move(next); }"))
                qb_assert(holds(code, "if (one.empty()) { Nodes next = { &cst }; next = by_rule(next, \"id\", 0); one = std::move(next); }"))
            })

            qb_test("a node says what it holds, as the tree of it prints", {
                Schema schema;
                schema.selector({ step("word") });
                schema.selector({ step("a") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(2) });
                schema.prop("word", { schema.node("Word", 0) });
                schema.prop("words", { schema.node("Word", 0) }, semantics::Prop::LIST);
                schema.prop("size", { schema.value_of(0) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "ss << \"Word\" << \" [\" << this->start << \":\" << this->end << \"]\\n\";"))
                // a value prints as what it is
                qb_assert(holds(code, "case langmaker::AST::Data::NUMBER: ss << this->size.value.number; break;"))
                qb_assert(holds(code, "default: ss << '\"' << this->text.text(file) << '\"'; break;"))
                // a node prints below the one which holds it
                qb_assert(holds(code, "ss << \"word\" << \":\\n\";"))
                qb_assert(holds(code, "if (const Node* node = this->word) ss << node->to_str(file, depth + 1);"))
                qb_assert(holds(code, "ss << \"words\" << \": \" << this->words.size() << \" nodes\\n\";"))
                qb_assert(holds(code, "for (const auto& it : this->words) { if (const Node* node = it) ss << node->to_str(file, depth + 1); }"))
            })

            qb_test("a node writes itself as json", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                schema.prop("word", { schema.node("Word", 0) });
                schema.prop("words", { schema.node("Word", 0) }, semantics::Prop::LIST);
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "ss << \"{\\\"kind\\\":\\\"\" << \"Word\" << '\"';"))
                // the key of a prop is quoted on both of its sides, as json says one
                qb_assert(holds(code, "ss << \"\" << \"\\\"\" << \"text\" << \"\\\":\";"))
                qb_assert(holds(code, "value_json(ss, this->text, file);"))
                qb_assert(holds(code, "if (const Node* node = this->word) ss << node->to_json(file);"))
                qb_assert(holds(code, "else ss << \"null\";"))
                qb_assert(holds(code, "if (const Node* node = this->words[i]) ss << node->to_json(file);"))
            })

            qb_test("a node is built out of the props of it", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(2) });
                schema.prop("at", { schema.text_of(2) }, semantics::Prop::SINGLE, true);
                schema.prop("word", { schema.node("Word", 0) });
                schema.prop("words", { schema.node("Word", 0) }, semantics::Prop::LIST);
                schema.prop("entries", { schema.node("Word", 0) }, semantics::Prop::MAP);
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                // the props of a node are the arguments of it, in the order the gsf writes
                // them: one which may hold nothing is a value which may hold none of it, and
                // a list and a map are the many they hold
                qb_assert(holds(code, "Word(langmaker::AST::Data text = {}, std::optional<langmaker::AST::Data> at = {}, Word* word = {}, std::vector<Word*> words = {}, std::unordered_map<std::string, Word*> entries = {});"))
                qb_assert(holds(code, "inline Word::Word(langmaker::AST::Data text, std::optional<langmaker::AST::Data> at, Word* word, std::vector<Word*> words, std::unordered_map<std::string, Word*> entries)"))
                qb_assert(holds(code, ": text(std::move(text)), at(std::move(at).value_or(langmaker::AST::Data{})), word(std::move(word)), words(std::move(words)), entries(std::move(entries)) {}"))
            })

            qb_test("a tree of nodes is deleted at its root", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("word", { schema.node("Word", 0) });
                schema.prop("words", { schema.node("Word", 0) }, semantics::Prop::LIST);
                schema.prop("entries", { schema.node("Word", 0) }, semantics::Prop::MAP);
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                // a node of an ast owns what it holds, so `delete` of it deletes the tree
                qb_assert(holds(code, "~Word() override;"))
                qb_assert(holds(code, "inline Word::~Word() {"))
                // a node deletes what it holds, and a node held by nothing is deleted by the
                // one which holds it
                qb_assert(holds(code, "delete this->word;"))
                qb_assert(holds(code, "for (auto& it : this->words) delete it;"))
                qb_assert(holds(code, "for (auto& it : this->entries) delete it.second;"))
                // a node is deleted by the one which holds it, and no method of it is called
                qb_assert(holds(code, "destroy()") == false)
                qb_assert(holds(code, "inline void free(") == false)
            })

            qb_test("what a node holds is collected as its own", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("word", { schema.node("Word", 0) });
                schema.prop("words", { schema.node("Word", 0) }, semantics::Prop::LIST);
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "for (const auto& it : this->errors) out.push_back(it);"))
                qb_assert(holds(code, "if (const Node* node = this->word) node->collect_errors(out);"))
                qb_assert(holds(code, "for (const auto& it : this->words) if (const Node* node = it) node->collect_errors(out);"))
            })
        })

        qb_describe("What fills the nodes out of a cst", {

            qb_test("the code which reads a cst is written once for all rules", {
                Schema schema;
                const uint32_t root = schema.rule("Word", 0);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "void by_rule_in(Nodes& out, const langmaker::CST::Node& node, const char* rule, const uint16_t index) {"))
                qb_assert(holds(code, "Nodes by_rule(const Nodes& from, const char* rule, const uint16_t index) {"))
                qb_assert(holds(code, "Nodes by_group(const Nodes& from, const char* rule, const uint16_t term) {"))
                qb_assert(holds(code, "Nodes by_index(const Nodes& from, const uint16_t term) {"))
                qb_assert(holds(code, "Nodes by_parent(const Nodes& from) {"))
                qb_assert(holds(code, "Nodes by_position(Nodes nodes) {"))
                qb_assert(holds(code, "langmaker::AST::Data as_text(const langmaker::CST::Node& node) {"))
                qb_assert(holds(code, "langmaker::AST::Data as_number(const langmaker::CST::Node& node, const std::string& input) {"))
                qb_assert(holds(code, "langmaker::AST::Data as_flag(const bool value) {"))
                qb_assert(holds(code, "std::string key_of(const Nodes& found, const std::string& input) {"))
                qb_assert(holds(code, "inline void value_json(std::ostringstream& ss, const langmaker::AST::Data& data, const std::string& file) {"))
            })

            qb_test("a selector reads one step of it after another", {
                Schema schema;
                schema.selector({ step("word"), parent(), at(2), group_step("word", 3) });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "found = by_rule(found, \"word\", 0);"))
                qb_assert(holds(code, "found = by_parent(found);"))
                qb_assert(holds(code, "found = by_index(found, 2);"))
                qb_assert(holds(code, "found = by_group(found, \"word\", 3);"))
            })

            qb_test("a text, a number or a flag is read out of the node it found", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                schema.prop("size", { schema.value_of(0) });
                schema.prop("has", { schema.exists(0) });
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "out->text = as_text(*found.front());"))
                qb_assert(holds(code, "out->size = as_number(*found.front(), input);"))
                qb_assert(holds(code, "out->has = as_flag(!found.empty());"))
            })

            qb_test("a node of the ast is built out of the node of the cst it reads", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("word", { schema.node("Word", 0) });
                schema.prop("words", { schema.node("Word", 0) }, semantics::Prop::LIST);
                schema.prop("entries", { schema.node("Word", 0) }, semantics::Prop::MAP, false, (uint32_t) schema.terms.size());
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "Word* node = build_Word(*one, input, out);"))
                qb_assert(holds(code, "out->word = node;"))
                qb_assert(holds(code, "out->words.push_back(node);"))
                // a map without a key selector holds its entries under the empty key
                qb_assert(holds(code, "Nodes key = {};"))
                qb_assert(holds(code, "out->entries[key_of(key, input)] = node;"))
            })

            qb_test("a map reads the key of each entry with the selector of its prop", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t key = schema.selector({ step("name") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("entries", { schema.node("Word", 0) }, semantics::Prop::MAP, false, key);
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                // the key of an entry is read of the node the transform read, and not of
                // the node the rule was given
                qb_assert(holds(code, "Nodes key = { one };"))
                qb_assert(holds(code, "key = by_rule(key, \"name\", 0);"))
                qb_assert(holds(code, "out->entries[key_of(key, input)] = node;"))
            })

            qb_test("a prop which was not written is an error", {
                Schema schema;
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(0) });
                schema.prop("maybe", { schema.text_of(0) }, semantics::Prop::SINGLE, true);
                const uint32_t root = schema.rule("Word", first);

                const std::string code = written(schema, root);
                // a prop written as required says why it is not there
                qb_assert(holds(code, "if (!filled) out->errors.push_back({ .code = langmaker::err::AST::MISSING_PROP, .refs = { \"Word\", \"text\" }, .start = (uint32_t) cst.start, .end = (uint32_t) cst.start });"))
                // and one written as optional does not
                qb_assert(holds(code, ".refs = { \"Word\", \"maybe\" }") == false)
            })
        })

        qb_describe("Rulesets", {

            qb_test("a ruleset builds the rule of the case the cst node is", {
                Schema schema;
                const uint32_t root = schema.rule("Document", 0);
                schema.rule("Square", 0);
                schema.rule("Circle", 0);
                const uint32_t cases = (uint32_t) schema.cases.size();
                schema.case_of("Square");
                schema.case_of("Circle");
                schema.ruleset("Shape", cases);

                const std::string code = written(schema, root);
                // a ruleset is an alias for the union of its cases, which a variant holds
                qb_assert(holds(code, "using Shape = std::variant<Square*, Circle*>;"))
                qb_assert(holds(code, "inline Node* Shape_node(const Shape& value) {"))
                qb_assert(holds(code, "Shape build_Shape(const langmaker::CST::Node& cst, const std::string& input, Node* parent) {"))
                qb_assert(holds(code, "// Shape -> Square"))
                qb_assert(holds(code, "// Shape -> Circle"))
                // the case reads the node the ruleset was handed
                qb_assert(holds(code, "const langmaker::CST::Node& cst_of_case = cst;"))
                qb_assert(holds(code, "const langmaker::CST::Node* one = &cst_of_case;"))
                qb_assert(holds(code, "Square* node = build_Square(*one, input, parent);"))
                qb_assert(holds(code, "if (node != nullptr) return node;"))
                // a ruleset which read no case of it holds none of them
                qb_assert(holds(code, "return Shape();"))
            })

            qb_test("a case reads the node it is handed, and the node below it", {
                Schema schema;
                const uint32_t root = schema.rule("Document", 0);
                const uint32_t mapped = schema.selector({ step("shape") });
                const uint32_t mapped_to = (uint32_t) schema.terms.size();
                const uint32_t read = schema.selector({ step("circle") });

                const uint32_t cases = (uint32_t) schema.cases.size();
                schema.case_of("Circle", read, (uint32_t) schema.terms.size(), mapped, mapped_to);
                schema.ruleset("Shape", cases);

                const std::string code = written(schema, root);
                // the node the case was handed is the one its first selector read
                qb_assert(holds(code, "mapped = by_rule(mapped, \"shape\", 0);"))
                qb_assert(holds(code, "for (const auto* from : mapped) {"))
                qb_assert(holds(code, "const langmaker::CST::Node& cst_of_case = *from;"))
                // and the one it builds is the one its second selector reads of that node
                qb_assert(holds(code, "Nodes read = { &cst_of_case };"))
                qb_assert(holds(code, "read = by_rule(read, \"circle\", 0);"))
                qb_assert(holds(code, "for (const auto* target : read) {"))
                qb_assert(holds(code, "const langmaker::CST::Node* one = target;"))
                qb_assert(holds(code, "Circle* build_Circle(*target, input);") == false)
                qb_assert(holds(code, "Circle* node = build_Circle(*one, input, parent);"))
            })
        })

        qb_describe("Semantic rulesets", {

            qb_test("a semantic ruleset builds the case whose ast expression holds", {
                Schema schema;
                const uint32_t root = schema.rule("Document", 0);
                const uint32_t cases = (uint32_t) schema.cases.size();
                schema.semantic_case_of("Cat", { schema.compares_rule({ ast_parent() }, "Document") });
                schema.semantic_case_of("Dog", { schema.compares_rule({ ast_parent() }, "Cat") });
                schema.ruleset("Shape", cases, true);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "Shape build_Shape(const langmaker::CST::Node& cst, const std::string& input, Node* parent) {"))
                // the case is read when the ast expression of it holds for the node which
                // called the ruleset, and the node it builds is handed that one
                qb_assert(holds(code, "// Shape -> Cat"))
                qb_assert(holds(code, "if (ast_expression(0, 1, parent, input, &cst_values_0)) {"))
                qb_assert(holds(code, "if (ast_expression(1, 2, parent, input, &cst_values_1)) {"))
                qb_assert(holds(code, "const langmaker::CST::Node* one = &cst;"))
                qb_assert(holds(code, "Cat* node = build_Cat(*one, input, parent);"))
                qb_assert(holds(code, "Dog* node = build_Dog(*one, input, parent);"))
                qb_assert(holds(code, "if (node != nullptr) return node;"))
            })

            qb_test("the ast expressions of a schema are the tables of the parser", {
                Schema schema;
                const uint32_t root = schema.rule("Document", 0);
                const uint32_t cases = (uint32_t) schema.cases.size();
                schema.semantic_case_of("Cat", {
                    schema.compares_rule({ ast_ancestor(), ast_prop("kind") }, "Document"),
                    schema.compares({ ast_self() }, semantics::AstCondition::TEXT, "cat", semantics::AstCondition::NEQ),
                    schema.operator_of(semantics::AstCondition::AND)
                });
                schema.ruleset("Shape", cases, true);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "const langmaker::semantics::AstTerm AST_TERMS[3] = {"))
                qb_assert(holds(code, "{ .kind = langmaker::semantics::AstTerm::ANCESTOR, .key = \"\" },"))
                qb_assert(holds(code, "{ .kind = langmaker::semantics::AstTerm::PROP, .key = \"kind\" },"))
                qb_assert(holds(code, "{ .kind = langmaker::semantics::AstTerm::SELF, .key = \"\" },"))

                qb_assert(holds(code, "const langmaker::semantics::AstCondition AST_CONDITIONS[3] = {"))
                qb_assert(holds(code, "{ .kind = langmaker::semantics::AstCondition::TEST, .op = langmaker::semantics::AstCondition::EQ, .right = langmaker::semantics::AstCondition::RULE, .value = \"Document\", .from = 0, .to = 2 },"))
                qb_assert(holds(code, "{ .kind = langmaker::semantics::AstCondition::TEST, .op = langmaker::semantics::AstCondition::NEQ, .right = langmaker::semantics::AstCondition::TEXT, .value = \"cat\", .from = 2, .to = 3 },"))
                qb_assert(holds(code, "{ .kind = langmaker::semantics::AstCondition::AND },"))

                // the code which reads them is written once for the parser
                qb_assert(holds(code, "bool ast_expression(const uint32_t from, const uint32_t to, const Node* caller, const std::string& input, const std::vector<std::string>* cst_values = nullptr) {"))
                qb_assert(holds(code, "void ast_step(const langmaker::semantics::AstTerm& term, const AstValue& from, std::vector<AstValue>& out, const std::string& input) {"))
            })

            qb_test("a path of an ast expression is generated as an exists condition", {
                Schema schema;
                const uint32_t root = schema.rule("Document", 0);
                const uint32_t cases = (uint32_t) schema.cases.size();
                schema.semantic_case_of("Cat", { schema.path_exists({ ast_self() }) });
                schema.ruleset("Shape", cases, true);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "{ .kind = langmaker::semantics::AstCondition::EXISTS, .from = 0, .to = 1 },"))
                qb_assert(holds(code, "if (condition.kind == langmaker::semantics::AstCondition::EXISTS) return !path.empty();"))
            })

            qb_test("a reference is checked by the ast expression of it", {
                Schema schema;
                const uint32_t from = (uint32_t) schema.terms.size();
                schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("buddy", { schema.ref("$ == Document", from, { schema.compares_rule({ ast_self() }, "Document") }) });
                const uint32_t root = schema.rule("Document", first);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "checker.reference(this->buddy, ast_expression(0, 1, this, checker.input, &this->buddy.cst));"))
            })

            qb_test("a node says what a prop of it holds, which an ast path reads", {
                Schema schema;
                const uint32_t text = schema.selector({ step("word") });
                const uint32_t first = (uint32_t) schema.props.size();
                schema.prop("text", { schema.text_of(text) });
                schema.prop("word", { schema.node("Word", 0) });
                const uint32_t word = schema.rule("Word", first);

                const uint32_t cases = (uint32_t) schema.cases.size();
                schema.semantic_case_of("Word", { schema.compares_rule({ ast_prop("word") }, "Word") });
                schema.ruleset("Shape", cases, true);

                const std::string code = written(schema, word);
                // the base says what a prop holds, and every node says which of its props do
                qb_assert(holds(code, "virtual const Node* ast_prop(const char*) const { return nullptr; }"))
                qb_assert(holds(code, "virtual bool ast_text(const char*, const std::string&, std::string&) const { return false; }"))
                qb_assert(holds(code, "const Node* ast_prop(const char* key) const override;"))
                qb_assert(holds(code, "bool ast_text(const char* key, const std::string& input, std::string& out) const override;"))

                qb_assert(holds(code, "inline const Node* Word::ast_prop(const char* key) const {"))
                qb_assert(holds(code, "if (std::string(key) == \"word\") return this->word;"))
                qb_assert(holds(code, "inline bool Word::ast_text(const char* key, const std::string& input, std::string& out) const {"))
                qb_assert(holds(code, "if (std::string(key) == \"text\") {"))
                qb_assert(holds(code, "if (this->text.kind != langmaker::AST::Data::STRING) return false;"))
                qb_assert(holds(code, "out = this->text.text(input);"))
            })

            qb_test("a schema of no semantic ruleset writes no ast expression", {
                Schema schema;
                const uint32_t root = schema.rule("Document", 0);
                const uint32_t cases = (uint32_t) schema.cases.size();
                schema.case_of("Cat");
                schema.ruleset("Shape", cases);

                const std::string code = written(schema, root);
                qb_assert(holds(code, "const langmaker::semantics::AstCondition AST_CONDITIONS[] = {") == false)
                qb_assert(holds(code, "bool ast_expression(") == false)
                qb_assert(holds(code, "ast_prop(const char*) const") == false)
            })
        })
    })
}

using semantics_bundler_test::test_semantics_bundler;
