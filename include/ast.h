#ifndef LANGMAKER_AST_H
#define LANGMAKER_AST_H

#include <cstdint>
#include <deque>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "cst.h"
#include "diag.h"
#include "errors.h"

/** A range of the text a tree was parsed from. */
struct Span {
    uint32_t start = 0;
    uint32_t end = 0;

    bool empty() const {
        return this->end <= this->start;
    }

    uint32_t size() const {
        return this->end > this->start ? this->end - this->start : 0;
    }
};

inline Span span_of(const CSTNode& cst) {
    return { .start = cst.start, .end = cst.end };
}

struct ASTNode;

/**
    The names an ast selector holds. A reference is a node of the tree and carries
    the selector it was written with, so a project sizes this by the longest
    reference of the languages it holds: `bundle_runtime` writes the value it read
    from them, and a project built by hand sets it here.
*/
#ifndef _AST_PATH_TERMS
#define _AST_PATH_TERMS 2
#endif

/** An ast selector: a rule, then the props that lead to the text it names. */
struct ASTPath {
    const char* terms[_AST_PATH_TERMS] = {};
    uint8_t size = 0;

    const std::string to_str() const {
        std::string out;
        for (uint8_t i = 0; i < this->size && i < _AST_PATH_TERMS; i++) {
            if (i > 0) out += '.';
            out += this->terms[i] == nullptr ? "" : this->terms[i];
        }
        return out;
    }

    bool operator==(const ASTPath& other) const {
        if (this->size != other.size) return false;
        for (uint8_t i = 0; i < this->size; i++) {
            const std::string a = this->terms[i] == nullptr ? "" : this->terms[i];
            const std::string b = other.terms[i] == nullptr ? "" : other.terms[i];
            if (a != b) return false;
        }
        return true;
    }
};

/*
    An error of a tree: the code, where it happened, and the refs its message
    interpolates. The message itself is written when the error is reported, from
    the template of `errors.h`, so no node stores an error string.
*/
struct ASTError {
    err::Code code = err::Code::OK;
    uint32_t line = 1;
    uint32_t column = 1;
    /**
        The text the error is about: the node it happened in, in bytes. An error
        about something missing has no text to show, and `start == end` is where
        it was expected.
    */
    uint32_t start = 0;
    uint32_t end = 0;
    const char* ref0 = nullptr;
    const char* ref1 = nullptr;

    const char* code_str() const {
        return err::name(this->code);
    }

    const std::string message() const {
        return err::format(this->code, std::vector<std::string>{
            this->ref0 == nullptr ? "" : this->ref0,
            this->ref1 == nullptr ? "" : this->ref1
        });
    }

    const std::string to_str() const {
        std::ostringstream ss;
        ss << "error at " << this->line << ':' << this->column << " (" << this->code_str() << "): " << this->message();
        return ss.str();
    }

    const std::string to_json() const {
        std::ostringstream ss;
        ss << "{\"code\":\"" << this->code_str() << '"';
        ss << ",\"line\":" << this->line;
        ss << ",\"column\":" << this->column;
        ss << ",\"start\":" << this->start;
        ss << ",\"end\":" << this->end;
        ss << ",\"message\":\"" << json_escape(this->message()) << "\"}";
        return ss.str();
    }
};

inline void json_write_errors(std::ostringstream& ss, const std::vector<ASTError>& errors) {
    if (errors.size() == 0) return;
    ss << ",\"errors\":[";
    for (size_t i = 0; i < errors.size(); i++) {
        if (i > 0) ss << ',';
        ss << errors[i].to_json();
    }
    ss << ']';
}

/*
    What the nodes of one tree share: the text they were parsed from, and the
    errors of the whole tree. A node holds the range of errors it owns, so the
    errors of a tree live in one list instead of one vector per node.
*/
struct ASTSource {
    const std::string text;
    /** The errors the nodes of the tree own, in the order they were found. */
    std::vector<ASTError> errors;
    /**
        The errors found once the tree was built, like a reference that names
        nothing: no node owns them, they belong to the tree.
    */
    std::vector<ASTError> link_errors;
    /** The texts the link errors interpolate, kept as long as the tree lives. */
    std::deque<std::string> texts;
    /** The cst errors a node already reported, so that none is reported twice. */
    std::vector<std::pair<err::Code, uint32_t>> claimed;

    ASTSource(std::string text): text(std::move(text)) {}

    const std::string at(const Span& span) const {
        if (span.start >= this->text.size()) return "";
        return this->text.substr(span.start, span.size());
    }

    const diag::Location locate(const uint32_t pos) const {
        return diag::locate(this->text, pos);
    }

    /** Whether this error of the cst is new: one is only reported once. */
    bool claim(const err::Code code, const uint32_t pos) {
        for (const auto& it : this->claimed) {
            if (it.first == code && it.second == pos) return false;
        }
        this->claimed.push_back({ code, pos });
        return true;
    }

    /**
        A text an error interpolates, kept here because an error holds its refs
        by pointer: a deque never moves what it holds, so the pointer stays valid.
    */
    const char* intern(const std::string& value) {
        this->texts.push_back(value);
        return this->texts.back().c_str();
    }
};

/**
    The value of a `text_of` prop: where its text is, and the tree it belongs to.
    The text is read from the tree, never copied into it.
*/
struct Text {
    Span span = {};
    const ASTSource* source = nullptr;

    const std::string str() const {
        return this->source == nullptr ? "" : this->source->at(this->span);
    }

    operator std::string() const {
        return this->str();
    }

    bool operator==(const std::string& other) const {
        return this->str() == other;
    }

    bool operator!=(const std::string& other) const {
        return this->str() != other;
    }
};

/**
    A prop of a node, the way a selector walks it: a name, and what it holds. A
    prop that holds many is one of these per item, so that the key of a map entry,
    or the index of a list item, names the item it holds.
*/
struct FlatProp {
    /** The index of a prop that is no item of a list. */
    static constexpr uint32_t NO_INDEX = 0xFFFFFFFF;

    const char* key = nullptr;
    /** The text of a text prop. */
    Span span = {};
    /** The node of a node prop, null for a text prop. */
    const ASTNode* node = nullptr;
    /** The key of the map entry this item is, null when it is no map entry. */
    const char* map_key = nullptr;
    /** The index of the list item this item is, `NO_INDEX` when it is no list item. */
    uint32_t index = NO_INDEX;
};

struct ASTNode {
    /** The text and the errors of the tree this node belongs to. */
    ASTSource* ctx = nullptr;
    /** Where this node is in the text of the tree. */
    Span span = {};
    /**
        The errors of this node are a range of the errors of the tree: they are
        pushed by the node, one after the other, once its children are built.
    */
    uint32_t error_first = 0;
    uint32_t error_count = 0;

    ASTNode() = default;
    ASTNode(ASTSource& source, const Span& span): ctx(&source), span(span) {}
    virtual ~ASTNode() = default;

    bool has_errors() const {
        return this->error_count > 0;
    }

    /** The text of this node, read from the tree it belongs to. */
    const std::string text() const {
        return this->ctx == nullptr ? "" : this->ctx->at(this->span);
    }

    /** An error of this node, in the code space of `errors.h`. */
    void push_error(const err::Code code, const uint32_t pos, const uint32_t end, const char* ref0 = nullptr, const char* ref1 = nullptr) {
        if (this->ctx == nullptr) return;
        if (this->error_count == 0) this->error_first = (uint32_t) this->ctx->errors.size();
        this->error_count++;
        const diag::Location loc = this->ctx->locate(pos);
        this->ctx->errors.push_back({
            .code = code,
            .line = loc.line,
            .column = loc.column,
            .start = pos,
            .end = end,
            .ref0 = ref0,
            .ref1 = ref1
        });
    }

    /**
        The errors the parser found in the cst this node was built from, including
        the ones a cst node below it holds: a failed node of the cst has no node of
        the ast to speak for it, and its text is inside this node. An error is
        claimed once, by the innermost node of the ast that covers it, since nodes
        are built from the leaves up.
    */
    void push_cst_errors(const CSTNode& cst) {
        std::vector<const CSTNode*> queue = { &cst };
        for (size_t i = 0; i < queue.size(); i++) {
            const CSTNode* node = queue[i];
            for (const auto& it : node->errors) {
                if (this->ctx == nullptr || !this->ctx->claim(it.code, it.pos)) continue;
                this->push_error(it.code, it.pos, it.pos, it.ref);
            }
            for (const auto& it : node->children) queue.push_back(&it);
        }
    }

    /** The errors of this node, in the order they were found. */
    const std::vector<ASTError> errors() const {
        if (this->ctx == nullptr || this->error_count == 0) return {};
        return std::vector<ASTError>(
            this->ctx->errors.begin() + this->error_first,
            this->ctx->errors.begin() + this->error_first + this->error_count
        );
    }

    virtual const char* rule() const {
        return "";
    }

    virtual const std::string to_str() const = 0;
    virtual const std::string to_json() const = 0;

    // The nodes this node holds directly, implemented by every generated node.
    virtual void collect_children([[maybe_unused]] std::vector<const ASTNode*>& out) const {}

    // A prop of this node, by name: what an ast selector walks. Implemented by
    // every generated node, which knows the props it holds.
    virtual bool prop_text([[maybe_unused]] const char* key, [[maybe_unused]] Text& out) const { return false; }
    virtual bool prop_node([[maybe_unused]] const char* key, [[maybe_unused]] const ASTNode*& out) const { return false; }

    // The props of this node with the names the GSF gives them, which is what an
    // ast selector of a style sheet walks.
    virtual void collect_props([[maybe_unused]] std::vector<FlatProp>& out) const {}

    /** This node, when it is a reference to another node. */
    virtual const struct ASTRef* as_ref() const { return nullptr; }

    /** This node and its descendants, breadth first. */
    const std::vector<const ASTNode*> all_nodes() const {
        std::vector<const ASTNode*> out;
        std::vector<const ASTNode*> queue = { this };
        for (size_t i = 0; i < queue.size(); i++) {
            out.push_back(queue[i]);
            queue[i]->collect_children(queue);
        }
        return out;
    }

    /**
        The errors of this node and of its descendants, breadth first. Each error is
        reported once, on the node where it happened: a node never reports the
        errors of its children.
    */
    const std::vector<ASTError> all_errors() const {
        std::vector<ASTError> out;
        for (const auto* node : this->all_nodes()) {
            const auto errors = node->errors();
            for (const auto& it : errors) out.push_back(it);
        }
        // the errors of the tree itself: the ones linking it found
        if (this->ctx != nullptr) {
            for (const auto& it : this->ctx->link_errors) out.push_back(it);
        }
        return out;
    }
};

/** The errors of a tree, as the errors a parser reports and prints. */
inline diag::Errors reported_errors(const std::vector<ASTError>& list) {
    diag::Errors errors;
    for (const auto& it : list) {
        errors.push_back({
            .kind = diag::Error::Kind::AST,
            .code = it.code,
            .pos = diag::NO_POSITION,
            .line = it.line,
            .column = it.column,
            .refs = {
                it.ref0 == nullptr ? "" : it.ref0,
                it.ref1 == nullptr ? "" : it.ref1
            }
        });
    }
    return errors;
}

/*
    References

    A `ref<Type.prop>(cst_selector)` transformer puts a reference in the tree: the
    node holds the text it was written with and the ast selector it names. Once
    the tree is built, `link_refs` resolves each reference to the node its
    selector finds with that text, so following a reference is a pointer.
*/
struct ASTRef : public ASTNode {
    /** The text the reference was written with, e.g. the value of a param. */
    Text value = {};
    /** The ast selector of the node it refers to. */
    ASTPath path = {};
    /** The node the selector resolved to; null until the tree is linked. */
    const ASTNode* target = nullptr;

    ASTRef() = default;
    ASTRef(ASTSource& source, const Span& span, const Text& value, const ASTPath& path)
        : ASTNode(source, span), value(value), path(path) {}

    const ASTRef* as_ref() const override {
        return this;
    }

    const char* rule() const override {
        return "Ref";
    }

    const std::string to_str() const override {
        std::ostringstream ss;
        ss << "ref<" << this->path.to_str() << ">('" << this->value.str() << "')";
        if (this->target != nullptr) ss << " -> " << this->target_str();
        return ss.str();
    }

    /**
        The node this reference resolved to, as a selector reads it: the rule of the
        node, the prop below it, and the text both were matched by, so a reference
        reads `TypeDecl{name:'keyword'}`.
    */
    const std::string target_str() const {
        if (this->target == nullptr) return "";
        std::string out = this->target->rule();
        std::string prop;
        for (uint8_t i = 1; i < this->path.size; i++) {
            if (prop.size() > 0) prop += '.';
            prop += this->path.terms[i] == nullptr ? "" : this->path.terms[i];
        }
        if (prop.size() == 0) return out;
        return out + "{" + prop + ":'" + this->value.str() + "'}";
    }

    const std::string to_json() const override {
        std::ostringstream ss;
        ss << "{\"$\":\"Ref\"";
        ss << ",\"path\":\"" << json_escape(this->path.to_str()) << '"';
        ss << ",\"value\":\"" << json_escape(this->value.str()) << '"';
        ss << ",\"target\":";
        if (this->target == nullptr) {
            ss << "null";
        }
        else {
            ss << "{\"rule\":\"" << json_escape(this->target->rule()) << '"';
            ss << ",\"start\":" << this->target->span.start;
            ss << ",\"end\":" << this->target->span.end << '}';
        }
        json_write_errors(ss, this->errors());
        ss << '}';
        return ss.str();
    }
};

namespace ast {

    /*
        The text an ast selector names on a node: `Type.name` is the text of the
        prop `name` of every `Type`, and `Type.value.name` steps through `value`.
        A path of a single term names the node itself.
    */
    inline bool selector_text(const ASTNode& node, const ASTPath& path, std::string& out) {
        if (path.size == 0) return false;
        if (path.size == 1) {
            out = node.text();
            return true;
        }

        const ASTNode* current = &node;
        for (uint8_t i = 1; i + 1 < path.size; i++) {
            const ASTNode* next = nullptr;
            if (!current->prop_node(path.terms[i], next) || next == nullptr) return false;
            current = next;
        }

        const char* last = path.terms[path.size - 1];
        Text text = {};
        if (current->prop_text(last, text)) {
            out = text.str();
            return true;
        }

        const ASTNode* leaf = nullptr;
        if (current->prop_node(last, leaf) && leaf != nullptr) {
            out = leaf->text();
            return true;
        }
        return false;
    }

    struct SelectorIndex {
        ASTPath path;
        /** The text of every node the selector names, and the node it names. */
        std::vector<std::pair<std::string, const ASTNode*>> entries;

        const ASTNode* find(const std::string& text) const {
            for (const auto& it : this->entries) {
                if (it.first == text) return it.second;
            }
            return nullptr;
        }
    };

    /*
        A selector is resolved once for the whole forest: the index of a document
        with many references walks the nodes once per reference transformer.
    */
    inline const SelectorIndex& selector_index(std::vector<SelectorIndex>& cache, const std::vector<const ASTNode*>& nodes, const ASTPath& path) {
        for (const auto& it : cache) {
            if (it.path == path) return it;
        }

        SelectorIndex index = { .path = path, .entries = {} };
        if (path.size > 0) {
            for (const auto* node : nodes) {
                const std::string rule = node->rule();
                if (rule != path.terms[0]) continue;
                std::string text;
                if (!selector_text(*node, path, text)) continue;
                index.entries.emplace_back(text, node);
            }
        }

        cache.push_back(index);
        return cache.back();
    }

    /**
        Resolves every reference of a tree, or of a forest of trees, to the node
        its ast selector names with the text the reference was written with. A
        reference that names nothing is an error of the tree.
    */
    inline void link_refs(ASTNode& root, const std::vector<const ASTNode*>& forest = {}) {
        // linking again replaces what a previous pass found
        if (root.ctx != nullptr) root.ctx->link_errors.clear();
        for (const auto* it : forest) {
            if (it->ctx != nullptr) it->ctx->link_errors.clear();
        }

        std::vector<const ASTNode*> nodes;
        for (const auto* it : forest) {
            const auto all = it->all_nodes();
            nodes.insert(nodes.end(), all.begin(), all.end());
        }
        const auto own = root.all_nodes();
        nodes.insert(nodes.end(), own.begin(), own.end());

        std::vector<SelectorIndex> cache;
        for (const auto* node : nodes) {
            const ASTRef* ref = node->as_ref();
            if (ref == nullptr) continue;
            const auto& index = selector_index(cache, nodes, ref->path);
            auto* target = const_cast<ASTRef*>(ref);
            target->target = index.find(ref->value.str());
            if (target->target != nullptr || target->ctx == nullptr) continue;
            // the tree owns the error, no node does: a ref can hold its own
            const diag::Location loc = target->ctx->locate(target->span.start);
            target->ctx->link_errors.push_back({
                .code = err::Code::AST_UNRESOLVED_REF,
                .line = loc.line,
                .column = loc.column,
                .start = target->span.start,
                .end = target->span.end,
                .ref0 = target->ctx->intern(target->value.str()),
                .ref1 = target->ctx->intern(target->path.to_str())
            });
        }
    }

}

#endif
