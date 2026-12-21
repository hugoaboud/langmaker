// This file is a tool which calls "bundle.h" "bundle" function for each language of the `langs/` folder (peg, gsf,
// and lspec). It's run by CMake, wher syntax/assets.cpp was called.

// The files are output to the `langs/` folder, a single header each ("peg.h", "gsf.h", and "lspec.h").

// The tool reads grammars in runtime mode, and writes parsers for precompile mode: the
// tables of a schema are the ones a runtime parser reads, and the code written holds them.

// The parsers of the tool read the grammars at run time, and its output holds a parser
// which reads them from its tables: the compiler of a grammar is not part of either.
#ifndef RUNTIME_MODE
#define RUNTIME_MODE
#endif

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <deque>

#include "core/syntax/schema.h"
#include "core/bundler.h"
#include "core/semantics/schema.h"
#include "core/syntax/parser.h"
#include "peg/peg.peg.h"

using namespace langmaker;

namespace {

    using Nodes = std::vector<const CST::Node*>;

    // The nodes a cst holds, by the rule the notation writes them with

    /** The nodes of a rule, looking through the groups a repetition is written with. */
    void each(const CST::Node& node, const char* rule, Nodes& out) {
        for (const auto& it : node.children) {
            if (it.kind == CST::Node::Kind::GROUP) { each(it, rule, out); continue; }
            if (it.kind == CST::Node::Kind::RULE && it.rule == rule) out.push_back(&it);
        }
    }

    /** The nodes of a rule a node holds, in the order they are written. */
    Nodes of(const CST::Node& node, const char* rule) {
        Nodes out = {};
        each(node, rule, out);
        return out;
    }

    const CST::Node* find(const CST::Node& node, const char* rule) {
        const Nodes found = of(node, rule);
        return found.empty() ? nullptr : found.front();
    }

    /** The byte an escape of the notation stands for. */
    char escaped(const char ch) {
        switch (ch) {
            case 'n': return '\n';
            case 't': return '\t';
            case 'r': return '\r';
            case '0': return '\0';
        }
        return ch;
    }

    /**
        The bytes a literal or a charmap reads, the escapes resolved. The quotes and the
        brackets of it are the literals around its body, and hold no byte of their own.
    */
    void chars(const CST::Node& node, const std::string& input, std::string& out, const bool body = false) {
        for (const auto& it : node.children) {
            if (it.kind == CST::Node::Kind::GROUP) { chars(it, input, out, true); continue; }
            if (it.kind == CST::Node::Kind::RULE) {
                // `\n` and the like hold the byte they escape, and not the two of them
                if (it.rule != "escape") continue;
                const std::string text = it.text(input);
                if (text.size() > 1) out += escaped(text.back());
                else out += text;
                continue;
            }
            if (it.kind != CST::Node::Kind::LITERAL || !body) continue;
            out += it.text(input);
        }
    }

    std::string chars(const CST::Node& node, const std::string& input) {
        std::string out = {};
        chars(node, input, out);
        return out;
    }

    /** The text of the one literal a node holds, at any depth. */
    std::string literal_of(const CST::Node& node, const std::string& input) {
        for (const auto& it : node.children) {
            if (it.kind == CST::Node::Kind::LITERAL) return it.text(input);
            const std::string inner = literal_of(it, input);
            if (!inner.empty()) return inner;
        }
        return "";
    }

    /** The text of every literal a node holds, in the order they are written. */
    std::vector<std::string> literals(const CST::Node& node, const std::string& input) {
        std::vector<std::string> out = {};
        for (const auto& it : node.children) {
            if (it.kind == CST::Node::Kind::LITERAL) out.push_back(it.text(input));
            else if (it.kind == CST::Node::Kind::GROUP) {
                for (std::string& one : literals(it, input)) out.push_back(one);
            }
        }
        return out;
    }

    /** The text of the one name a node holds. */
    std::string name_of(const CST::Node& node, const std::string& input) {
        const CST::Node* name = find(node, "name");
        return name == nullptr ? "" : name->text(input);
    }

    /** The text of a file, or nothing when it is not there. */
    std::string load_file(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) return "";
        std::ostringstream buf;
        buf << file.rdbuf();
        return buf.str();
    }

    bool write_file(const std::string& path, const std::string& text) {
        std::ofstream file(path);
        if (!file.is_open()) return false;
        file << text;
        return true;
    }

    /** Why a document was not read, as one line each. */
    void report(const char* path, const std::vector<err::CST::Error>& errors) {
        std::cerr << "langs: " << path << " is not one a parser can be written of" << std::endl;
        for (const auto& error : errors) std::cerr << "    " << error.message() << std::endl;
    }
}

namespace stx_transform {

    /**
        Step 3: the tables of the syntax of GSF, out of the cst the parser of PEG read of
        the peg of it. The peg of GSF is a grammar, so its cst holds a term for each term
        of the notation, with the predicate and the modifier of it, and a rule for each
        rule of it.

        A term holds the terms inside it as a place in the list of them, so a group and a
        rule are a range of that list. The terms of a rule are kept together, and the terms
        of the groups inside it follow them, which is the order the parser reads them in.
    */

    /** A term as the cst writes it: the term, the text and the ranges it points at. */
    struct Node {
        syntax::Term term = {};
        std::string text = {};
        std::vector<syntax::Range> ranges = {};
        std::vector<Node> inner = {};
    };

    /** The place of each kind of the notation, as a syntax term reads it. */
    Node reference(const std::string& name) {
        Node out;
        out.term.kind = syntax::Term::RULE;
        out.text = name;
        return out;
    }

    Node literal(const std::string& text, const syntax::Term::Predicate predicate, const syntax::Term::Modifier modifier) {
        Node out;
        // a text ends with the byte 0, and holds none of it: a literal which is that byte
        // is the end of the text, which a grammar writes as `'\0'`
        const bool end = text.find('\0') != std::string::npos;
        out.term.kind = end ? syntax::Term::END : syntax::Term::LITERAL;
        out.term.predicate = predicate;
        out.term.modifier = modifier;
        out.text = end ? "" : text;
        return out;
    }

    Node charmap(const std::string& text, const syntax::Term::Predicate predicate, const syntax::Term::Modifier modifier) {
        Node out;
        out.term.kind = syntax::Term::CHARMAP;
        out.term.predicate = predicate;
        out.term.modifier = modifier;

        // a range is written between the two characters it holds
        for (size_t at = 0; at < text.size(); at++) {
            if (at + 2 < text.size() && text[at + 1] == '-') {
                out.ranges.push_back({ (uint8_t) text[at], (uint8_t) text[at + 2] });
                at += 2;
                continue;
            }
            out.ranges.push_back({ (uint8_t) text[at], (uint8_t) text[at] });
        }
        return out;
    }

    /** The tables of a schema, and what they point at: they live as long as it does. */
    struct Tables {
        std::deque<std::string> texts = {};
        std::deque<syntax::Range> ranges = {};
        std::vector<syntax::Term> terms = {};
        std::vector<syntax::Rule> rules = {};

        const char* hold(const std::string& text) {
            texts.push_back(text);
            return texts.back().c_str();
        }

        /** Writes a term, and says what place it took in the list of them. */
        uint32_t write(const Node& node) {
            const uint32_t at = (uint32_t) terms.size();
            terms.push_back(node.term);

            if (!node.text.empty()) terms[at].text = hold(node.text);

            if (!node.ranges.empty()) {
                const uint32_t from = (uint32_t) ranges.size();
                for (const auto& it : node.ranges) ranges.push_back(it);
                terms[at].ranges = &ranges[from];
                terms[at].range_count = (uint32_t) node.ranges.size();
            }
            return at;
        }

        /** Writes the terms a term holds below the list of its rule. */
        void inner(const uint32_t at, const Node& node) {
            if (node.inner.empty()) return;

            const uint32_t from = (uint32_t) terms.size();
            std::vector<std::pair<uint32_t, const Node*>> held = {};
            for (const auto& it : node.inner) held.emplace_back(write(it), &it);

            terms[at].from = from;
            terms[at].to = (uint32_t) terms.size();

            for (const auto& [child, it] : held) inner(child, *it);
        }

        syntax::Grammar grammar() const {
            return { .terms = terms.data(), .rules = rules.data(), .rule_count = (uint32_t) rules.size() };
        }
    };

    std::vector<Node> body(const CST::Node& node, const std::string& input);

    /** The term a term of the notation reads, with the predicate and the modifier of it. */
    Node term(const CST::Node& node, const std::string& input) {
        syntax::Term::Predicate predicate = syntax::Term::NONE;
        syntax::Term::Modifier modifier = syntax::Term::ONCE;

        if (const CST::Node* held = find(node, "predicate")) {
            predicate = literal_of(*held, input) == "&" ? syntax::Term::AND : syntax::Term::NOT;
        }
        if (const CST::Node* held = find(node, "modifier")) {
            const std::string text = literal_of(*held, input);
            modifier = text == "?" ? syntax::Term::OPTIONAL
                : text == "*" ? syntax::Term::ZERO_OR_N
                : syntax::Term::ONE_OR_N;
        }

        // the term itself is the rule of the notation which matched it
        if (const CST::Node* held = find(node, "literal")) return literal(chars(*held, input), predicate, modifier);
        if (const CST::Node* held = find(node, "charmap")) return charmap(chars(*held, input), predicate, modifier);
        if (const CST::Node* held = find(node, "name")) {
            // a rule written by name reads that rule, and not the text of its name
            Node out = reference(held->text(input));
            out.term.predicate = predicate;
            out.term.modifier = modifier;
            return out;
        }

        if (const CST::Node* held = find(node, "group")) {
            const CST::Node* inner = find(*held, "alternatives");
            Node out;
            out.term.kind = syntax::Term::GROUP;
            out.term.predicate = predicate;
            out.term.modifier = modifier;
            out.inner = body(inner == nullptr ? *held : *inner, input);
            return out;
        }

        // a parameter is a group of a macro rule, which an expansion fills
        if (const CST::Node* held = find(node, "parameter")) {
            const CST::Node* inner = find(*held, "alternatives");
            Node out;
            out.term.kind = syntax::Term::PARAMETER;
            out.term.predicate = predicate;
            out.term.modifier = modifier;
            out.inner = body(inner == nullptr ? *held : *inner, input);
            return out;
        }

        // the signs of a stack rule are the literals which split the terms of it
        if (find(node, "marker_left") != nullptr || find(node, "marker_right") != nullptr) {
            Node out;
            out.term.kind = syntax::Term::LITERAL;
            out.term.predicate = predicate;
            out.term.modifier = modifier;
            out.text = find(node, "marker_left") != nullptr ? "<<" : ">>";
            return out;
        }

        // `%name` reads the stack of that name, where the term is written
        if (const CST::Node* stack = find(node, "stack")) {
            Node out;
            out.term.kind = syntax::Term::STACK;
            out.term.predicate = predicate;
            out.term.modifier = modifier;
            out.text = name_of(*stack, input);
            return out;
        }

        // `@name{ a, b }` passes one argument for each parameter of the macro
        const CST::Node* held = find(node, "macro");
        Node out;
        out.term.kind = syntax::Term::MACRO;
        out.term.predicate = predicate;
        out.term.modifier = modifier;
        if (held == nullptr) {
            out.text = name_of(node, input);
            return out;
        }

        out.text = name_of(*held, input);
        for (const CST::Node* one : of(*held, "argument")) {
            Node argument;
            argument.term.kind = syntax::Term::GROUP;
            argument.inner = body(*one, input);
            out.inner.push_back(argument);
        }
        return out;
    }

    /**
        The terms a body of the notation reads: a term for each of its terms, and the
        choices between them. A rule of the notation written as it is reads that rule.
    */
    std::vector<Node> body(const CST::Node& node, const std::string& input) {
        std::vector<Node> out = {};

        for (const auto& it : node.children) {
            if (it.kind == CST::Node::Kind::LITERAL) {
                // a choice stands between the alternatives, the rest are the notation's own
                if (it.text(input) == "/") {
                    Node choice;
                    choice.term.kind = syntax::Term::CHOICE;
                    out.push_back(choice);
                }
                continue;
            }
            if (it.kind == CST::Node::Kind::GROUP) {
                for (Node& one : body(it, input)) out.push_back(std::move(one));
                continue;
            }
            if (it.kind != CST::Node::Kind::RULE) continue;
            if (it.rule == "blank" || it.rule == "comment") continue;

            if (it.rule == "term") { out.push_back(term(it, input)); continue; }

            // a sequence and the alternatives of a rule hold terms of their own
            if (it.rule == "sequence" || it.rule == "alternatives") {
                for (Node& one : body(it, input)) out.push_back(std::move(one));
                continue;
            }
            out.push_back(reference(it.rule.c_str()));
        }
        return out;
    }

    /** The tables of the syntax the cst of a peg holds. */
    void grammar(Tables& tables, const CST::Node& node, const std::string& input) {
        for (const CST::Node* one : of(node, "rule")) {
            const std::string name = name_of(*one, input);
            const CST::Node* held = find(*one, "alternatives");
            if (held == nullptr || name.empty()) continue;

            // the terms of a rule are kept together, as the range a parser reads it by
            const uint32_t from = (uint32_t) tables.terms.size();
            const std::vector<Node> written = body(*held, input);

            // the sign a rule is written with says what it reads as: `@name` keeps what it
            // read, `%name` is a stack, `%%name` keeps the first value it captured where
            // every term of it reads, and `#name` is the text of the tree, of no node below it
            bool is_stack = false;
            bool root_permanent = false;
            bool is_macro = false;
            bool terminal = false;
            for (const auto& child : one->children) {
                if (child.kind != CST::Node::Kind::LITERAL) continue;
                const std::string sign = child.text(input);
                if (sign == "@") is_macro = true;
                else if (sign == "#") terminal = true;
                else if (sign == "%") {
                    if (is_stack) root_permanent = true;
                    else is_stack = true;
                }
            }

            std::vector<std::pair<uint32_t, const Node*>> placed = {};
            for (const auto& it : written) placed.emplace_back(tables.write(it), &it);
            tables.rules.push_back({
                .name = tables.hold(name),
                .from = from,
                .to = (uint32_t) tables.terms.size(),
                // a rule written `@name` keeps what it reads, for the expansions of it
                .is_macro = is_macro,
                .is_stack = is_stack,
                .root_permanent = root_permanent,
                .terminal = terminal && !is_macro && !is_stack
            });

            for (const auto& [at, it] : placed) tables.inner(at, *it);
        }
    }
}

namespace smt_transform {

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
        Step 7 and 8: the tables of the semantics of a language, out of the cst the parser
        of GSF read of the gsf of it. A prop of a rule is filled by the first transform of
        it which reads something, and a transform reads a path of terms of the cst.

        As with a syntax schema, a selector, a shaper and the props of a rule are places in
        one list each, so a gsf is a set of ranges a parser reads without recursion.
    */

    /** The tables of a schema, and what they point at: they live as long as it does. */
    struct Tables {
        std::deque<std::string> texts = {};
        std::vector<const char*> names = {};
        std::vector<semantics::Term> terms = {};
        std::vector<semantics::Transform> transforms = {};
        std::vector<semantics::Prop> props = {};
        std::vector<semantics::Rule> rules = {};
        std::vector<semantics::Case> cases = {};
        std::vector<semantics::Ruleset> rulesets = {};
        std::vector<semantics::Shape> shapes = {};
        std::vector<semantics::AstTerm> ast_terms = {};
        std::vector<semantics::AstCondition> conditions = {};

        /** The rule a document is built from, as the place of it in the list of rules. */
        uint32_t root = 0;
        bool has_root = false;

        const char* hold(const std::string& text) {
            texts.push_back(text);
            return texts.back().c_str();
        }

        const char* name_of(const std::string& text) {
            names.push_back(hold(text));
            return names.back();
        }

        /** The terms of a selector, and where they start in the list of them. */
        uint32_t selector(const std::vector<semantics::Term>& steps) {
            const uint32_t from = (uint32_t) terms.size();
            for (const auto& it : steps) terms.push_back(it);
            return from;
        }

        semantics::Grammar grammar() const {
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
                .root = has_root ? &rules[root] : nullptr
            };
        }
    };

    /** The steps of a selector, at any depth: a step is written inside the selector of a
        cst, and a cst of a shaper entry is written inside the group of the entry. */
    void steps_of(const CST::Node& node, Nodes& out) {
        for (const auto& it : node.children) {
            if (it.kind == CST::Node::Kind::RULE && it.rule == "step") { out.push_back(&it); continue; }
            if (it.kind == CST::Node::Kind::LITERAL) continue;
            steps_of(it, out);
        }
    }

    /** The tables of a selector: a step holds the rule it reads, and its occurrence. */
    uint32_t selector(Tables& tables, const CST::Node& node, const std::string& input) {
        std::vector<semantics::Term> steps = {};

        Nodes found_steps = {};
        steps_of(node, found_steps);

        for (const CST::Node* one : found_steps) {
            // `^` steps to the parent of the node the step before it read
            if (find(*one, "parent") != nullptr) {
                steps.push_back({ .kind = semantics::Term::PARENT });
                continue;
            }

            // `$` is the node the step before it read itself, which a selector of one
            // alternative reads as a fallback
            if (find(*one, "self") != nullptr) {
                steps.push_back({ .kind = semantics::Term::SELF });
                continue;
            }

            // a step of a number reads the n-th term of the node the step before it read
            if (const CST::Node* at = find(*one, "at")) {
                const CST::Node* number = find(*at, "number");
                steps.push_back({ .kind = semantics::Term::INDEX, .index = number == nullptr ? (uint16_t) 0 : (uint16_t) std::stoul(number->text(input)) });
                continue;
            }

            // a step of a name reads that rule, and the occurrence of it written after the name
            const CST::Node* named = find(*one, "named");
            const CST::Node* occurrence = named == nullptr ? nullptr : find(*named, "number");
            const std::string name = named == nullptr ? "" : name_of(*named, input);

            // `rule_3` is the group a rule writes as its fourth term, and no rule at all, as
            // the compiler of a gsf read at runtime says it
            std::string rule = {};
            uint16_t group = 0;
            if (split_group(name, rule, group)) {
                steps.push_back({ .kind = semantics::Term::RULE, .rule = tables.name_of(rule), .index = group, .group = true });
                continue;
            }

            steps.push_back({
                .kind = semantics::Term::RULE,
                .rule = tables.name_of(name),
                .index = occurrence == nullptr ? (uint16_t) 0 : (uint16_t) std::stoul(occurrence->text(input))
            });
        }
        return tables.selector(steps);
    }

    /** The alternatives of a cst which are selectors, as the terms of them, and where they
        start: every one which reads something fills the prop, which a prop of one node is
        filled by the first of them. */
    uint32_t selectors_of(Tables& tables, const CST::Node& node, const std::string& input) {
        const uint32_t from = (uint32_t) tables.terms.size();

        bool first = true;
        for (const CST::Node* one : of(node, "selector")) {
            if (!first) tables.terms.push_back({ .kind = semantics::Term::ALTERNATIVE });
            first = false;
            selector(tables, *one, input);
        }

        return from;
    }

    /** The props of a shaper, and where they start in the list of them. */
    uint32_t shaper(Tables& tables, const CST::Node& node, const std::string& input) {
        std::vector<semantics::Shape> props = {};

        // an entry of a shaper is a name and the cst it reads, which is one of a selector,
        // or of the branches of a shaper written inside it
        for (const CST::Node* one : of(node, "entry")) {
            const CST::Node* name = find(*one, "name");
            const CST::Node* cst = find(*one, "cst");
            if (name == nullptr || cst == nullptr) continue;

            semantics::Shape shape = {};
            shape.key = tables.hold(name->text(input));

            if (const CST::Node* nested = find(*cst, "shaper")) {
                shape.from = shaper(tables, *nested, input);
                shape.to = (uint32_t) tables.shapes.size();
                shape.nested = true;
            }
            else {
                shape.from = selectors_of(tables, *cst, input);
                shape.to = (uint32_t) tables.terms.size();
            }
            props.push_back(shape);
        }

        const uint32_t from = (uint32_t) tables.shapes.size();
        for (const auto& it : props) tables.shapes.push_back(it);
        return from;
    }

    /** What a transform reads of the cst: the terms of a selector, or the props of a shaper. */
    void read(Tables& tables, const CST::Node* node, const std::string& input, semantics::Transform& transform) {
        if (node == nullptr) return;

        if (const CST::Node* held = find(*node, "shaper")) {
            transform.from = shaper(tables, *held, input);
            transform.to = (uint32_t) tables.shapes.size();
            transform.nested = true;
            return;
        }
        transform.from = selectors_of(tables, *node, input);
        transform.to = (uint32_t) tables.terms.size();
    }

    /** The shaper of an enum: the branches of it, and where they start. */
    void branches(Tables& tables, const CST::Node* node, const std::string& input, semantics::Transform& transform) {
        std::vector<semantics::Shape> props = {};

        if (node != nullptr && find(*node, "shaper") != nullptr) {
            transform.from = shaper(tables, *find(*node, "shaper"), input);
            transform.to = (uint32_t) tables.shapes.size();
            transform.nested = true;
            return;
        }

        // an enum of selectors names what the first of them which reads something reads
        semantics::Shape shape = {};
        shape.key = tables.hold("value");
        if (node != nullptr) {
            shape.from = selectors_of(tables, *node, input);
            shape.to = (uint32_t) tables.terms.size();
        }
        props.push_back(shape);

        transform.from = (uint32_t) tables.shapes.size();
        for (const auto& it : props) tables.shapes.push_back(it);
        transform.to = (uint32_t) tables.shapes.size();
        transform.nested = true;
    }

    /** The conditions of an ast expression, which a reference transform holds as well. */
    void expression(Tables& tables, const CST::Node& node, const std::string& input);

    /** One transform of a prop: what it reads of the cst, and what it makes of it. */
    semantics::Transform transform(Tables& tables, const CST::Node& node, const std::string& input) {
        semantics::Transform out = {};
        const CST::Node* cst_node = find(node, "cst");
        const CST::Node* transformer = find(node, "transformer");

        if (const CST::Node* op = transformer == nullptr ? nullptr : find(*transformer, "op")) {
            const std::string text = op->text(input);
            out.kind = text == "value_of" ? semantics::Transform::VALUE_OF
                : text == "exists" ? semantics::Transform::EXISTS
                : text == "enum" ? semantics::Transform::ENUM
                : semantics::Transform::TEXT_OF;

            if (out.kind == semantics::Transform::ENUM) {
                branches(tables, cst_node, input, out);
                return out;
            }
            read(tables, cst_node, input, out);
            return out;
        }

        // a transform which builds a node names the rule, and reads the cst of it
        if (const CST::Node* held = transformer == nullptr ? nullptr : find(*transformer, "node")) {
            out.kind = semantics::Transform::RULE;
            out.name_from = (uint32_t) tables.names.size();
            tables.names.push_back(tables.hold(name_of(*held, input)));
            out.name_to = (uint32_t) tables.names.size();
            read(tables, cst_node, input, out);
            return out;
        }

        // a reference says the ast expression which resolves it, starting on the node of the
        // rule it is written in
        out.kind = semantics::Transform::REF;
        out.name_from = (uint32_t) tables.names.size();
        const CST::Node* reference = transformer == nullptr ? nullptr : find(*transformer, "reference");
        if (reference != nullptr) {
            if (const CST::Node* ast = find(*reference, "expression")) {
                std::string text = ast->text(input);
                const size_t first = text.find_first_not_of(" \t\r\n");
                const size_t last = text.find_last_not_of(" \t\r\n");
                tables.names.push_back(tables.hold(first == std::string::npos ? "" : text.substr(first, last - first + 1)));

                out.expr_from = (uint32_t) tables.conditions.size();
                expression(tables, *ast, input);
                out.expr_to = (uint32_t) tables.conditions.size();
            }
        }
        out.name_to = (uint32_t) tables.names.size();
        read(tables, cst_node, input, out);
        return out;
    }

    /** The terms of the path of an ast expression, in the order they are written: the head of
        the path, and the steps after the dots of it, which are nodes of their own in the cst. */
    void ast_steps_of(const CST::Node& node, Nodes& out) {
        for (const auto& it : node.children) {
            if (it.kind == CST::Node::Kind::GROUP) { ast_steps_of(it, out); continue; }
            if (it.kind != CST::Node::Kind::RULE) continue;
            if (it.rule == "ast_head" || it.rule == "ast_step") out.push_back(&it);
        }
    }

    /** A term of the path of an ast expression: the parent of a node, any parent of it, the
        node itself, or a prop of it. */
    semantics::AstTerm ast_term(Tables& tables, const CST::Node& node, const std::string& input) {
        semantics::AstTerm out = {};

        if (find(node, "any_parent") != nullptr) { out.kind = semantics::AstTerm::ANCESTOR; return out; }
        if (find(node, "parent") != nullptr) { out.kind = semantics::AstTerm::PARENT; return out; }
        if (find(node, "self") != nullptr) { out.kind = semantics::AstTerm::SELF; return out; }

        // a term which is no `^`, no `^*` and no `$` reads a prop of the node before it
        const CST::Node* key = find(node, "ast_key");
        out.kind = semantics::AstTerm::PROP;
        out.key = tables.hold(key == nullptr ? "" : name_of(*key, input));
        return out;
    }

    /** The text of a text of an ast expression, without the quotes it is written between. */
    std::string unquoted(const std::string& text) {
        if (text.size() < 2) return "";
        return text.substr(1, text.size() - 2);
    }

    /** A comparison of an ast expression: the path it reads, the operator of it, and the
        rule or the text the path is compared to. */
    semantics::AstCondition ast_test(Tables& tables, const CST::Node& node, const std::string& input) {
        semantics::AstCondition out = {};
        out.kind = semantics::AstCondition::TEST;

        // `==` and `!=` are rules of their own, written inside the equality of a comparison
        const CST::Node* equality = find(node, "equality");
        out.op = equality != nullptr && find(*equality, "neq") != nullptr
            ? semantics::AstCondition::NEQ
            : semantics::AstCondition::EQ;

        // what the path is compared to: a rule of the ast, or a text between quotes
        if (const CST::Node* rule = find(node, "ast_node")) {
            out.right = semantics::AstCondition::RULE;
            out.value = tables.hold(name_of(*rule, input));
        }
        else if (const CST::Node* text = find(node, "text")) {
            out.right = semantics::AstCondition::TEXT;
            out.value = tables.hold(unquoted(text->text(input)));
        }
        else if (const CST::Node* cst = find(node, "cst")) {
            out.right = semantics::AstCondition::CST;
            out.cst_from = selector(tables, *cst, input);
            out.cst_to = (uint32_t) tables.terms.size();
        }
        else if (const CST::Node* option = find(node, "enum_option")) {
            out.right = semantics::AstCondition::ENUM;
            out.value = tables.hold(name_of(*option, input));
        }

        // the path the comparison reads, and where its terms start in the list of them
        out.from = (uint32_t) tables.ast_terms.size();
        Nodes steps = {};
        ast_steps_of(node, steps);
        for (const CST::Node* one : steps) tables.ast_terms.push_back(ast_term(tables, *one, input));
        out.to = (uint32_t) tables.ast_terms.size();
        return out;
    }

    /** The path of an ast expression, which is true when it reads anything at all. */
    semantics::AstCondition ast_path(Tables& tables, const CST::Node& node, const std::string& input) {
        semantics::AstCondition out = {};
        out.kind = semantics::AstCondition::EXISTS;

        out.from = (uint32_t) tables.ast_terms.size();
        Nodes steps = {};
        ast_steps_of(node, steps);
        for (const CST::Node* one : steps) tables.ast_terms.push_back(ast_term(tables, *one, input));
        out.to = (uint32_t) tables.ast_terms.size();
        return out;
    }

    /**
        The conditions of an ast expression, in the order they are read: a comparison is read
        where it is written, and the operator after it once the comparisons around it are, so a
        group is read where it stands.
    */
    void expression(Tables& tables, const CST::Node& node, const std::string& input) {
        // the operators written but not yet read: `and` and `or` hold the same precedence, so
        // an operator reads the ones written before it, which is reading from the left
        std::vector<semantics::AstCondition> operators = {};

        for (const CST::Node* one : of(node, "term")) {
            if (const CST::Node* group = find(*one, "group")) {
                if (const CST::Node* held = find(*group, "expression")) expression(tables, *held, input);
                continue;
            }

            if (find(*one, "conjunction") != nullptr || find(*one, "disjunction") != nullptr) {
                while (!operators.empty()) {
                    tables.conditions.push_back(operators.back());
                    operators.pop_back();
                }
                operators.push_back({
                    .kind = find(*one, "conjunction") != nullptr ? semantics::AstCondition::AND : semantics::AstCondition::OR
                });
                continue;
            }

            if (const CST::Node* comparison = find(*one, "comparison")) {
                tables.conditions.push_back(ast_test(tables, *comparison, input));
                continue;
            }

            if (const CST::Node* path = find(*one, "ast_path")) {
                tables.conditions.push_back(ast_path(tables, *path, input));
            }
        }

        while (!operators.empty()) {
            tables.conditions.push_back(operators.back());
            operators.pop_back();
        }
    }

    /** A prop of a rule: its key, what fills it, and how many times it may. */
    void prop(Tables& tables, const CST::Node& node, const std::string& input) {
        semantics::Prop out = {};
        out.key = tables.hold(name_of(node, input));

        // `name[]` holds a list, `name{}` a map, and `name?` is not required: each of the
        // three markers is a rule of its own in the cst of the prop
        if (find(node, "list") != nullptr) out.cardinality = semantics::Prop::LIST;
        out.optional = find(node, "optional") != nullptr;

        // a map reads the key of each entry with the selector it is written with
        if (const CST::Node* map = find(node, "map")) {
            out.cardinality = semantics::Prop::MAP;
            if (const CST::Node* key = find(*map, "selector")) {
                out.key_from = selector(tables, *key, input);
                out.key_to = (uint32_t) tables.terms.size();
            }
        }

        out.from = (uint32_t) tables.transforms.size();
        if (const CST::Node* variant = find(node, "variant")) {
            for (const CST::Node* one : of(*variant, "transform")) tables.transforms.push_back(transform(tables, *one, input));
        }
        out.to = (uint32_t) tables.transforms.size();
        tables.props.push_back(out);
    }

    /** The tables of the semantics the cst of a gsf document holds. */
    void grammar(Tables& tables, const CST::Node& node, const std::string& input) {
        // the names of the tables start at one, so the empty name is the first of them
        tables.names.push_back(tables.hold(""));

        for (const CST::Node* one : of(node, "rule")) {
            const CST::Node* ast = find(*one, "ast");
            const bool root = ast != nullptr && find(*ast, "root") != nullptr;
            // a rule is named by the `ast` of it, and a root rule inside the brackets
            const std::string name = root ? name_of(*find(*ast, "root"), input)
                : ast == nullptr ? "" : name_of(*ast, input);

            const uint32_t from = (uint32_t) tables.props.size();
            for (const CST::Node* held : of(*one, "prop")) prop(tables, *held, input);

            tables.rules.push_back({
                .name = tables.hold(name),
                .from = from,
                .to = (uint32_t) tables.props.size()
            });

            // the rule marked with brackets is the root of the document
            if (root) {
                tables.root = (uint32_t) tables.rules.size() - 1;
                tables.has_root = true;
            }
        }

        // a ruleset of cst selectors, and one of ast expressions, are rulesets alike: the
        // cases of both are kept in the order the document writes them
        Nodes held_rulesets = of(node, "ruleset");
        for (const CST::Node* one : of(node, "semantic_ruleset")) held_rulesets.push_back(one);
        std::sort(held_rulesets.begin(), held_rulesets.end(), [](const CST::Node* one, const CST::Node* other) {
            return one->start < other->start;
        });

        for (const CST::Node* one : held_rulesets) {
            const bool semantic = one->rule == "semantic_ruleset";
            const uint32_t from = (uint32_t) tables.cases.size();

            for (const CST::Node* held : of(*one, semantic ? "semantic_case" : "case")) {
                semantics::Case item = {};
                item.name = tables.hold(name_of(*held, input));

                // a case reads a node of the cst it was handed, and the node below it
                const CST::Node* mapped = find(*held, "mapped");
                if (const CST::Node* cst = mapped == nullptr ? nullptr : find(*mapped, "cst")) {
                    item.cst_from = selector(tables, *cst, input);
                    item.cst_to = (uint32_t) tables.terms.size();
                }
                const CST::Node* read = find(*held, "read");
                if (const CST::Node* cst = read == nullptr ? nullptr : find(*read, "cst")) {
                    item.from = selector(tables, *cst, input);
                    item.to = (uint32_t) tables.terms.size();
                }

                // a case of a semantic ruleset is picked by the ast expression it writes
                item.expr_from = (uint32_t) tables.conditions.size();
                if (const CST::Node* ast = find(*held, "expression")) expression(tables, *ast, input);
                item.expr_to = (uint32_t) tables.conditions.size();

                tables.cases.push_back(item);
            }
            tables.rulesets.push_back({
                .name = tables.hold(name_of(*one, input)),
                .from = from,
                .to = (uint32_t) tables.cases.size(),
                .semantic = semantic
            });
        }
    }
}

int main(int argc, char* argv[]) {
    // Step 1: `langs/peg/peg.peg.h` PEG_stx_Grammar -> PEG_stx_parser
    // The syntax of PEG is held as the tables of a parser, which is the parser of PEG: it
    // is the parser written of the peg of a peg, which reads a grammar of the notation.
    // It is kept as a header of the project, since the parser it is the tables of is what
    // would write it: a build has no `langs` before it writes one.
    const syntax::Grammar& PEG_stx_Grammar = peg::GRAMMAR;

    // Step 2: PEG_stx_parser + `langs/gsf/gsf.peg` -> GSF_stx_CST
    // The parser of PEG reads the peg of GSF, which is a grammar of the notation of GSF.
    const std::string peg_of_gsf = load_file("langs/gsf/gsf.peg");
    if (peg_of_gsf.empty()) {
        std::cerr << "langs: no langs/gsf/gsf.peg to read" << std::endl;
        return 1;
    }
    const syntax::res_t read_gsf = syntax::parse(PEG_stx_Grammar, peg_of_gsf);
    if (!read_gsf.ok || read_gsf.cst == nullptr) {
        report("langs/gsf/gsf.peg", read_gsf.errors);
        return 1;
    }
    const CST::Node& GSF_stx_CST = *read_gsf.cst;

    // Step 3: GSF_stx_CST + `stx_transform` -> GSF_stx_Grammar
    // The cst of the peg of GSF is the syntax of GSF, as the tables a parser reads.
    stx_transform::Tables GSF_stx_Tables;
    stx_transform::grammar(GSF_stx_Tables, GSF_stx_CST, peg_of_gsf);
    const syntax::Grammar GSF_stx_Grammar = GSF_stx_Tables.grammar();

    // Step 4: GSF_stx_Grammar -> GSF_stx_parser
    // The tables of the syntax of GSF are the parser of GSF.

    struct Language {
        const char* name;
        const char* gsf;
    };

    const Language languages[] = {
        { "peg", "langs/peg/peg.gsf" },
        { "gsf", "langs/gsf/gsf.gsf" },
        { "lspec", "langs/lspec/lspec.gsf" },
        { "lss", "langs/lss/lss.gsf" },
        { "cfgt", "langs/cfgt/cfgt.gsf" }
    };

    for (const Language& one : languages) {
        // Step 5 and step 6: GSF_stx_parser + `langs/peg/peg.gsf` -> PEG_smt_CST, and
        // GSF_stx_parser + `langs/gsf/gsf.gsf` -> GSF_smt_CST
        // The parser of GSF reads the gsf of a language, which is a document of the notation.
        const std::string document = load_file(one.gsf);
        if (document.empty()) {
            std::cerr << "langs: no " << one.gsf << " to read" << std::endl;
            return 1;
        }

        const syntax::res_t read_smt = syntax::parse(GSF_stx_Grammar, document);
        if (!read_smt.ok || read_smt.cst == nullptr) {
            report(one.gsf, read_smt.errors);
            return 1;
        }

        // Step 7 and step 8: PEG_smt_CST + `smt_transform` -> PEG_smt_Grammar, and
        // GSF_smt_CST + `smt_transform` -> GSF_smt_Grammar
        // The cst of the gsf of a language is the semantics of it, as the tables a parser reads.
        smt_transform::Tables smt_tables;
        smt_transform::grammar(smt_tables, *read_smt.cst, document);
        const semantics::Grammar semantics = smt_tables.grammar();

        // The syntax of a language: the tables of its peg, which the parser of PEG reads.
        // The syntax of PEG and the syntax of GSF are the parsers which read every other
        // peg, so the peg of a language is read only for the ones written after them.
        stx_transform::Tables own_stx_tables;
        syntax::Grammar syntax = {};

        if (std::string(one.name) == "peg") syntax = PEG_stx_Grammar;
        else if (std::string(one.name) == "gsf") syntax = GSF_stx_Grammar;
        else {
            const std::string peg_path = std::string("langs/") + one.name + "/" + one.name + ".peg";
            const std::string peg = load_file(peg_path);
            if (peg.empty()) {
                std::cerr << "langs: no " << peg_path << " to read" << std::endl;
                return 1;
            }

            const syntax::res_t read_stx = syntax::parse(PEG_stx_Grammar, peg);
            if (!read_stx.ok || read_stx.cst == nullptr) {
                report(peg_path.c_str(), read_stx.errors);
                return 1;
            }

            // the cst of the peg of a language is the syntax of it, as the tables a parser reads
            stx_transform::grammar(own_stx_tables, *read_stx.cst, peg);
            syntax = own_stx_tables.grammar();
        }

        // Step 9 and step 10: PEG_stx_Grammar + PEG_smt_Grammar -> PEG_parser_header,
        // and GSF_stx_Grammar + GSF_smt_Grammar -> GSF_parser_header
        // The parser of the syntax of a language, and the ast of its semantics, as one header.
        const bundler::res_t written = bundler::bundle(one.name, syntax, semantics);
        if (!written.ok) {
            std::cerr << "langs: the " << one.name << " parser was not written" << std::endl;
            for (const auto& error : written.errors) std::cerr << "    " << error.message() << std::endl;
            return 1;
        }

        // Step 11: PEG_parser_header + GSF_parser_header -> lang_header
        // The header of a language is the header of this build, written where a generated
        // parser is read: `langs/peg.h`, and `langs/gsf.h`.
        // the header of the language includes the core it reads, as its output lives
        // beside it: the text of the core is written only when it is asked for
        const std::string& lang_header = written.parser;
        const std::string path = std::string("langs/") + one.name + ".h";
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        if (!write_file(path, lang_header)) {
            std::cerr << "langs: cannot write " << path << std::endl;
            return 1;
        }
    }

    return 0;
}
