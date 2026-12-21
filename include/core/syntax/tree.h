#pragma once

#include <cstdint>
#include <cstring>
#include <memory>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>
#include "errors.h"
#include "util/color.h"
#include "util/json.h"

namespace langmaker::CST {

    struct Node;

    /** The name of the rule a node was read by. It is the name a grammar holds, and not a
        text of the node: a node holds where the name is, and two names are the same name
        where they are the same text. */
    struct Name {
        const char* text = "";

        Name() = default;
        Name(const char* text): text(text) {}

        bool operator==(const Name& other) const {
            return this->text == other.text || std::strcmp(this->text, other.text) == 0;
        }
        bool operator!=(const Name& other) const { return !(*this == other); }
        bool operator==(const char* other) const { return std::strcmp(this->text, other) == 0; }
        bool operator!=(const char* other) const { return !(*this == other); }

        bool empty() const { return this->text == nullptr || this->text[0] == '\0'; }
        uint32_t size() const { return this->text == nullptr ? 0 : (uint32_t) std::strlen(this->text); }
        const char* c_str() const { return this->text == nullptr ? "" : this->text; }
    };

    inline bool operator==(const char* one, const Name& other) { return other == one; }
    inline bool operator!=(const char* one, const Name& other) { return other != one; }
    inline std::ostream& operator<<(std::ostream& out, const Name& name) { return out << name.c_str(); }

    /** The nodes a node holds: they are a range of the store of the tree, so a node holds the
        nodes below it as where they start and how many they are, and no node holds a list of
        its own. */
    struct Kids {
        const Node* at = nullptr;
        uint32_t count = 0;

        size_t size() const { return this->count; }
        bool empty() const { return this->count == 0; }
        const Node& operator[](const size_t index) const;
        const Node* begin() const { return this->at; }
        const Node* end() const;
    };

    /** The errors of a node: they are a range of the store of the tree, which says how many
        they are by the number kept before them, so a node holds where they are and no list of
        them, and a node of a tree which read no error holds nothing at all. */
    struct Errors {
        /* How many errors are there, and the errors themselves, which start where the count
           and the bytes which keep them on their own boundary end. */
        const uint32_t* at = nullptr;

        size_t size() const { return this->at == nullptr ? 0 : this->at[0]; }
        bool empty() const { return this->at == nullptr || this->at[0] == 0; }
        const err::CST::Error* begin() const;
        const err::CST::Error* end() const;
        const err::CST::Error& operator[](const size_t index) const { return this->begin()[index]; }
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
        };

        // the fields are written in the order they are the largest of, so a node of a tree
        // is no more bytes than the ones it holds

        // Parent (filled after parsing full CST)
        const Node* parent = nullptr;

        // Children node, which a rule reads once and every node which holds it holds
        Kids children = {};

        // Errors
        // A node only stores it's own errors. It's parent only carries the "child_has_error" flag,
        // so errors are never reported twice.
        Errors errors = {};

        // Name of CST rule
        Name rule = {};

        // The node start and end position on file
        uint32_t start = 0;
        uint32_t end = 0;

        // Kind of CST node
        Kind kind = GRAMMAR;

        // The term position on the PEG production rule which generated it
        uint8_t term = 0;

        // The number of white spaces at the start of this node line. For identation-sensitive languages.
        uint8_t iden = 0;

        // Whether a node below this one holds an error, so errors are never reported twice
        bool child_has_error = false;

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

        std::string text(const std::string& file) const {
            return file.substr(this->start, this->end - this->start);
        }

        std::string to_str(const std::string& file, uint16_t depth = 0) const {
            std::ostringstream ss;
            if (this->errors.size()) ss << COLOR_RED << "!" << COLOR_NC;
            else  ss << " [" << (uint16_t) iden << "]";

            std::string input_format = std::string(this->end - this->start, ' ');
            for (uint16_t i = this->start; i < this->end; i++) {
                if (file[i] == '\n') input_format[i - this->start] = '\\';
                else input_format[i - this->start] = file[i];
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
                for (uint16_t i = 0; i < depth + 1; i++) {
                    ss << COLOR_RED << " ";
                }
                ss << error.message() << "\n" << COLOR_NC;
            }

            for (const auto& child : this->children) {
                ss << child.to_str(file, depth + 1);
            }
            return ss.str();
        }

        std::string to_json(const std::string& file) const {
            std::ostringstream ss;
            ss << "{\"kind\":\"" << this->kind_str() << '"';
            ss << ",\"rule\":\"" << json_escape(this->rule.c_str()) << '"';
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

    /** Where the nodes of a tree are kept: the tree of a document is one store, of blocks of
        nodes, so a node allocates nothing of its own, the nodes below a node are a range of
        the store, and the tree of a document is freed at once.

        The store holds the nodes of the tree, which are kept until the tree ends, and the
        nodes a rule reads the terms of it into, which are read into again by the next rule
        which reads there: a rule reads the nodes of its terms into the level of it, and
        reads them into the tree where the rule ends. */
    struct Store {

        /** How many nodes a block of the store holds, which is the room the nodes of a text
            are read into before another block is made. */
        static constexpr uint32_t BLOCK = 1u << 14;

        /* The nodes of the tree, which are no range of a level. */
        std::vector<Node*> blocks = {};
        uint32_t in_block = BLOCK;
        uint32_t block_size = BLOCK;

        /* The nodes a rule reads the terms of it into, which are a stack: a level is a range
           of it, and where the rule ends, the range is the tree and the stack is read into
           again. No node of a tree points into the level: a node which holds nodes holds
           them as a range of the tree, so a level which grows moves them where it reads them,
           and a range of a level is a range of nodes next to each other. */
        std::vector<Node> level = {};

        /* The errors a node of the tree holds, which are kept as a list of them: a list is
           the number of them and the errors after it, on their own boundary. */
        static constexpr uint32_t ERROR_WORDS = (uint32_t) ((sizeof(err::CST::Error) + 3) / 4);
        std::vector<uint32_t*> error_blocks = {};
        /* The lists of errors which are read into the blocks, which are the ones a text being
           written read: a list is destroyed where the store is, and a text which is read holds
           no error at all. */
        std::vector<std::pair<err::CST::Error*, uint32_t>> error_lists = {};
        uint32_t error_in_block = 0;
        uint32_t error_block_size = BLOCK * ERROR_WORDS;

        Store() = default;
        Store(const Store&) = delete;
        Store& operator=(const Store&) = delete;
        ~Store();

        /** Where a number of nodes are kept, which are a range of the store until it is
            freed: a range is a range of one block, so a block which holds no room for it is
            made for it. */
        Node* nodes(const uint32_t count);

        /** A node of the level being read, which is where a reading of it keeps the nodes of
            it, and where a node reads one of them. */
        const Node& level_at(const uint32_t at) const { return this->level[at]; }
        Node& level_node(const uint32_t at) { return this->level[at]; }

        /** Reads a node into the level being read, which is where the terms of a rule read
            the nodes of them. */
        void level_push(Node&& node) { this->level.push_back(std::move(node)); }

        /** Where a node of the level being read is written: a node of a tree is built where
            it is read, and is no node which is read and then moved. */
        Node& level_emplace() { return this->level.emplace_back(); }

        /** How many nodes the level being read holds, and where it is read into again. */
        uint32_t level_size() const { return (uint32_t) this->level.size(); }
        void level_rewind(const uint32_t at) { this->level.resize(at); }

        /** Where a number of errors are kept, which a node of the tree holds: the count of
            them is kept before them. */
        const uint32_t* errors(const uint32_t count);

        /** Writes an error where the ones a list of them reads are kept. */
        static err::CST::Error* errors_of(const uint32_t* at);
    };

    // The nodes below a node, and the store of a tree

    inline const Node& Kids::operator[](const size_t index) const { return this->at[index]; }
    inline const Node* Kids::end() const { return this->at + this->count; }

    inline const err::CST::Error* Errors::begin() const {
        return this->at == nullptr ? nullptr : Store::errors_of(this->at);
    }

    inline const err::CST::Error* Errors::end() const {
        return this->at == nullptr ? nullptr : Store::errors_of(this->at) + this->at[0];
    }

    inline err::CST::Error* Store::errors_of(const uint32_t* at) {
        return (err::CST::Error*) (at + 2);
    }

    inline Store::~Store() {
        for (const auto& [at, count] : this->error_lists) {
            for (uint32_t one = 0; one < count; one++) at[one].~Error();
        }
        for (Node* block : this->blocks) delete[] block;
        for (uint32_t* block : this->error_blocks) delete[] block;
    }

    inline Node* Store::nodes(const uint32_t count) {
        if (this->blocks.empty() || this->in_block + count > this->block_size) {
            this->block_size = count > BLOCK ? count : BLOCK;
            this->blocks.push_back(new Node[this->block_size]);
            this->in_block = 0;
        }
        Node* out = this->blocks.back() + this->in_block;
        this->in_block += count;
        return out;
    }

    inline const uint32_t* Store::errors(const uint32_t count) {
        if (count == 0) return nullptr;
        // a list of errors is the count of them and the errors after it, which start where
        // the count and the bytes which keep them on their own boundary end
        const uint32_t words = 2 + count * ERROR_WORDS;
        if (this->error_blocks.empty() || this->error_in_block + words > this->error_block_size) {
            this->error_block_size = words > BLOCK * ERROR_WORDS ? words : BLOCK * ERROR_WORDS;
            this->error_blocks.push_back(new uint32_t[this->error_block_size]);
            this->error_in_block = 0;
        }
        uint32_t* out = this->error_blocks.back() + this->error_in_block;
        this->error_in_block += words;
        out[0] = count;
        // the lists of errors are read where they are kept, and a list is a range which says
        // how many errors are in it by the number kept before them
        const uint32_t* held = out;
        err::CST::Error* at = errors_of(held);
        for (uint32_t one = 0; one < count; one++) new (&at[one]) err::CST::Error();
        this->error_lists.emplace_back(at, count);
        return held;
    }

    /** Links every node to its parent; call it once, after parsing. */
    inline void link_parents(const Node* node, const Node* parent = nullptr) {
        const_cast<Node*>(node)->parent = parent;
        for (const Node& it : node->children) link_parents(&it, node);
    }
}
