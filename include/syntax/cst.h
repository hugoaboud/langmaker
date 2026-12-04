#pragma once

#include <cstdint>
// #include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "errors.h"
#include "core/color.h"
#include "core/json.h"

namespace CST {

    struct Node {
        enum Kind : uint8_t {
            GRAMMAR = 0x00,
            LITERAL,
            GROUP,
            RULE,

            /* The text nothing in the grammar reads: the errors of a node of this kind are
               the ones the parser could not place on a node of the grammar. */
            SYNTAX_ERROR
        } kind;
        std::string rule = {};
    
        // The term position on the PEG production rule which generated it
        uint8_t term = 0;
    
        // The node start and end position on file
        uint32_t start = 0;
        uint32_t end = 0;
    
        // Parent (filled after parsing full CST)
        const Node* parent = nullptr;
    
        // Children node
        std::vector<Node> children = {};
    
        // Errors
        // A node only stores it's own errors. It's parent only carries the "child_has_error" flag,
        // so errors are never reported twice.
        std::vector<err::CST::Error> errors = {};
        bool child_has_error = false;
    
        // The number of white spaces at the start of this node line. For identation-sensitive languages.
        uint8_t iden = 0;
    
        const char* kind_str() const {
            switch (this->kind) {
                case Kind::GRAMMAR: return "GRAMMAR";
                case Kind::LITERAL: return "LITERAL";
                case Kind::GROUP: return "GROUP";
                case Kind::RULE: return "RULE";
                case Kind::SYNTAX_ERROR: return "SYNTAX_ERROR";
            }
            return "";
        }
        
        bool has_errors() const {
            return this->errors.size() > 0 || this->child_has_error;
        }
    
        void collect_errors(std::vector<err::CST::Error>& out) const {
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
                case Kind::SYNTAX_ERROR: ss << COLOR_RED << "SYNTAX_ERROR" << COLOR_NC; break;
            }
            ss << " " << +this->term << " [" << this->start << ":" << this->end << "] " << COLOR_GRAY << "'" << input_format << "'" << COLOR_NC << "\n";
            
            for (const auto& error : this->errors) {
                for (uint16_t i = 0; i < depth+1; i++) {
                    ss << COLOR_RED << " ";
                }
                ss << error.message() << "\n" << COLOR_NC;
            }
    
            for (const auto& child : this->children) {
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
            ss << ",\"iden\":" << this->iden;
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
    
    /** Links every node to its parent; call it once, after parsing. */
    inline void link_parents(Node& node, const Node* parent = nullptr) {
        node.parent = parent;
        for (auto& it : node.children) link_parents(it, &node);
    }
}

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
        CST::Node::Kind node_kind = CST::Node::Kind::LITERAL;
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