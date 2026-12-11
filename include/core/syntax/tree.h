#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "errors.h"
#include "util/color.h"
#include "util/json.h"

namespace langmaker::CST {

    struct Node;

    /** The nodes a node holds. A rule read at a place reads one tree, and every node which
        holds that rule at that place holds the tree it read: the tree of a document is held
        once, and read by each of the nodes it is written under, instead of being copied into
        every node which holds it, which is what a text of thousands of lines costs. */
    struct Kids {
        std::shared_ptr<std::vector<Node>> held = nullptr;

        size_t size() const;
        bool empty() const;
        const Node& operator[](const size_t at) const;
        Node& operator[](const size_t at);
        const Node* begin() const;
        const Node* end() const;

        /** The nodes, and the list of them a node which builds a tree adds to. */
        const std::vector<Node>& list() const;
        std::vector<Node>& list();

        /** Holds the nodes of a list, which are no longer the list of the caller. */
        void set(std::vector<Node>&& nodes);

        /** Holds the nodes of a list as it is, which is what a tree read at a place is held
            by every node which reads it. */
        void operator=(const Kids& other) { this->held = other.held; }
    };

    struct Node {

        // Kind of CST node
        enum Kind : uint8_t {
            GRAMMAR = 0x00,
            LITERAL,
            GROUP,
            RULE,

            /* The text nothing in the grammar reads: the errors of a node of this kind are
               the ones the parser could not place on a node of the grammar. */
            SYNTAX_ERROR
        } kind;

        // Name of CST rule
        std::string rule = {};
    
        // The term position on the PEG production rule which generated it
        uint8_t term = 0;
    
        // The node start and end position on file
        uint32_t start = 0;
        uint32_t end = 0;
    
        // Parent (filled after parsing full CST)
        const Node* parent = nullptr;
    
        // Children node, which a rule reads once and every node which holds it holds
        Kids children = {};
    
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
            else  ss << " [" << (uint16_t) iden << "]";
    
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
            // a byte is written as a number, and not as the character it holds
            ss << ",\"iden\":" << +this->iden;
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
    
    // The nodes a node holds

    inline size_t Kids::size() const { return this->held == nullptr ? 0 : this->held->size(); }
    inline bool Kids::empty() const { return this->held == nullptr || this->held->empty(); }
    inline const Node& Kids::operator[](const size_t at) const { return (*this->held)[at]; }
    inline Node& Kids::operator[](const size_t at) { return (*this->held)[at]; }
    inline const Node* Kids::begin() const { return this->held == nullptr ? nullptr : this->held->data(); }
    inline const Node* Kids::end() const { return this->held == nullptr ? nullptr : this->held->data() + this->held->size(); }
    inline std::vector<Node>& Kids::list() { return *this->held; }

    inline const std::vector<Node>& Kids::list() const {
        static const std::vector<Node> none = {};
        return this->held == nullptr ? none : *this->held;
    }

    inline void Kids::set(std::vector<Node>&& nodes) {
        // a node which read no text holds no list of nodes, and one which read a text holds
        // the list of it as it was read
        if (nodes.empty()) {
            this->held = nullptr;
            return;
        }
        this->held = std::make_shared<std::vector<Node>>(std::move(nodes));
    }

    /** Links every node to its parent; call it once, after parsing. */
    inline void link_parents(Node& node, const Node* parent = nullptr) {
        node.parent = parent;
        if (node.children.held == nullptr) return;
        for (auto& it : node.children.list()) link_parents(it, &node);
    }
}
