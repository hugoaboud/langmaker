#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include "syntax/writer.h"

// A term is named the way the grammar names it: after its rule or its literal.
// A charmap and a group have no name of their own, so the rule that holds them
// is used, e.g. `eol is required` rather than `[\10\13\0] is required`.
std::string write_term_name(const syntax::Term& term, const std::string& rule) {
    switch (term.type) {
        case syntax::Term::Type::LITERAL: return "'" + term.content + "'";
        case syntax::Term::Type::IDENTIFIER: return term.content;
        case syntax::Term::Type::CHARMAP:
        case syntax::Term::Type::GROUP: return rule;
        case syntax::Term::Type::MACRO: return "@" + term.content;
        case syntax::Term::Type::OR: break;
    }
    return rule;
}

std::string write_on_error(const syntax::writer::Config& config, const std::vector<syntax::Term>& terms, const std::string& kind, const std::string& rule, uint8_t t) {
    const syntax::Term& term = terms[t];
    std::ostringstream ss;
    switch (config.on_error) {
        case syntax::writer::Config::OnError::FAIL: ss << "    _STX___ON_ERROR_FAIL," << std::endl; break;
        case syntax::writer::Config::OnError::CONTINUE: {
            // the root reads documents that are still being written, so it keeps
            // going whatever it finds; any other rule fails and its parent decides
            if (rule == "grammar") ss << "    _STX__ON_ERROR_GRAMMAR," << std::endl;
            else if (term.modifier == syntax::Term::Modifier::ZERO_OR_N || term.modifier == syntax::Term::Modifier::ONE_OR_N) {
                ss << "    _STX__ON_ERROR_LIST," << std::endl;
            }
            else ss << "    _STX__ON_ERROR_RAISE," << std::endl;
            break;
        }
        case syntax::writer::Config::OnError::STOP: {
            auto term_name = write_term_name(term, rule);
            ss << "    _STX__ON_ERROR_NONFAIL(" << kind << ",";
            switch (term.modifier) {
                case syntax::Term::Modifier::NONE: ss << "_STX__ON_ERROR_MOD_REQUIRED"; break;
                case syntax::Term::Modifier::OPTIONAL: ss << "_STX__ON_ERROR_MOD_OPTIONAL"; break;
                case syntax::Term::Modifier::ZERO_OR_N: ss << "_STX__ON_ERROR_MOD_OPTIONAL"; break;
                case syntax::Term::Modifier::ONE_OR_N: ss << "_STX__ON_ERROR_MOD_MANY(" << +t << ", \"" << term_name << "\", " << (rule == "grammar" ? "true" : "false") << ")"; break;
            }
            ss << ", \"" << rule << "\", \"" << term_name << "\")," << std::endl;
            break;
        }
    }
    return ss.str();
}

std::string write_after(const syntax::writer::Config& config, const syntax::Term::Modifier modifier, const uint8_t t) {
    std::ostringstream ss;
    const bool continues = config.on_error == syntax::writer::Config::OnError::CONTINUE;
    const char* suffix = continues ? "_CONTINUE" : "";
    switch (modifier) {
        case syntax::Term::Modifier::NONE: ss << "    _STX__AFTER_REQUIRED," << std::endl; break;
        case syntax::Term::Modifier::OPTIONAL: ss << "    _STX__AFTER_OPTIONAL," << std::endl; break;
        case syntax::Term::Modifier::ZERO_OR_N: ss << "    _STX__AFTER_ZERO_OR_N" << suffix << "," << std::endl; break;
        case syntax::Term::Modifier::ONE_OR_N:
            if (continues) ss << "    _STX__AFTER_ONE_OR_N" << suffix << "(" << +t << ")," << std::endl;
            else ss << "    _STX__AFTER_ONE_OR_N(" << +t << ")," << std::endl;
            break;
    }
    return ss.str();
}

std::string write_else(const syntax::writer::Config& config, const std::vector<syntax::Term>& terms, uint8_t t, const std::string& rule) {
    const syntax::Term term = terms[t];
    std::ostringstream ss;
    const bool continues = config.on_error == syntax::writer::Config::OnError::CONTINUE;

    // the root is the loop that reads the document: it drops what it cannot read
    // and goes on, so a mistake only costs what it covers
    if (continues && rule == "grammar") {
        ss << "    ti++;" << std::endl;
        ss << "    continue;" << std::endl;
        return ss.str();
    }

    switch (term.modifier) {
        case syntax::Term::Modifier::OPTIONAL:
        case syntax::Term::Modifier::ZERO_OR_N:
            if (continues) ss << "    _STX__ELSE_OPTIONAL_CONTINUE()" << std::endl;
            else ss << "    _STX__ELSE_OPTIONAL()" << std::endl;
            break;
        case syntax::Term::Modifier::ONE_OR_N:
            if (continues) ss << "    _STX__ELSE_MANY_CONTINUE(" << +t << ", \"" << write_term_name(term, rule) << "\")" << std::endl;
            else ss << "    _STX__ELSE_MANY(" << +t << ")" << std::endl;
            break;
        case syntax::Term::Modifier::NONE: break;
    }
    if (term.modifier != syntax::Term::Modifier::NONE) return ss.str();

    switch (config.on_error) {
        case syntax::writer::Config::OnError::FAIL: ss << "    _STX__ELSE_REQUIRED_FAIL()"; break;
        case syntax::writer::Config::OnError::STOP: {
            ss << "    _STX__ELSE_REQUIRED_STOP" << "(\"" << write_term_name(term, rule) << "\", \"" << rule << "\")" << std::endl; break;
        }
        case syntax::writer::Config::OnError::CONTINUE: {
            ss << "    _STX__ELSE_REQUIRED_CONTINUE(\"" << write_term_name(term, rule) << "\")" << std::endl;
            break;
        }
    }
    return ss.str();
}

std::string write_rule(const std::string& name, const std::vector<syntax::Term>& terms, std::string kind, const syntax::writer::Config& config, const bool macro = false) {
    std::ostringstream ss;
    ss << "_STX_RULE(" << name << "," << kind << ",";

    ss << std::endl;

    bool double_loop = name == "grammar"
        && config.on_error == syntax::writer::Config::OnError::CONTINUE;

    // a rule written as alternatives only fails when none of them matched
    bool has_or_term = false;
    for (uint8_t t = 0; t < terms.size(); t++) {
        if (terms[t].type == syntax::Term::Type::OR) {
            has_or_term = true;
            break;
        }
    }

    // a rule that can fail hands its failure to the parent, which is the rule that
    // knows whether it can go on without it
    const char* rule_term = config.on_error == syntax::writer::Config::OnError::CONTINUE
        ? "_STX_TERM_RULE"
        : "_STX_TERM_RULE_STRICT";
    
    if (double_loop) {
        ss << "while(i < n) {" << std::endl;
        ss << "  const uint32_t from = i;" << std::endl;
        ss << "  if (ti == 0) skipped_errors.clear();" << std::endl;
    }

    for (uint8_t t = 0; t < terms.size(); t++) {
        auto term = terms[t];
        bool next_is_or = t < terms.size()-1 && terms[t+1].type == syntax::Term::Type::OR;
        switch (term.type) {
            case syntax::Term::Type::OR:
                // `|` is an index the alternatives jump over, it has no term
                break;
            case syntax::Term::Type::LITERAL:
                ss << "  if (ti == " << +t << ") _STX_TERM_LITERAL(" << +t << ", \"" << term.content << "\", " << term.content.size() << "," << std::endl;
                if (next_is_or) {
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "ti += 2; continue;" << std::endl;
                }
                else {
                    ss << write_after(config, term.modifier, t);
                    ss << write_else(config, terms, t, name);
                }
                ss << "  )" << std::endl;
                break;
            case syntax::Term::Type::CHARMAP:
                ss << "  if (ti == " << +t << ") _STX_TERM_CHARMAP(" << +t << "," << std::endl;   

                // a charmap that starts with `^` matches what it does not list
                ss << "    " << (term.negative ? "!(" : "");
                for (size_t i = 0; i < term.charmap.size(); i++) {
                    auto pair = term.charmap[i];
                    if (pair.first == pair.second) ss << "ch == " << +pair.first;
                    else ss << "(ch >= " << +pair.first << " && ch <= " << +pair.second << ")";
                    if (i < term.charmap.size()-1) ss << " || ";
                }
                // `[^]` lists nothing, so it matches anything a character can be
                if (term.charmap.size() == 0) ss << (term.negative ? "false" : "true");
                ss << (term.negative ? ")" : "") << "," << std::endl;
                if (next_is_or) {
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "ti += 2; continue;";
                }
                else {
                    ss << write_after(config, term.modifier, t);
                    ss << write_else(config, terms, t, name);
                }
                ss << "  )" << std::endl;
                break;
            case syntax::Term::Type::IDENTIFIER:
                ss << "  if (ti == " << +t << ") " << rule_term << "(" << term.content << "," << +t << "," << std::endl;
                if (next_is_or) {
                    ss << "_STX__ON_ERROR_OR_CONTINUE," << std::endl;
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "_STX__ELSE_OR";
                }
                else if (has_or_term) {
                    // the last alternative is a guess too: the rule reports the
                    // failure that got furthest once all of them were tried
                    ss << "_STX__ON_ERROR_OR_CONTINUE," << std::endl;
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "_STX__ELSE_OR";
                }
                else {
                    ss << write_on_error(config, terms, kind, name, t);
                    ss << write_after(config, term.modifier, t);
                    ss << write_else(config, terms, t, name);
                }
                ss << "  )" << std::endl;
                break;
            case syntax::Term::Type::MACRO: {
                ss << "  if (ti == " << +t << ") _STX_TERM_MACRO(" << +t << ", \"" << term.content << "\", args_" << name << "_" << +t << ", " << term.children.size() << "," << std::endl;
                if (next_is_or) {
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "ti += 2; continue;" << std::endl;
                }
                else if (has_or_term) {
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "_STX__ELSE_OR";
                }
                else {
                    // an expansion has no node of its own to raise errors from
                    ss << write_after(config, term.modifier, t);
                    ss << write_else(config, terms, t, name);
                }
                ss << "  )" << std::endl;
                break;
            }
            case syntax::Term::Type::GROUP:
                // a parameter of a macro is a group the expansions of it fill
                if (term.parameter) ss << "  if (ti == " << +t << ") _STX_TERM_PARAMETER(" << name << "_" << +t << "," << +t << "," << std::endl;
                else ss << "  if (ti == " << +t << ") " << rule_term << "(" << name << "_" << +t << "," << +t << "," << std::endl;
                if (next_is_or) {
                    ss << "_STX__ON_ERROR_OR_CONTINUE," << std::endl;
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "_STX__ELSE_OR";
                }
                else if (has_or_term) {
                    ss << "_STX__ON_ERROR_OR_CONTINUE," << std::endl;
                    ss << "_STX__AFTER_OR," << std::endl;
                    ss << "_STX__ELSE_OR";
                }
                else {
                    ss << write_on_error(config, terms, kind, name, t);
                    ss << write_after(config, term.modifier, t);
                    ss << write_else(config, terms, t, name);
                }
                ss << "  )" << std::endl;
                break;
        }
    }
    if (double_loop) {
        // nothing matched here: skip a character and try again, so the document
        // after a mistake still becomes a tree
        ss << "  else {" << std::endl;
        ss << "    ti = 0;" << std::endl;
        ss << "    if (i == from) {" << std::endl;
        // Nothing could read this text, so it is skipped, and the document after a
        // mistake still becomes a tree. A run of skipped text is one error, at the
        // first character nothing could read: what the items found explains it, or
        // nothing does and the run says so itself.
        ss << "      if (!skipping) {" << std::endl;
        ss << "        skipping = true;" << std::endl;
        ss << "        if (skipped_errors.size() == 0) {" << std::endl;
        ss << "          errors.push_back({ .code = err::Code::CST_UNEXPECTED_TEXT, .pos = i, .pi = 0, .ti = 0, .ref = \"" << name << "\" });" << std::endl;
        ss << "        }" << std::endl;
        ss << "        for (const auto& it : skipped_errors) errors.push_back(it);" << std::endl;
        ss << "      }" << std::endl;
        ss << "      skipped_errors.clear();" << std::endl;
        ss << "      i++;" << std::endl;
        ss << "    }" << std::endl;
        ss << "    else {" << std::endl;
        ss << "      skipping = false;" << std::endl;
        ss << "    }" << std::endl;
        ss << "    continue;" << std::endl;
        ss << "  }" << std::endl;
        ss << "}" << std::endl;
    }
    else {
        ss << "  else break;" << std::endl;
    }
    ss << "," << std::endl;


    // no alternative matched: the rule fails, and the one that got furthest is the
    // only explanation it has to offer
    if (has_or_term) {
        ss << "if (!matched) {" << std::endl;
        ss << "  if (alternative_errors.size() > 0) {" << std::endl;
        ss << "    for (const auto& it : alternative_errors) { errors.push_back(it); }" << std::endl;
        ss << "    if (alternative_end > fail_end) { fail_end = alternative_end; }" << std::endl;
        ss << "  }" << std::endl;
        ss << "  failed = true;" << std::endl;
        ss << "}" << std::endl;
    }

    if (config.on_error == syntax::writer::Config::OnError::CONTINUE) {
        if (!has_or_term) {
            ss << "if (i == start) { failed = true; }" << std::endl;
        }

        // A rule written as alternatives is complete as soon as one of them
        // matched. Every other rule fails when the input ends before each of its
        // terms could match, and the term it stopped at is what it reports.
        if (!has_or_term && name != "grammar") {
            ss << "if (!failed) {" << std::endl;
            uint8_t tc = 0;
            for (uint8_t t = 0; t < terms.size(); t++) {
                auto term = terms[t];
                if (
                    term.modifier != syntax::Term::Modifier::NONE
                    && term.modifier != syntax::Term::Modifier::ONE_OR_N
                ) continue;
                // a `+` that already matched needs no more, whatever `ti` says:
                // it only advances when the repetition ends, which at the end of
                // the input it never does
                if (term.modifier == syntax::Term::Modifier::ONE_OR_N) {
                    ss << (tc > 0 ? "  else if" : "  if") << " (ti <= " << +t << " && (seen & ((uint64_t) 1 << " << +t << ")) == 0) { _STX__FAIL(\"" << write_term_name(term, name) << "\") }" << std::endl;
                }
                else {
                    ss << (tc > 0 ? "  else if" : "  if") << " (ti <= " << +t << ") { _STX__FAIL(\"" << write_term_name(term, name) << "\") }" << std::endl;
                }
                tc++;
            }
            ss << "}" << std::endl;
        }

        if (name == "grammar") {
            // a document nothing could be read from still has to say so
            ss << "if (children.size() == 0 && errors.size() == 0) {" << std::endl;
            ss << "  errors.push_back({ .code = err::Code::CST_REQUIRED_TERM, .pos = start, .pi = 0, .ti = 0, .ref = \"grammar\" });" << std::endl;
            ss << "}" << std::endl;
        }
    }
    else if (has_or_term) {
        // reported above: the furthest alternative explains the failure
    }
    else {
        uint8_t tc = 0;
        for (uint8_t t = 0; t < terms.size(); t++) {
            auto term = terms[t];
            if (
                term.modifier != syntax::Term::Modifier::NONE
                && term.modifier != syntax::Term::Modifier::ONE_OR_N
            ) continue;
            if (tc > 0) ss << " else";
            tc++;
            ss << " if (ti <= " << +t << ") _STX__ERROR_REQUIRED(\"" << write_term_name(term, name) << "\")" << std::endl;
        }
    }
    // a rule written `@name` keeps what it matched, so an expansion of its name
    // reads that text again: the parameters it declares are the ones left out
    if (macro) {
        ss << "_STX_ADD_MACRO(\"" << name << "\")" << std::endl;
    }
    ss << ")\n" << std::endl;

    
    for (uint8_t t = 0; t < terms.size(); t++) {
        auto term = terms[t];
        if (term.type == syntax::Term::Type::GROUP) {
            std::ostringstream subname;
            subname << name << "_" << +t;
            ss << write_rule(subname.str(), term.children, "GROUP", config);
        }
        // the arguments of an expansion are a group rule each
        if (term.type == syntax::Term::Type::MACRO) {
            for (size_t k = 0; k < term.children.size(); k++) {
                std::ostringstream subname;
                subname << name << "_" << +t << "_" << k;
                ss << write_rule(subname.str(), { term.children[k] }, "GROUP", config);
            }
        }
    }
    
    return ss.str();
}

std::string write_fwd_declarations(const std::string& name, const std::vector<syntax::Term>& terms) {
    std::ostringstream cpp;
    cpp << "const CSTNode* parse_" << name << "(const std::string& input, uint32_t n, uint32_t i, uint8_t term, syntax::Context& ctx);" << std::endl;

    for (uint8_t t = 0; t < terms.size(); t++) {
        auto term = terms[t];
        if (term.type == syntax::Term::Type::GROUP) {
            std::ostringstream ss;
            ss << name << "_" << +t;
            cpp << write_fwd_declarations(ss.str(), term.children);
        }
        if (term.type == syntax::Term::Type::MACRO) {
            for (size_t k = 0; k < term.children.size(); k++) {
                std::ostringstream ss;
                ss << name << "_" << +t << "_" << k;
                cpp << write_fwd_declarations(ss.str(), { term.children[k] });
            }
        }
    }

    return cpp.str();
}

std::string write_macro_args(const std::string& name, const std::vector<syntax::Term>& terms) {
    std::ostringstream cpp;
    for (uint8_t t = 0; t < terms.size(); t++) {
        const auto& term = terms[t];
        if (term.type == syntax::Term::Type::GROUP) {
            std::ostringstream ss;
            ss << name << "_" << +t;
            cpp << write_macro_args(ss.str(), term.children);
        }
        if (term.type != syntax::Term::Type::MACRO) continue;
        // an expansion passes its arguments to the rules written for them
        cpp << "static const syntax::RuleFn args_" << name << "_" << +t << "[] = {";
        if (term.children.size() == 0) cpp << " nullptr";
        for (size_t k = 0; k < term.children.size(); k++) {
            if (k > 0) cpp << ",";
            cpp << " parse_" << name << "_" << +t << "_" << k;
        }
        cpp << " };" << std::endl;
    }
    return cpp.str();
}

static void check_terms(const syntax::Schema& schema, diag::Errors& errors, const std::string& rule, const std::vector<syntax::Term>& terms) {
    if (errors.size() > 0) return;

    for (const auto& term : terms) {
        if (term.type == syntax::Term::Type::GROUP) {
            check_terms(schema, errors, rule, term.children);
            continue;
        }
        // a macro can be declared outside the grammar, so its name is not checked
        if (term.type == syntax::Term::Type::MACRO) {
            check_terms(schema, errors, rule, term.children);
            continue;
        }
        if (term.type != syntax::Term::Type::IDENTIFIER) continue;
        if (schema.count(term.content) > 0) continue;

        errors.push_back({
            .kind = diag::Error::Kind::AST,
            .code = err::Code::EBNF_INVALID_CST_RULE,
            .refs = { term.content, rule }
        });
        return;
    }
}

/*
    Left recursion

    The parser written below reads a rule by calling the rules its terms name, at
    the position its own parse reached. A rule that can reach itself without a
    character having been read has no position to go on from: it calls itself
    forever, and the stack of the parser runs out.

    Nullability is what decides it: a term that can match nothing hands the
    position it was given to whatever comes after it, so a term that matches
    nothing but reads a rule puts that rule in the place of the one before it.
*/

// Whether a term can match without reading a character
static bool is_nullable(const syntax::Term& term, const std::unordered_map<std::string, bool>& nullable) {
    if (term.modifier == syntax::Term::Modifier::OPTIONAL) return true;
    if (term.modifier == syntax::Term::Modifier::ZERO_OR_N) return true;

    switch (term.type) {
        case syntax::Term::Type::LITERAL: return term.content.size() == 0;
        case syntax::Term::Type::CHARMAP: return false;
        case syntax::Term::Type::IDENTIFIER: {
            const auto found = nullable.find(term.content);
            return found != nullable.end() && found->second;
        }
        case syntax::Term::Type::GROUP: {
            // a group of alternatives matches nothing when one of them does
            bool empty = true;
            for (const auto& it : term.children) {
                if (it.type == syntax::Term::Type::OR) {
                    if (empty) return true;
                    empty = true;
                    continue;
                }
                if (!is_nullable(it, nullable)) empty = false;
            }
            return empty;
        }
        case syntax::Term::Type::MACRO: return false;
        case syntax::Term::Type::OR: return true;
    }
    return false;
}

// Whether every term of a sequence can match nothing, alternatives included
static bool is_nullable(const std::vector<syntax::Term>& terms, const std::unordered_map<std::string, bool>& nullable) {
    bool empty = true;
    for (const auto& it : terms) {
        if (it.type == syntax::Term::Type::OR) {
            if (empty) return true;
            empty = true;
            continue;
        }
        if (!is_nullable(it, nullable)) empty = false;
    }
    return empty;
}

// The rules a sequence can call before a character is read. An alternative ends
// where a term that reads a character is, since nothing after it can be first.
static void collect_first(const std::vector<syntax::Term>& terms, const std::unordered_map<std::string, bool>& nullable, std::vector<std::string>& out) {
    size_t begin = 0;
    for (size_t end = 0; end <= terms.size(); end++) {
        if (end < terms.size() && terms[end].type != syntax::Term::Type::OR) continue;

        for (size_t i = begin; i < end; i++) {
            const auto& it = terms[i];
            if (it.type == syntax::Term::Type::IDENTIFIER) out.push_back(it.content);
            else if (it.type == syntax::Term::Type::GROUP) collect_first(it.children, nullable, out);
            // a term that reads nothing hands the position to the one after it
            if (!is_nullable(it, nullable)) break;
        }

        begin = end + 1;
    }
}

// The rules each rule can call without a character having been read
static const std::unordered_map<std::string, std::vector<std::string>> first_rules(const syntax::Schema& schema) {
    // a rule matches nothing while it is not known to
    std::unordered_map<std::string, bool> nullable;
    for (const auto& rule : schema) nullable[rule.first] = false;

    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& rule : schema) {
            if (nullable[rule.first]) continue;
            if (!is_nullable(rule.second.terms, nullable)) continue;
            nullable[rule.first] = true;
            changed = true;
        }
    }

    std::unordered_map<std::string, std::vector<std::string>> first;
    for (const auto& rule : schema) collect_first(rule.second.terms, nullable, first[rule.first]);
    return first;
}

// Whether a rule can reach itself without a character having been read
static bool is_left_recursive(const std::string& name, const std::unordered_map<std::string, std::vector<std::string>>& first) {
    std::unordered_set<std::string> visited;
    std::vector<std::string> stack;
    const auto start = first.find(name);
    if (start == first.end()) return false;
    for (const auto& it : start->second) stack.push_back(it);

    while (stack.size() > 0) {
        const std::string next = stack.back();
        stack.pop_back();
        if (next == name) return true;
        if (!visited.insert(next).second) continue;
        const auto found = first.find(next);
        if (found == first.end()) continue;
        for (const auto& it : found->second) stack.push_back(it);
    }
    return false;
}

// The rules of a grammar the parser written for it cannot read, by name
static const std::vector<std::string> left_recursive_rules(const syntax::Schema& schema) {
    const auto first = first_rules(schema);
    std::set<std::string> names;
    for (const auto& rule : schema) {
        if (is_left_recursive(rule.first, first)) names.insert(rule.first);
    }
    return { names.begin(), names.end() };
}

syntax::writer::res_t syntax::write_parser(std::string langname, std::string def, const syntax::writer::Config& config) {
    auto res = syntax::parse(def);
    if (res.code != err::Code::OK) {
        delete res.schema;
        return {
            .code = err::Code::EBNF_SYNTAX_ERROR,
            .syntax_error_code = res.code,
            .errors = res.errors
        };
    }

    if (!res.schema->contains("grammar")) {
        delete res.schema;
        return {
            .code = err::Code::EBNF_NO_GRAMMAR_RULE,
            .syntax_error_code = err::Code::OK,
            .errors = { diag::ast_error(err::Code::EBNF_NO_GRAMMAR_RULE) }
        };
    }

    diag::Errors errors;
    for (const auto& rule : *res.schema) {
        check_terms(*res.schema, errors, rule.first, rule.second.terms);
        if (errors.size() > 0) break;
    }

    if (errors.size() > 0) {
        delete res.schema;
        return {
            .code = err::Code::EBNF_INVALID_CST_RULE,
            .syntax_error_code = err::Code::OK,
            .errors = errors
        };
    }

    // a rule the parser can reach again without a character having been read
    // cannot be read at all: report it instead of writing a parser that overflows
    // the stack on the first term of it that does not match
    const auto recursive = left_recursive_rules(*res.schema);
    if (recursive.size() > 0) {
        for (const auto& it : recursive) {
            errors.push_back({
                .kind = diag::Error::Kind::AST,
                .code = err::Code::EBNF_LEFT_RECURSION,
                .refs = { it }
            });
        }
        delete res.schema;
        return {
            .code = err::Code::EBNF_LEFT_RECURSION,
            .syntax_error_code = err::Code::OK,
            .errors = errors
        };
    }

    // HEADER

    std::ostringstream header;

    header << "#include \"cst.h\"" << std::endl;
    header << std::endl;
    header << "namespace " << langname << " {" << std::endl;
    header << "  const CSTNode parse(std::string input, syntax::Context* context = nullptr);" << std::endl;
    header << "}" << std::endl;

    // CPP

    std::ostringstream cpp;

    if (config.header_path.size()) {
        cpp << "#include \"" << config.header_path << "\"" << std::endl;
    }
    else {
        cpp << "#include \"" << langname << ".h\"" << std::endl;
    }
    cpp << std::endl;

    cpp << "#include \"syntax/impl.h\"" << std::endl;
    cpp << std::endl;
    cpp << "namespace " << langname << " {" << std::endl;
    cpp << std::endl;

    for (const auto& rule : *res.schema) {
        cpp << write_fwd_declarations(rule.first, rule.second.terms);
    //     cpp << "const CSTNode* parse_" << rule.first << "(const std::string& input, uint32_t n, uint32_t i, uint8_t term);" << std::endl;
    //     for (uint8_t t = 0; t < rule.second.terms.size(); t++) {
    //         auto term = rule.second.terms[t];
    //         if (term.type == syntax::Term::Type::GROUP) {
    //             cpp << "const CSTNode* parse_" << rule.first << "_" << +t << "(const std::string& input, uint32_t n, uint32_t i, uint8_t term);" << std::endl;
    //         }
    //     }
    }   
    cpp << std::endl;

    for (const auto& rule : *res.schema) {
        cpp << write_macro_args(rule.first, rule.second.terms);
    }
    cpp << std::endl;

    for (const auto& rule : *res.schema) {
        cpp << write_rule(
            rule.first,
            rule.second.terms,
            rule.first == "grammar" ? "GRAMMAR" : "RULE",
            config,
            rule.second.macro
        );
    }   

    cpp << "const CSTNode parse(std::string def, syntax::Context* context) {" << std::endl;
    // a document is a sequence of lines: the last one ends at end of input too,
    // so a grammar that ends rules with `eol` also accepts a missing final eol
    cpp << "  const uint32_t size = (uint32_t) def.size();" << std::endl;
    cpp << "  if (def.size() == 0 || (def.back() != '\\n' && def.back() != '\\r')) def += '\\n';" << std::endl;
    // the macros a document declares are its own, unless the parser was handed a
    // context to read them from and keep them in
    cpp << "  syntax::Context declared;" << std::endl;
    cpp << "  syntax::Context& ctx = context == nullptr ? declared : *context;" << std::endl;
    cpp << "  const CSTNode* node_ptr = parse_grammar(def, def.size(), 0, 0, ctx);" << std::endl;
    if (config.on_error == syntax::writer::Config::OnError::FAIL) {
        cpp << "  if (node_ptr == nullptr) return {" << std::endl;
        cpp << "    .kind = CSTNode::Kind::GRAMMAR," << std::endl;
        cpp << "    .errors = {{" << std::endl;
        cpp << "      .code = err::Code::CST_PARSING_FAILED," << std::endl;
        cpp << "      .pos = 0," << std::endl;
        cpp << "    }}" << std::endl;
        cpp << "  };" << std::endl;
    }
    cpp << "  auto node = *node_ptr;" << std::endl;
    cpp << "  delete node_ptr;" << std::endl;
    cpp << "  cst_clamp(node, size);" << std::endl;
    cpp << "  return node;" << std::endl;
    cpp << "}" << std::endl;
    cpp << std::endl;
    cpp << "}" << std::endl;

    return {
        .code = err::Code::OK,
        .syntax_error_code = err::Code::OK,
        .schema = res.schema,
        .header = header.str(),
        .cpp = cpp.str()
    };
}