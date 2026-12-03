#ifndef LANGMAKER_ERRORS_H
#define LANGMAKER_ERRORS_H

#include <cstdint>
#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

/*
    Every error langmaker reports, in one place.

    A code declares its name and the template of its message. The template
    interpolates the refs the error carries, in order: `{0}` is the first ref.
    Parsers report a code and its refs, so no error text is built where the
    error is found, and a tree never stores more than the code and a position.
*/

namespace err {

    enum class Code : uint16_t {
        OK = 0x0000,

        // > cst: emitted by the generated parsers, while the text is parsed
        CST_REQUIRED_TERM,
        CST_PARSING_FAILED,
        CST_PARSING_STOPPED,
        CST_UNEXPECTED_TEXT,

        // > ast: emitted by the generated parsers, while the cst becomes an ast
        AST_MISSING_PROP,
        AST_REQUIRED_PROPS,
        // linking: found once the tree is built, when the refs are resolved
        AST_UNRESOLVED_REF,

        // > ebnf: the syntax parser and writer
        EBNF_UNEXPECTED_EOF,
        EBNF_UNEXPECTED_EOL,
        EBNF_EMPTY_RULE,
        EBNF_EMPTY_LITERAL,
        EBNF_EMPTY_CHARMAP,
        EBNF_SYNTAX_ERROR,
        EBNF_NO_GRAMMAR_RULE,
        EBNF_INVALID_CST_RULE,
        EBNF_LEFT_RECURSION,

        // > gsf: the semantics parser and writer
        GSF_SYNTAX_ERROR,
        GSF_INVALID_CST_RULE,
        GSF_INVALID_CST_TERM,
        GSF_MISSING_RULE,
        GSF_NO_ROOT_RULE,
        GSF_SEMANTICS_ERROR,
        GSF_REF_WITHOUT_PROP,

        // > lss: the styling parser and writer
        LSS_SYNTAX_ERROR,
        LSS_DUPLICATE_TERM,
        LSS_DUPLICATE_ASSIGNMENT,
        LSS_EMPTY_ASSIGNMENT,
        LSS_MISSING_TYPE,
        LSS_MISSING_MODIFIER,
        LSS_MISSING_SYNTAX_TERM,
        LSS_MISSING_SEMANTICS_TERM,
        LSS_UNKNOWN_SEMANTICS_PROP,
        LSS_UNSUPPORTED_SYNTAX_TERM,
        LSS_NO_REGEX_PATTERN,
        LSS_NO_SYNTAX,
        LSS_RECURSIVE_TERM,
        LSS_REGEX_WITHOUT_TYPE,
        LSS_REF_IN_REGEX,

        // > lmnft: the manifest
        LMNFT_SYNTAX_ERROR,
        LMNFT_NO_LANGUAGE_NAME,
        LMNFT_DUPLICATE_LANGUAGE,
        LMNFT_MISSING_FILE_EXT,
        LMNFT_DUPLICATE_FILE_EXT,
        LMNFT_SEMANTICS_WITHOUT_SYNTAX,
        LMNFT_UNKNOWN_FIELD,
        LMNFT_UNKNOWN_LANGUAGE_FIELD,
        LMNFT_MISSING_NAME,
        LMNFT_MISSING_VERSION,
        LMNFT_MISSING_AUTHOR,
        LMNFT_NO_LANGUAGE,

        // > the generated modules
        WASM_NO_ROOT_RULE,
        VSCODE_INVALID_LANGNAME,
        VSCODE_NO_LANGUAGES,

        COUNT
    };

    struct Def {
        /** The name of the code, for logs and for the tests. */
        const char* name;
        /** The message, with the refs it interpolates written `{0}`, `{1}`, ... */
        const char* tmpl;
        /** How many refs the message interpolates. */
        uint8_t refs;
    };

    /*
        The table is read by code, so it is written in the order of `Code`.
    */
    inline const Def TABLE[] = {
        { "OK", "OK", 0 },

        { "CST_REQUIRED_TERM", "{0} is required", 1 },
        { "CST_PARSING_FAILED", "Parsing failed", 0 },
        { "CST_PARSING_STOPPED", "Parsing stopped here, the {0} is incomplete", 1 },
        { "CST_UNEXPECTED_TEXT", "Unexpected text, nothing in the {0} reads it here", 1 },

        { "AST_MISSING_PROP", "{0}.{1}: no match", 2 },
        { "AST_REQUIRED_PROPS", "{0}: required props did not resolve", 1 },
        { "AST_UNRESOLVED_REF", "Unresolved reference '{0}', no {1} is named that", 2 },

        { "EBNF_UNEXPECTED_EOF", "Unexpected end of file, the last rule is incomplete", 0 },
        { "EBNF_UNEXPECTED_EOL", "Unexpected end of line, expected a rule", 0 },
        { "EBNF_EMPTY_RULE", "Rule without terms", 0 },
        { "EBNF_EMPTY_LITERAL", "Empty literal", 0 },
        { "EBNF_EMPTY_CHARMAP", "Empty character map", 0 },
        { "EBNF_SYNTAX_ERROR", "The EBNF could not be parsed", 0 },
        { "EBNF_NO_GRAMMAR_RULE", "Missing 'grammar' rule", 0 },
        { "EBNF_INVALID_CST_RULE", "Invalid CST rule '{0}' referenced by '{1}'", 2 },
        { "EBNF_LEFT_RECURSION", "Cannot build a parser for syntax rule '{0}', it reaches itself without consuming a character", 1 },

        { "GSF_SYNTAX_ERROR", "The GSF could not be parsed", 0 },
        { "GSF_INVALID_CST_RULE", "Invalid CST rule '{0}'", 1 },
        { "GSF_INVALID_CST_TERM", "Invalid CST term '{0}'", 1 },
        { "GSF_MISSING_RULE", "Missing AST rule '{0}'", 1 },
        { "GSF_NO_ROOT_RULE", "Missing root rule, mark one with [brackets]", 0 },
        { "GSF_SEMANTICS_ERROR", "The GSF could not be built", 0 },
        { "GSF_REF_WITHOUT_PROP", "The reference '{0}' needs a prop, as in ref<Type.prop>", 1 },

        { "LSS_SYNTAX_ERROR", "The LSS could not be parsed", 0 },
        { "LSS_DUPLICATE_TERM", "Duplicate LSS {0} '{1}'", 2 },
        { "LSS_DUPLICATE_ASSIGNMENT", "Duplicate LSS assignment '{0}'", 1 },
        { "LSS_EMPTY_ASSIGNMENT", "Empty LSS assignment '{0}'", 1 },
        { "LSS_MISSING_TYPE", "Missing LSS type '#{0}' referenced by '{1}'", 2 },
        { "LSS_MISSING_MODIFIER", "Missing LSS modifier '@{0}' referenced by '{1}'", 2 },
        { "LSS_MISSING_SYNTAX_TERM", "Missing syntax term '{0}' referenced by '{1}'", 2 },
        { "LSS_MISSING_SEMANTICS_TERM", "Missing semantics term '{0}' referenced by '{1}'", 2 },
        { "LSS_UNKNOWN_SEMANTICS_PROP", "Prop '{0}' of '{1}' is not declared in the GSF", 2 },
        { "LSS_UNSUPPORTED_SYNTAX_TERM", "Unsupported syntax term '{0}'", 1 },
        { "LSS_NO_REGEX_PATTERN", "No LSS 'regex' assignment declares a pattern", 0 },
        { "LSS_NO_SYNTAX", "Cannot derive a regex for '{0}' of '{1}', the language has no syntax", 2 },
        { "LSS_RECURSIVE_TERM", "Cannot build a regex for syntax term '{0}', it is recursive", 1 },
        { "LSS_REGEX_WITHOUT_TYPE", "A 'regex' assignment needs a type: '{0}'", 1 },
        { "LSS_REF_IN_REGEX", "A 'ref' selector styles references, not text: '{0}'", 1 },

        { "LMNFT_SYNTAX_ERROR", "The manifest could not be parsed", 0 },
        { "LMNFT_NO_LANGUAGE_NAME", "A language of the manifest has no usable name", 0 },
        { "LMNFT_DUPLICATE_LANGUAGE", "Duplicate language '{0}' in the manifest", 1 },
        { "LMNFT_MISSING_FILE_EXT", "Language '{0}' has no 'file_ext'", 1 },
        { "LMNFT_DUPLICATE_FILE_EXT", "Duplicate file extension '{0}' of language '{1}'", 2 },
        { "LMNFT_SEMANTICS_WITHOUT_SYNTAX", "Language '{0}' has a semantics but no syntax", 1 },
        { "LMNFT_UNKNOWN_FIELD", "Unknown field '{0}' in the manifest", 1 },
        { "LMNFT_UNKNOWN_LANGUAGE_FIELD", "Unknown field '{0}' of language '{1}'", 2 },
        { "LMNFT_MISSING_NAME", "Missing 'name' in the manifest", 0 },
        { "LMNFT_MISSING_VERSION", "Missing 'version' in the manifest", 0 },
        { "LMNFT_MISSING_AUTHOR", "Missing 'author' in the manifest", 0 },
        { "LMNFT_NO_LANGUAGE", "The manifest declares no language", 0 },

        { "WASM_NO_ROOT_RULE", "The language has no root rule", 0 },
        { "VSCODE_INVALID_LANGNAME", "Invalid language name", 0 },
        { "VSCODE_NO_LANGUAGES", "No language to ship", 0 }
    };

    static_assert(
        sizeof(TABLE) / sizeof(TABLE[0]) == (size_t) Code::COUNT,
        "the error table and the error codes are out of sync"
    );

    inline const Def& def(const Code code) {
        return TABLE[(size_t) code];
    }

    inline const char* name(const Code code) {
        return def(code).name;
    }

    inline uint8_t ref_count(const Code code) {
        return def(code).refs;
    }

    /** The message of a code, its refs interpolated in the template. */
    template <typename R>
    inline std::string format(const Code code, const R& refs) {
        const std::string tmpl = def(code).tmpl;
        std::ostringstream ss;
        for (size_t i = 0; i < tmpl.size(); i++) {
            if (tmpl[i] != '{') {
                ss << tmpl[i];
                continue;
            }
            size_t end = i + 1;
            size_t index = 0;
            while (end < tmpl.size() && tmpl[end] >= '0' && tmpl[end] <= '9') {
                index = index * 10 + (size_t) (tmpl[end] - '0');
                end++;
            }
            if (end >= tmpl.size() || tmpl[end] != '}') {
                ss << tmpl[i];
                continue;
            }
            if (index < refs.size()) ss << refs[index];
            i = end;
        }
        return ss.str();
    }

    inline std::string format(const Code code) {
        return format(code, std::vector<std::string>{});
    }

    inline std::string format(const Code code, std::initializer_list<std::string> refs) {
        return format(code, std::vector<std::string>(refs));
    }

}

#endif
