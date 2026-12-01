#pragma once

#include "errors.h"

#include <cstdint>
#include <string>
#include <vector>

// A rule that matched reports where it ended; a rule that failed reports how far
// it got, so the rule that required it knows where to resume from.
#define _STX__RETURN(KIND, NAME) \
    return new CSTNode({ \
        .kind = CSTNode::Kind::KIND, \
        .rule = NAME, \
        .term = term, \
        .start = start, \
        .end = failed ? fail_end : i, \
        .children = children, \
        .errors = errors, \
        .failed = failed, \
        .errors_below = errors_below, \
    }); \

#define _STX_RULE(NAME, KIND, FN, GUARD) \
    const CSTNode* parse_##NAME([[maybe_unused]] const std::string& input, [[maybe_unused]] const uint32_t n, uint32_t i, uint8_t term) { \
        std::vector<CSTNode> children; \
        std::vector<CSTError> errors; \
        bool errors_below = false; \
        [[maybe_unused]] bool matched = false; \
        bool failed = false; \
        uint32_t start = i; \
        uint32_t fail_end = i; \
        uint8_t ti = 0; \
        [[maybe_unused]] uint64_t seen = 0; \
        [[maybe_unused]] std::vector<CSTError> alternative_errors; \
        [[maybe_unused]] uint32_t alternative_end = 0; \
        /* the root: what the items it could not read found, waiting to be skipped */ \
        [[maybe_unused]] std::vector<CSTError> skipped_errors; \
        /* the root: whether it is skipping a run of text nothing could read */ \
        [[maybe_unused]] bool skipping = false; \
        while (!failed && i < n) { \
            FN \
        } \
        GUARD \
        _STX__RETURN(KIND, #NAME) \
    }

// Terms

#define _STX_TERM_LITERAL(TERM, CONTENT, CONTENT_LEN, AFTER, ELSE) { \
    [[maybe_unused]] const uint32_t at = i; \
    const bool match = syntax::check_literal(input, n, i, CONTENT); \
    if (match) { \
        children.push_back({ \
            .kind = CSTNode::Kind::LITERAL, \
            .term = TERM, \
            .start = i, \
            .end = i + (uint32_t)CONTENT_LEN \
        }); \
        i += CONTENT_LEN; \
        AFTER \
    } \
    else { \
        ELSE \
    } \
}

// Charmaps hold byte values, which a `char` cannot always compare against: the
// character is read unsigned so that `[#xA0#x20#x09]` also matches 0xA0.
#define _STX_TERM_CHARMAP(TERM, MATCH, AFTER, ELSE) { \
    [[maybe_unused]] const uint32_t at = i; \
    const uint8_t ch = (uint8_t) input[i]; \
    if (MATCH) { \
        children.push_back({ \
            .kind = CSTNode::Kind::LITERAL, \
            .term = TERM, \
            .start = i, \
            .end = i + (uint32_t)1 \
        }); \
        i++; \
        AFTER \
    } \
    else { \
        ELSE \
    } \
}

#define _STX_TERM_RULE(RULE, TERM, ON_ERROR, AFTER, ELSE) { \
    [[maybe_unused]] const uint32_t at = i; \
    const CSTNode* node = parse_##RULE(input, n, i, TERM); \
    ON_ERROR \
    if (!node->failed) { \
        children.push_back(*node); \
        i = node->end; \
        delete node; \
        AFTER \
    } \
    else { \
        delete node; \
        ELSE \
    } \
}

// A child that matched nothing is simply absent: the terms that follow still get
// their chance, which is how the rule that required it decides to recover.
#define _STX_TERM_RULE_STRICT(RULE, TERM, ON_ERROR, AFTER, ELSE) { \
    [[maybe_unused]] const uint32_t at = i; \
    const CSTNode* node = parse_##RULE(input, n, i, TERM); \
    ON_ERROR \
    if (node->end > i) { \
        children.push_back(*node); \
        i = node->end; \
        delete node; \
        AFTER \
    } \
    else { \
        delete node; \
        ELSE \
    } \
}

// After

#define _STX___ON_ERROR_FAIL \
    if (node == nullptr || node->has_errors()) return nullptr;

// A failing child is kept as is: its errors stay on it, they are never copied to
// the parents, so diagnostics cover the failing node only. The parent records
// that a descendant failed, which is all the parser needs to know.
#define _STX__ON_ERROR_NONFAIL(CPPKIND, MODIFIER, RULE, TERM) \
    if (node->has_errors()) { \
        MODIFIER \
        children.push_back(*node); \
        delete node; \
        errors_below = true; \
        _STX__RETURN(CPPKIND, RULE) \
    }

// Continue mode: a failed child hands its errors to this rule, so the reason a
// document cannot be read is reported once, where it happened, and not once per
// rule that noticed it. What happens next is the business of the term position:
// `_STX__ELSE_*_CONTINUE` either stops the rule or recovers and goes on.
#define _STX__ON_ERROR_RAISE \
    if (node->failed) { \
        syntax::collect_errors(*node, errors); \
        errors_below = true; \
        if (node->end > fail_end) fail_end = node->end; \
    }

// Continue mode: the root never gives up. An item it cannot read explains itself
// only if nothing else can read the text it covers, so its errors wait until the
// root has to skip that text.
#define _STX__ON_ERROR_GRAMMAR \
    if (node->failed) { \
        syntax::collect_errors(*node, skipped_errors); \
        delete node; \
        ti++; \
        continue; \
    }

#define _STX__ON_ERROR_MOD_REQUIRED \
    i = node->end;
    
#define _STX__ON_ERROR_MOD_OPTIONAL \
    delete node; \
    ti++; \
    continue;

#define _STX__ON_ERROR_MOD_MANY(T, TERM, IS_GRAMMAR) \
    if (children.size() > 0 && children.back().term == T) { \
        if (IS_GRAMMAR) {\
            children.push_back(*node); \
            i = node->end; \
            errors_below = true; \
        } \
        delete node; \
        ti++; \
        continue; \
    }

// Continue mode: an item of a repetition is not a failure of the rule. An item
// that did not match is the end of the list, so it is dropped, and with it
// whatever it found: the rule only reports what it needed when the list itself
// could not start.
#define _STX__ON_ERROR_LIST \
    (void) node;

// Continue mode: an alternative is a guess. Its errors are only worth reporting
// when no other alternative matches, so they wait here until the rule is sure.
#define _STX__ON_ERROR_OR_CONTINUE \
    if (node->failed) { \
        if (node->end >= alternative_end) { \
            alternative_errors.clear(); \
            syntax::collect_errors(*node, alternative_errors); \
            alternative_end = node->end; \
        } \
        delete node; \
        ti += 2; \
        continue; \
    }

// An alternative is a guess: when it fails, its errors are dropped and the next
// alternative is tried, so only the failures of the shape that was chosen remain.
#define _STX__ON_ERROR_OR \
    if (node == nullptr || node->has_errors()) { \
        delete node; \
        ti += 2; \
        continue; \
    }

// After

#define _STX__AFTER_REQUIRED \
    matched = true; \
    fail_end = i; \
    ti++; \
    continue;

#define _STX__AFTER_OPTIONAL \
    fail_end = i; \
    ti++; \
    continue;

#define _STX__AFTER_ZERO_OR_N \
    fail_end = i; \
    continue;

#define _STX__AFTER_ONE_OR_N(T) \
    matched = true; \
    seen |= (uint64_t) 1 << T; \
    fail_end = i; \
    if (i >= n) { ti++; } \
    continue;

// Continue mode: recovery can leave a repeated term matched without consuming
// anything, and repeating it would spin, so the rule moves on instead
#define _STX__AFTER_ZERO_OR_N_CONTINUE \
    fail_end = i; \
    if (i == at) { ti++; } \
    continue;

#define _STX__AFTER_ONE_OR_N_CONTINUE(T) \
    matched = true; \
    seen |= (uint64_t) 1 << T; \
    fail_end = i; \
    if (i == at) { ti++; } \
    continue;

#define _STX__AFTER_OR \
    matched = true; \
    fail_end = i; \
    ti++; \
    continue;

// Else

    // NONE
#define _STX__ELSE_REQUIRED_FAIL() \
    return nullptr;

#define _STX__ELSE_REQUIRED_STOP(TERM, RULE_NAME) \
    _STX__ERROR_REQUIRED(TERM) \
    _STX__RETURN(RULE, RULE_NAME)

// Continue mode: the rule cannot go on without this term, so it fails. It says
// why only when it was already committed to this shape and nothing deeper gave a
// reason: an error a descendant reported is the innermost one, and it is never
// repeated here, on the parent of the node that failed.
#define _STX__FAIL(TERM) \
    if (matched && errors.size() == 0) { \
        _STX__ERROR_REQUIRED(TERM) \
    } \
    if (fail_end < i) fail_end = i; \
    failed = true;

// Continue mode, required term: the rule fails here.
#define _STX__ELSE_REQUIRED_CONTINUE(TERM) \
    _STX__FAIL(TERM)

// Continue mode, optional or repeated term: one more item did not match, so the
// rule goes on with the terms that follow it. Nothing is skipped: what could not
// be read here is read by the rule that comes next, or by the root, which is the
// only one allowed to drop text.
#define _STX__ELSE_OPTIONAL_CONTINUE() \
    ti++; \
    continue;

// Continue mode, one-or-more: the same, but the rule needed at least one item.
#define _STX__ELSE_MANY_CONTINUE(T, TERM) \
    if ((seen & ((uint64_t) 1 << T)) == 0) { \
        _STX__FAIL(TERM) \
    } \
    else { \
        ti++; \
        continue; \
    }

// Continue mode, optional term: an absent optional is not a failure.
#define _STX__ELSE_OPTIONAL() \
    ti++; \
    continue;

    // */+
#define _STX__ELSE_MANY(TERM) \
    if (children.size() > 0 && children.back().term == TERM) { \
        ti++; \
        continue; \
    } \
    break;

#define _STX__ELSE_OR \
    ti += 2; \
    continue;

// Else

#define _STX__ERROR_REQUIRED(TERM) \
    errors.push_back({ \
        .code = err::Code::CST_REQUIRED_TERM, \
        .pos = i, \
        .pi = (uint16_t) (children.empty() ? 0 : children.size()-1), \
        .ti = (uint8_t) ti, \
        .ref = TERM \
    });

namespace syntax {
    bool check_literal(std::string input, uint32_t n, uint32_t i, std::string literal);

    /** Every error a cst node holds, and the ones its children hold. */
    template <typename N, typename E>
    inline void collect_errors(const N& node, std::vector<E>& out) {
        for (const auto& it : node.errors) out.push_back(it);
        for (const auto& it : node.children) collect_errors(it, out);
    }

    inline bool in_charmap(const uint8_t ch, std::initializer_list<std::pair<uint8_t, uint8_t>> charmap) {
        for (const auto& it : charmap) {
            if (ch >= it.first && ch <= it.second) return true;
        }
        return false;
    }
}