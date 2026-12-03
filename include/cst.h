#ifndef LANGMAKER_CST_H
#define LANGMAKER_CST_H

#include <cstdint>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "errors.h"

#define COLOR_CYAN "\033[36m"
#define COLOR_YELLOW "\033[33m"
#define COLOR_PURPLE "\033[35m"
#define COLOR_GRAY "\033[30m"
#define COLOR_RED "\033[31m"
#define COLOR_NC "\033[0m"

inline const std::string json_escape(const std::string& input) {
    static const char* hex = "0123456789abcdef";
    std::ostringstream ss;
    for (const auto it : input) {
        switch (it) {
            case '"': ss << "\\\""; break;
            case '\\': ss << "\\\\"; break;
            case '\b': ss << "\\b"; break;
            case '\f': ss << "\\f"; break;
            case '\n': ss << "\\n"; break;
            case '\r': ss << "\\r"; break;
            case '\t': ss << "\\t"; break;
            default: {
                if ((uint8_t) it < 0x20) ss << "\\u00" << hex[((uint8_t) it) >> 4] << hex[((uint8_t) it) & 0xf];
                else ss << it;
                break;
            }
        }
    }
    return ss.str();
}

struct CSTError {
    err::Code code = err::Code::OK;
    uint32_t pos = 0;
    // The term the rule stopped at: its index in the rule, and in the rule of
    // the last child that matched.
    uint16_t pi = 0;
    uint8_t ti = 0;
    /**
        The text the message of the code interpolates: a string literal, owned by
        the generated parser that raised the error.
    */
    const char* ref = nullptr;

    const char* code_str() const {
        return err::name(this->code);
    }

    const std::string message() const {
        return err::format(this->code, std::vector<std::string>{ this->ref == nullptr ? "" : this->ref });
    }

    const std::string to_json() const {
        std::ostringstream ss;
        ss << "{\"code\":\"" << this->code_str() << '"';
        ss << ",\"pos\":" << this->pos;
        ss << ",\"pi\":" << +this->pi;
        ss << ",\"ti\":" << +this->ti;
        ss << ",\"message\":\"" << json_escape(this->message()) << "\"}";
        return ss.str();
    }
};

struct CSTNode {
    enum Kind {
        GRAMMAR = 0x00,
        LITERAL,
        GROUP,
        RULE
    } kind;
    std::string rule = {};

    uint8_t term = 0;
    uint32_t start = 0;
    uint32_t end = 0;

    std::vector<CSTNode> children = {};
    std::vector<CSTError> errors = {};
    // A rule that could not match: `end` is then how far it got, and the node is
    // dropped by the rule that required it, which recovers from that position.
    bool failed = false;
    // Set by cst_set_parents() once the tree is complete, so a GSF selector can
    // step up with `^`. Copies of a node do not carry it.
    const CSTNode* parent = nullptr;
    // A descendant has errors: errors are never copied to this node, this flag
    // only lets the parser know that a child failed.
    bool errors_below = false;

    // For identation-sensitive languages
    uint8_t tab = 0;

    // A node that stands for a parameter of a macro: the text it matched is the
    // one an expansion of the macro passes, so the macro does not keep it.
    bool parameter = false;

    const char* kind_str() const {
        switch (this->kind) {
            case Kind::GRAMMAR: return "GRAMMAR";
            case Kind::LITERAL: return "LITERAL";
            case Kind::GROUP: return "GROUP";
            case Kind::RULE: return "RULE";
        }
        return "";
    }
    
    bool has_errors() const {
        return this->errors.size() > 0 || this->errors_below;
    }

    void collect_errors(std::vector<CSTError>& out) const {
        for (const auto& it : this->errors) out.push_back(it);
        for (const auto& it : this->children) it.collect_errors(out);
    }

    std::string text(std::string file) const {
        return file.substr(this->start, this->end-this->start);
    }

    std::string to_str(std::string file, uint16_t depth = 0) const {
        std::ostringstream ss;
        if (this->errors.size()) ss << COLOR_RED << "!" << COLOR_NC;
        else  ss << " ";


        std::string input_format = std::string(this->end-this->start, ' ');
        for (uint16_t i = this->start; i < this->end; i++) {
            if (file[i] == '\n') input_format[i-this->start] = '\\';
            else input_format[i-this->start] = file[i];
        }

        for (uint16_t i = 0; i < depth; i++) {
            ss << " ";
        }
        switch (this->kind) {
            case Kind::GRAMMAR: ss << COLOR_CYAN << "GRAMMAR" << COLOR_NC; break;
            case Kind::LITERAL: ss << COLOR_GRAY << "LITERAL"; break;
            case Kind::GROUP: ss << COLOR_YELLOW << "GROUP" << COLOR_NC; break;
            case Kind::RULE: ss << COLOR_PURPLE << "RULE(" << this->rule << ")"  << COLOR_NC; break;
        }
        ss << " " << +this->term << " [" << this->start << ":" << this->end << "] " << COLOR_GRAY << "'" << input_format << "'" << COLOR_NC << "\n";
        
        for (const auto& error : this->errors) {
            for (uint16_t i = 0; i < depth+1; i++) {
                ss << COLOR_RED << " ";
            }
            ss << "[" << error.pi << "] t" << +error.ti << " : " << error.message() << "\n" << COLOR_NC;
        }

        for (const auto& child : this->children) {
            if (child.kind == CSTNode::Kind::LITERAL) continue;
            if (child.rule == "letter") continue;
            if (child.rule == "ws") continue;
            if (child.rule == "eol") continue;
            ss << child.to_str(file, depth+1);
        }
        return ss.str();
    }

    std::string to_json(std::string file) const {
        std::ostringstream ss;
        ss << "{\"kind\":\"" << this->kind_str() << '"';
        ss << ",\"rule\":\"" << json_escape(this->rule) << '"';
        ss << ",\"term\":" << +this->term;
        ss << ",\"start\":" << this->start;
        ss << ",\"end\":" << this->end;
        ss << ",\"text\":\"" << json_escape(this->text(file)) << '"';
        if (this->errors.size() > 0) {
            ss << ",\"errors\":[";
            for (size_t i = 0; i < this->errors.size(); i++) {
                if (i > 0) ss << ',';
                ss << this->errors[i].to_json();
            }
            ss << ']';
        }
        if (this->children.size() > 0) {
            ss << ",\"children\":[";
            for (size_t i = 0; i < this->children.size(); i++) {
                if (i > 0) ss << ',';
                ss << this->children[i].to_json(file);
            }
            ss << ']';
        }
        ss << '}';
        return ss.str();
    }
};

namespace syntax {

/**
    A macro as the text it matched: the nodes of that text in order, and where the
    parameters of the macro were, whose text the expansion that uses it passes.
*/
struct MacroStep {
    enum Kind {
        TEXT = 0x00,
        PARAMETER
    } kind = Kind::TEXT;

    /* What the text matched, kept so an expansion reads it again as the node the
       macro was written with. A parameter holds no text: the expansion passes it. */
    CSTNode::Kind node_kind = CSTNode::Kind::LITERAL;
    uint8_t term = 0;
    std::string rule = {};
    std::string text = {};
};

typedef std::vector<MacroStep> Macro;

/**
    What a parser holds before it reads: the macros its rules declare as it goes,
    and the ones it was handed, by the name of the rule they were declared with.
*/
struct Context {
    std::unordered_map<std::string, std::vector<Macro>> macros = {};
};

}

/** Links every node to its parent; call it once, after parsing. */
inline void cst_set_parents(CSTNode& node, const CSTNode* parent = nullptr) {
    node.parent = parent;
    for (auto& it : node.children) cst_set_parents(it, &node);
}

/**
    Keeps every range inside the input. The parser reads one virtual null past the
    end, which is how a rule can accept end of input with `[#x00]`: the character
    that matched it is not part of the text.
*/
inline void cst_clamp(CSTNode& node, uint32_t size) {
    if (node.start > size) node.start = size;
    if (node.end > size) node.end = size;
    for (auto& it : node.children) cst_clamp(it, size);
}

#endif
