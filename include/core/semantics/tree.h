#pragma once

#include <cstdint>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "errors.h"
#include "util/color.h"
#include "util/json.h"

/*
    Semantics : AST

    The ast of a document: what a semantics parser builds out of the cst of it. A node
    holds its props by the name the gsf gives them, and a prop holds the node, the nodes,
    the map of nodes, or the value which the transform of it read.
*/

namespace langmaker::AST {

    /** A value a prop holds: a text, a number, a boolean, or a reference. */
    struct Data {
        enum Kind : uint8_t {
            STRING = 0x00,
            NUMBER,
            BOOLEAN,
            /** A reference: a text which names a node of the ast, which `path` says the
                ast expression of. */
            REF
        } kind = STRING;

        union Value {
            const char* string;
            int64_t number;
            bool boolean;
        } value = {};

        // Where the value was read from, which is the text of it as well
        uint32_t start = 0;
        uint32_t end = 0;

        /** What each cst selector on the right of the ast expression read, in the order the
            conditions are read: a reference keeps the cst node it was read of by them. */
        std::vector<std::string> cst = {};

        std::string text(std::string file) const {
            if (this->end <= this->start) return "";
            return file.substr(this->start, this->end - this->start);
        }

        /** The ast expression a reference is resolved by. A value which is no reference
            names nothing. */
        std::string path() const {
            return this->kind == REF && this->value.string != nullptr ? this->value.string : "";
        }
    };

    /** The json of a reference: what it is, where it was read, the text of it, and the ast
        expression it names, which is what a reader of a tree resolves it with. */
    inline std::string ref_json(const char* path, const uint32_t start, const uint32_t end, std::string text) {
        std::ostringstream ss;
        ss << "{\"kind\":\"ref\",\"start\":" << start;
        ss << ",\"end\":" << end << ",\"text\":\"" << json_escape(text) << '"';
        ss << ",\"target\":\"" << json_escape(path == nullptr ? "" : path) << "\"}";
        return ss.str();
    }

    /** The json of a value a prop holds: what it is, where it was read, and the text of it. */
    inline std::string data_json(const char* kind, const uint32_t start, const uint32_t end, std::string text) {
        std::ostringstream ss;
        ss << "{\"kind\":\"" << kind << "\",\"start\":" << start;
        ss << ",\"end\":" << end << ",\"text\":\"" << json_escape(text) << "\"}";
        return ss.str();
    }

    /** A node of the ast, before a semantics schema says what it holds. */
    struct node_t {
        // The node start and end position on file
        uint32_t start = 0;
        uint32_t end = 0;

        // Parent (filled after parsing full AST)
        const node_t* parent = nullptr;
        
        // Errors
        // A node only stores it's own errors. It's parent only carries the "child_has_error" flag,
        // so errors are never reported twice.
        std::vector<err::AST::Error> errors = {};
        bool child_has_error = false;
       
        bool has_errors() const {
            return this->errors.size() > 0 || this->child_has_error;
        }
        
        std::string text(std::string file) const {
            if (this->end <= this->start) return "";
            return file.substr(this->start, this->end - this->start);
        }
    };

#ifdef RUNTIME_MODE
// On runtime mode, Node is what the parser actually returns.
// It's kind is a number, from a schema.
// It contains a map of properties, acessible with the .at() method.

    struct Node;

    /**
        What a prop of a node holds: one node, the nodes of a list, the nodes of a map
        by their key, or a value. A prop owns the node of it, so a tree frees itself.
    */
    struct Prop {
        enum Kind : uint8_t {
            NODE = 0x00,
            VECTOR,
            MAP,
            DATA,
            /* A list or a map of values, which the props of a prop of many values hold:
               a text, a number, a flag, or a reference, as one value is held. */
            VALUES,
            DATA_MAP
        } kind = NODE;

        typedef std::vector<Node> Nodes;
        typedef std::unordered_map<std::string, Node> Entries;
        typedef std::vector<Data> Values;
        typedef std::unordered_map<std::string, Data> DataEntries;

        /** The props build and destroy the member their kind names, as a union cannot. */
        union Value {
            Node* node;
            Nodes vector;
            Entries map;
            Data data;
            Values values;
            DataEntries data_map;

            Value(): node(nullptr) {}
            ~Value() {}
        } value;

        Prop() = default;
        ~Prop();

        Prop(const Prop& other);
        Prop(Prop&& other) noexcept;

        Prop& operator=(const Prop& other);
        Prop& operator=(Prop&& other) noexcept;

        std::string text(std::string file) const;
        void collect_errors(std::vector<err::AST::Error>& out) const;
        void link_parents(const Node* parent);

        private:

            /** Destroys what the kind of the prop holds. */
            void destroy();

            void copy(const Prop& other);
            void take(Prop& other);
    };

    struct Node : public node_t {

        // AST node kind, the index of the rule on the semantics schema
        uint8_t kind = 0;

        // Properties
        std::unordered_map<std::string, Prop> props = {};

        const Prop* at(const char* key) const {
            const auto found = this->props.find(key);
            return found == this->props.end() ? nullptr : &found->second;
        }

        const char* kind_str(const char* const* kinds, const size_t count) const {
            return this->kind < count ? kinds[this->kind] : "?";
        }

        void collect_errors(std::vector<err::AST::Error>& out) const {
            for (const auto& it : this->errors) out.push_back(it);
            for (const auto& it : this->props) it.second.collect_errors(out);
        }

        /** Links every node to its parent; call it once, after parsing. */
        void link_parents(const Node* parent = nullptr) {
            this->parent = parent;
            for (auto& it : this->props) it.second.link_parents(this);
        }

        std::string to_str(std::string file, uint16_t depth = 0) const {
            std::ostringstream ss;
            for (uint16_t i = 0; i < depth; i++) ss << " ";
            ss << +this->kind << " [" << this->start << ":" << this->end << "]\n";

            for (const auto& [key, prop] : this->props) {
                for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
                ss << key << ": ";

                switch (prop.kind) {
                    case Prop::DATA:
                        switch (prop.value.data.kind) {
                            case Data::STRING: ss << "'" << prop.value.data.text(file) << "'"; break;
                            case Data::NUMBER: ss << prop.value.data.value.number; break;
                            case Data::BOOLEAN: ss << (prop.value.data.value.boolean ? "true" : "false"); break;
                        }
                        ss << "\n";
                        break;
                    case Prop::NODE: ss << "\n" << prop.value.node->to_str(file, depth + 1); break;
                    case Prop::VECTOR:
                        ss << prop.value.vector.size() << " nodes\n";
                        for (const auto& it : prop.value.vector) ss << it.to_str(file, depth + 1);
                        break;
                    case Prop::MAP:
                        ss << prop.value.map.size() << " entries\n";
                        for (const auto& it : prop.value.map) {
                            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
                            ss << it.first << ":\n" << it.second.to_str(file, depth + 1);
                        }
                        break;
                    case Prop::VALUES:
                        ss << prop.value.values.size() << " values\n";
                        for (const auto& it : prop.value.values) {
                            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
                            ss << it.text(file) << "\n";
                        }
                        break;
                    case Prop::DATA_MAP:
                        ss << prop.value.data_map.size() << " entries\n";
                        for (const auto& it : prop.value.data_map) {
                            for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
                            ss << it.first << ": " << it.second.text(file) << "\n";
                        }
                        break;
                }
            }

            for (const auto& error : this->errors) {
                for (uint16_t i = 0; i < depth + 1; i++) ss << " ";
                ss << error.code_str() << ": " << error.message() << "\n";
            }

            return ss.str();
        }

        /** The json of a tree, as the language which read it names its rules: a tree read
            without them says the index of the rule instead, which is the kind of a node. */
        std::string to_json(std::string file, const char* const* kinds = nullptr, const size_t count = 0) const {
            std::ostringstream ss;
            if (kinds == nullptr) ss << "{\"kind\":" << +this->kind;
            else ss << "{\"kind\":\"" << json_escape(this->kind_str(kinds, count)) << '"';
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
            {
                // a node always says the props it holds, so a reader of a tree tells a node
                // from the value of a prop, which holds a text or a reference and no props
                ss << ",\"props\":{";
                bool first = true;
                for (const auto& [key, prop] : this->props) {
                    if (!first) ss << ',';
                    first = false;
                    ss << '"' << json_escape(key) << "\":";

                    switch (prop.kind) {
                        case Prop::DATA:
                            switch (prop.value.data.kind) {
                                case Data::STRING:
                                    // an enum names its branch, and holds no text of the
                                    // document: the branch is what the reader is told of it
                                    if (prop.value.data.value.string != nullptr && prop.value.data.start == prop.value.data.end) {
                                        ss << '"' << json_escape(prop.value.data.value.string) << '"';
                                        break;
                                    }
                                    ss << data_json("text", prop.value.data.start, prop.value.data.end, prop.value.data.text(file));
                                    break;
                                case Data::REF:
                                    // a reference says it is one, and the rule it names, so a
                                    // reader of a tree finds the node it refers to
                                    ss << ref_json(prop.value.data.value.string, prop.value.data.start, prop.value.data.end, prop.value.data.text(file));
                                    break;
                                case Data::NUMBER: ss << prop.value.data.value.number; break;
                                case Data::BOOLEAN: ss << (prop.value.data.value.boolean ? "true" : "false"); break;
                            }
                            break;
                        case Prop::NODE: ss << prop.value.node->to_json(file, kinds, count); break;
                        case Prop::VECTOR: {
                            ss << '[';
                            for (size_t i = 0; i < prop.value.vector.size(); i++) {
                                if (i > 0) ss << ',';
                                ss << prop.value.vector[i].to_json(file, kinds, count);
                            }
                            ss << ']';
                            break;
                        }
                        case Prop::MAP: {
                            ss << '{';
                            bool entry = true;
                            for (const auto& it : prop.value.map) {
                                if (!entry) ss << ',';
                                entry = false;
                                ss << '"' << json_escape(it.first) << "\":" << it.second.to_json(file, kinds, count);
                            }
                            ss << '}';
                            break;
                        }
                        case Prop::VALUES: {
                            ss << '[';
                            for (size_t i = 0; i < prop.value.values.size(); i++) {
                                if (i > 0) ss << ',';
                                const Data& data = prop.value.values[i];
                                switch (data.kind) {
                                    case Data::STRING:
                                        if (data.value.string != nullptr && data.start == data.end) {
                                            ss << '"' << json_escape(data.value.string) << '"';
                                            break;
                                        }
                                        ss << data_json("text", data.start, data.end, data.text(file));
                                        break;
                                    case Data::REF: ss << ref_json(data.value.string, data.start, data.end, data.text(file)); break;
                                    case Data::NUMBER: ss << data.value.number; break;
                                    case Data::BOOLEAN: ss << (data.value.boolean ? "true" : "false"); break;
                                }
                            }
                            ss << ']';
                            break;
                        }
                        case Prop::DATA_MAP: {
                            ss << '{';
                            bool entry = true;
                            for (const auto& it : prop.value.data_map) {
                                if (!entry) ss << ',';
                                entry = false;
                                ss << '"' << json_escape(it.first) << "\":";
                                const Data& data = it.second;
                                switch (data.kind) {
                                    case Data::STRING:
                                        if (data.value.string != nullptr && data.start == data.end) {
                                            ss << '"' << json_escape(data.value.string) << '"';
                                            break;
                                        }
                                        ss << data_json("text", data.start, data.end, data.text(file));
                                        break;
                                    case Data::REF: ss << ref_json(data.value.string, data.start, data.end, data.text(file)); break;
                                    case Data::NUMBER: ss << data.value.number; break;
                                    case Data::BOOLEAN: ss << (data.value.boolean ? "true" : "false"); break;
                                }
                            }
                            ss << '}';
                            break;
                        }
                    }
                }
                ss << '}';
            }

            ss << '}';
            return ss.str();
        }
    };

    inline Prop::~Prop() { this->destroy(); }

    inline Prop::Prop(const Prop& other) { this->copy(other); }
    inline Prop::Prop(Prop&& other) noexcept { this->take(other); }

    inline Prop& Prop::operator=(const Prop& other) {
        if (this != &other) { this->destroy(); this->copy(other); }
        return *this;
    }

    inline Prop& Prop::operator=(Prop&& other) noexcept {
        if (this != &other) { this->destroy(); this->take(other); }
        return *this;
    }

    inline std::string Prop::text(std::string file) const {
        switch (this->kind) {
            case Prop::NODE: return this->value.node == nullptr ? "" : this->value.node->text(file);
            case Prop::DATA: return this->value.data.text(file);
            default: return "";
        }
    }

    inline void Prop::collect_errors(std::vector<err::AST::Error>& out) const {
        switch (this->kind) {
            case Prop::NODE:
                if (this->value.node != nullptr) this->value.node->collect_errors(out);
                break;
            case Prop::VECTOR:
                for (const auto& it : this->value.vector) it.collect_errors(out);
                break;
            case Prop::MAP:
                for (const auto& it : this->value.map) it.second.collect_errors(out);
                break;
            case Prop::DATA:
            case Prop::VALUES:
            case Prop::DATA_MAP: break;
        }
    }

    inline void Prop::destroy() {
        switch (this->kind) {
            case Prop::NODE: delete this->value.node; this->value.node = nullptr; break;
            case Prop::VECTOR: this->value.vector.~Nodes(); break;
            case Prop::MAP: this->value.map.~Entries(); break;
            case Prop::DATA: this->value.data.~Data(); break;
            case Prop::VALUES: this->value.values.~Values(); break;
            case Prop::DATA_MAP: this->value.data_map.~DataEntries(); break;
        }
    }

    inline void Prop::copy(const Prop& other) {
        this->kind = other.kind;
        switch (this->kind) {
            case Prop::NODE:
                new (&this->value.node) Node*(other.value.node == nullptr ? nullptr : new Node(*other.value.node));
                break;
            case Prop::VECTOR: new (&this->value.vector) Nodes(other.value.vector); break;
            case Prop::MAP: new (&this->value.map) Entries(other.value.map); break;
            case Prop::DATA: new (&this->value.data) Data(other.value.data); break;
            case Prop::VALUES: new (&this->value.values) Values(other.value.values); break;
            case Prop::DATA_MAP: new (&this->value.data_map) DataEntries(other.value.data_map); break;
        }
    }

    inline void Prop::take(Prop& other) {
        this->kind = other.kind;
        switch (this->kind) {
            case Prop::NODE:
                this->value.node = other.value.node;
                other.value.node = nullptr;
                break;
            case Prop::VECTOR: new (&this->value.vector) Nodes(std::move(other.value.vector)); break;
            case Prop::MAP: new (&this->value.map) Entries(std::move(other.value.map)); break;
            case Prop::DATA: new (&this->value.data) Data(other.value.data); break;
            case Prop::VALUES: new (&this->value.values) Values(std::move(other.value.values)); break;
            case Prop::DATA_MAP: new (&this->value.data_map) DataEntries(std::move(other.value.data_map)); break;
        }
    }

    inline void Prop::link_parents(const Node* parent) {
        switch (this->kind) {
            case Prop::NODE:
                if (this->value.node != nullptr) this->value.node->link_parents(parent);
                break;
            case Prop::VECTOR:
                for (auto& it : this->value.vector) it.link_parents(parent);
                break;
            case Prop::MAP:
                for (auto& it : this->value.map) it.second.link_parents(parent);
                break;
            case Prop::DATA:
            case Prop::VALUES:
            case Prop::DATA_MAP: break;
        }
    }

#else
// On generated mode, Node is a virtual struct used as base for all nodes.
// Each generated node is a struct which extends node_t, containing props as struct members directly.

// Each generated node directly implements the methods below:
// const char* kind_str(const char** kinds) const;        
// void collect_errors(std::vector<err::AST::Error>& out) const;
// std::string to_str(const Node& node, std::string file, uint16_t depth = 0);
// std::string to_json(const Node& node, std::string file);
#endif

}

