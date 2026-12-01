#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "styling/writer.h"

/*
    Regex
*/

struct Regex {
    const bool ok;
    const bool atom;
    /** The text is a top-level alternation, it must be grouped before use. */
    const bool alternation = false;
    const std::string text;
};

const std::string escape_char(const char ch) {
    static const char* hex = "0123456789abcdef";
    switch (ch) {
        case '\\': case '.': case '+': case '*': case '?': case '(': case ')':
        case '[': case ']': case '{': case '}': case '|': case '^': case '$':
            return std::string("\\") + ch;
    }
    if ((uint8_t) ch < 0x20 || (uint8_t) ch >= 0x7f) {
        return std::string("\\x") + hex[((uint8_t) ch) >> 4] + hex[((uint8_t) ch) & 0xf];
    }
    return std::string(1, ch);
}

const std::string escape_class_char(const char ch) {
    static const char* hex = "0123456789abcdef";
    switch (ch) {
        case '\t': return "\\t";
        case '\n': return "\\n";
        case '\r': return "\\r";
        case '\\': case ']': case '^': case '-':
            return std::string("\\") + ch;
    }
    if ((uint8_t) ch < 0x20 || (uint8_t) ch >= 0x7f) {
        return std::string("\\x") + hex[((uint8_t) ch) >> 4] + hex[((uint8_t) ch) & 0xf];
    }
    return std::string(1, ch);
}

const Regex apply_modifier(const syntax::Term::Modifier modifier, const bool atom, const std::string& text) {
    if (modifier == syntax::Term::Modifier::NONE) return { .ok = true, .atom = atom, .text = text };

    const std::string body = atom ? text : "(?:" + text + ')';
    switch (modifier) {
        case syntax::Term::Modifier::OPTIONAL: return { .ok = true, .atom = false, .text = body + '?' };
        case syntax::Term::Modifier::ZERO_OR_N: return { .ok = true, .atom = false, .text = body + '*' };
        case syntax::Term::Modifier::ONE_OR_N: return { .ok = true, .atom = false, .text = body + '+' };
        case syntax::Term::Modifier::NONE: break;
    }
    return { .ok = true, .atom = atom, .text = body };
}

const Regex regex_of_terms(const std::vector<syntax::Term>& terms, const syntax::Schema& schema, std::vector<std::string>& stack);

// keep an expanded alternation together, so a group or a rule can be repeated
// or concatenated without swallowing what follows it
const Regex wrap(const Regex& inner, const syntax::Term::Modifier modifier) {
    if (!inner.alternation) return apply_modifier(modifier, inner.atom, inner.text);
    return apply_modifier(modifier, true, "(?:" + inner.text + ')');
}

const Regex regex_of_term(const syntax::Term& term, const syntax::Schema& schema, std::vector<std::string>& stack) {
    switch (term.type) {
        case syntax::Term::Type::LITERAL: {
            std::string text;
            for (const auto it : term.content) text += escape_char(it);
            return apply_modifier(term.modifier, term.content.size() == 1, text);
        }
        case syntax::Term::Type::CHARMAP: {
            std::string text = "[";
            for (const auto& it : term.charmap) {
                text += escape_class_char((char) it.first);
                if (it.second != it.first) text += '-' + escape_class_char((char) it.second);
            }
            text += ']';
            return apply_modifier(term.modifier, true, text);
        }
        case syntax::Term::Type::GROUP: {
            auto inner = regex_of_terms(term.children, schema, stack);
            if (!inner.ok) return inner;
            return wrap(inner, term.modifier);
        }
        case syntax::Term::Type::OR:
            return { .ok = false, .atom = false, .text = "" };
        case syntax::Term::Type::IDENTIFIER: {
            auto it = schema.find(term.content);
            if (it == schema.end()) return { .ok = false, .atom = false, .text = "" };
            for (const auto& item : stack) {
                if (item == term.content) return { .ok = false, .atom = false, .text = "" };
            }
            stack.push_back(term.content);
            auto inner = regex_of_terms(it->second.terms, schema, stack);
            stack.pop_back();
            if (!inner.ok) return inner;
            return wrap(inner, term.modifier);
        }
    }
    return { .ok = false, .atom = false, .text = "" };
}

const Regex regex_of_terms(const std::vector<syntax::Term>& terms, const syntax::Schema& schema, std::vector<std::string>& stack) {
    std::vector<std::string> alternatives;
    std::string current;
    bool atom = terms.size() == 1;

    for (const auto& term : terms) {
        if (term.type == syntax::Term::Type::OR) {
            alternatives.push_back(current);
            current.clear();
            atom = false;
            continue;
        }
        auto item = regex_of_term(term, schema, stack);
        if (!item.ok) return item;
        current += item.text;
        if (!item.atom) atom = false;
    }

    if (alternatives.size() == 0) {
        return { .ok = current.size() > 0, .atom = atom, .text = current };
    }

    alternatives.push_back(current);
    std::ostringstream ss;
    for (size_t i = 0; i < alternatives.size(); i++) {
        if (i > 0) ss << '|';
        ss << alternatives[i];
    }
    return { .ok = true, .atom = false, .alternation = true, .text = ss.str() };
}

/*
    Style
*/

const char* color_of(const lss::Params& params) {
    auto it = lss::find_param(params, "color");
    return it == nullptr ? nullptr : it->value.c_str();
}

const std::string style_of(const lss::Params& params) {
    static const char* keys[] = {"italic", "bold", "underline", "strikethrough"};
    std::string style;
    for (const auto& key : keys) {
        auto it = lss::find_param(params, key);
        if (it == nullptr) continue;
        if (it->value == "false") continue;
        if (style.size() > 0) style += ' ';
        style += key;
    }
    return style;
}

/*
    Grammar
*/

const std::string write_grammar(const std::string& langname, const std::vector<std::pair<std::string, std::string>>& patterns) {
    std::ostringstream ss;
    ss << "{" << std::endl;
    ss << "  \"name\": \"" << langname << "\"," << std::endl;
    ss << "  \"scopeName\": \"source." << langname << "\"," << std::endl;
    ss << "  \"patterns\": [";
    for (size_t i = 0; i < patterns.size(); i++) {
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "    {" << std::endl;
        ss << "      \"name\": \"" << json_escape(patterns[i].first) << "\"," << std::endl;
        ss << "      \"match\": \"" << json_escape(patterns[i].second) << "\"" << std::endl;
        ss << "    }";
    }
    ss << std::endl << "  ]" << std::endl;
    ss << "}";
    return ss.str();
}

/*
    JSON
*/

const std::string write_params(const lss::Params& params) {
    std::ostringstream ss;
    ss << '{';
    for (size_t i = 0; i < params.size(); i++) {
        const auto& it = params[i];
        ss << (i > 0 ? ", " : "");
        ss << '"' << json_escape(it.key) << "\": \"" << json_escape(it.value) << '"';
    }
    ss << '}';
    return ss.str();
}

const std::string write_json(const lss::Schema& style) {
    std::ostringstream ss;
    ss << "{" << std::endl;

    ss << "  \"types\": {";
    for (size_t i = 0; i < style.types.size(); i++) {
        const auto& type = style.types[i];
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "    \"" << json_escape(type.name) << "\": " << write_params(type.params);
    }
    if (style.types.size() > 0) ss << std::endl;
    ss << "  }," << std::endl;

    ss << "  \"modifiers\": {";
    for (size_t i = 0; i < style.modifiers.size(); i++) {
        const auto& modifier = style.modifiers[i];
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "    \"" << json_escape(modifier.name) << "\": " << write_params(modifier.params);
    }
    if (style.modifiers.size() > 0) ss << std::endl;
    ss << "  }," << std::endl;

    ss << "  \"assignments\": {" << std::endl;
    for (size_t scope = 0; scope < 2; scope++) {
        ss << "    \"" << (scope == 0 ? "syntax" : "semantics") << "\": {";
        bool first = true;
        for (const auto& it : style.assignments) {
            if ((size_t) it.scope != scope) continue;
            ss << (first ? "" : ",") << std::endl;
            first = false;
            ss << "      \"" << json_escape(it.name) << "\": {";
            ss << "\"type\": \"" << json_escape(it.type) << "\", \"modifiers\": [";
            for (size_t j = 0; j < it.modifiers.size(); j++) {
                ss << (j > 0 ? ", " : "") << '"' << json_escape(it.modifiers[j]) << '"';
            }
            ss << "]}";
        }
        if (!first) ss << std::endl << "    ";
        ss << (scope == 0 ? "}," : "}") << std::endl;
    }
    ss << "  }" << std::endl;

    ss << "}";
    return ss.str();
}

/*
    Theme
*/

const std::string write_settings(const lss::Params& params) {
    auto color = color_of(params);
    auto font = style_of(params);

    std::ostringstream ss;
    ss << '{';
    if (color != nullptr) ss << "\"foreground\": \"" << json_escape(color) << '"';
    if (font.size() > 0) {
        if (color != nullptr) ss << ", ";
        ss << "\"fontStyle\": \"" << font << '"';
    }
    ss << '}';
    return ss.str();
}

const std::string write_semantic_settings(const lss::Params& params) {
    auto color = color_of(params);
    auto font = style_of(params);

    if (font.size() == 0) {
        return color == nullptr ? "{}" : '"' + json_escape(color) + '"';
    }

    std::ostringstream ss;
    ss << '{';
    bool first = true;
    if (color != nullptr) {
        ss << "\"foreground\": \"" << json_escape(color) << '"';
        first = false;
    }
    for (const auto& key : {"italic", "bold", "underline", "strikethrough"}) {
        if (font.find(key) == std::string::npos) continue;
        if (!first) ss << ", ";
        first = false;
        ss << '"' << key << "\": true";
    }
    ss << '}';
    return ss.str();
}

const std::vector<lss::ColorRule> lss::semantic_colors(const lss::Schema& style) {
    std::vector<lss::ColorRule> rules;

    for (const auto& type : style.types) {
        if (color_of(type.params) == nullptr && style_of(type.params).size() == 0) continue;
        rules.push_back({ .selector = type.name, .value = write_semantic_settings(type.params) });
    }

    for (const auto& modifier : style.modifiers) {
        auto params = modifier.params;
        if (color_of(params) == nullptr && style_of(params).size() == 0) {
            params.push_back({ .key = "italic", .value = "true" });
        }
        rules.push_back({ .selector = "*." + modifier.name, .value = write_semantic_settings(params) });
    }

    return rules;
}

const std::string write_theme(const std::string& langname, const lss::Schema& style) {
    std::ostringstream ss;
    ss << "{" << std::endl;
    ss << "  \"name\": \"" << langname << "\"," << std::endl;
    ss << "  \"type\": \"dark\"," << std::endl;
    ss << "  \"semanticHighlighting\": true," << std::endl;

    std::vector<std::string> entries;
    for (const auto& type : style.types) {
        auto color = color_of(type.params);
        auto font = style_of(type.params);
        if (color == nullptr && font.size() == 0) continue;

        std::ostringstream entry;
        entry << "    {" << std::endl;
        entry << "      \"scope\": [\"" << json_escape(type.name) << "\"]," << std::endl;
        entry << "      \"settings\": " << write_settings(type.params) << std::endl;
        entry << "    }";
        entries.push_back(entry.str());
    }
    ss << "  \"tokenColors\": [";
    for (size_t i = 0; i < entries.size(); i++) {
        ss << (i > 0 ? "," : "") << std::endl << entries[i];
    }
    if (entries.size() > 0) ss << std::endl << "  ";
    ss << "]," << std::endl;

    entries = {};
    for (const auto& rule : lss::semantic_colors(style)) {
        entries.push_back("    \"" + json_escape(rule.selector) + "\": " + rule.value);
    }
    ss << "  \"semanticTokenColors\": {";
    for (size_t i = 0; i < entries.size(); i++) {
        ss << (i > 0 ? "," : "") << std::endl << entries[i];
    }
    if (entries.size() > 0) ss << std::endl << "  ";
    ss << "}" << std::endl;

    ss << "}";
    return ss.str();
}

/*
    Write
*/

lss::writer::res_t lss::write_regex_style(const std::string& langname, const lss::Schema& style) {
    std::vector<std::pair<std::string, std::string>> patterns;

    for (const auto& type : style.types) {
        const auto match = find_param(type.params, "match");
        if (match == nullptr) continue;
        patterns.emplace_back(type.name, match->value);
    }

    if (patterns.size() == 0) {
        return {
            .code = lss::writer::res_t::Code::UNSUPPORTED_SYNTAX_TERM,
            .grammar = "",
            .json = "",
            .theme = "",
            .errors = {{ .kind = diag::Error::Kind::AST, .message = "No LSS type declares a 'match' regular expression" }}
        };
    }

    return {
        .code = lss::writer::res_t::Code::OK,
        .grammar = write_grammar(langname, patterns),
        .json = write_json(style),
        .theme = write_theme(langname, style)
    };
}

lss::writer::res_t lss::write_style(const std::string& langname, const lss::Schema& style, const syntax::Schema& syntax) {
    std::vector<std::pair<std::string, std::string>> patterns;

    for (const auto& it : style.assignments) {
        if (it.scope == lss::Assignment::Scope::SEMANTICS) continue;

        auto rule = syntax.find(it.name);
        if (rule == syntax.end()) {
            return {
                .code = lss::writer::res_t::Code::UNSUPPORTED_SYNTAX_TERM,
                .grammar = "",
                .json = "",
                .theme = "",
                .errors = {{ .kind = diag::Error::Kind::AST, .message = "Missing syntax term '" + it.name + "' in LSS" }}
            };
        }

        std::vector<std::string> stack = {it.name};
        auto regex = regex_of_terms(rule->second.terms, syntax, stack);
        if (!regex.ok || regex.text.size() == 0) {
            return {
                .code = lss::writer::res_t::Code::UNSUPPORTED_SYNTAX_TERM,
                .grammar = "",
                .json = "",
                .theme = "",
                .errors = {{ .kind = diag::Error::Kind::AST, .message = "Cannot build a regex for syntax term '" + it.name + "', it is recursive" }}
            };
        }

        auto type = style.find_type(it.type);
        const std::string scope = type == nullptr ? it.name : type->name;
        patterns.emplace_back(scope, regex.text);
    }

    return {
        .code = lss::writer::res_t::Code::OK,
        .grammar = write_grammar(langname, patterns),
        .json = write_json(style),
        .theme = write_theme(langname, style)
    };
}
