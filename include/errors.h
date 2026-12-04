#pragma once

#include "core/error.h"

namespace err {
    
    namespace PEG {
        
        enum Code : uint8_t {
            OK = 0x00,
            UNEXPECTED_EOF,
            UNEXPECTED_EOL,
            EMPTY_RULE,
            EMPTY_LITERAL,
            EMPTY_CHARMAP,
            INVALID_SYNTAX,
            NO_GRAMMAR_RULE,
            UNKNOWN_RULE,
            COUNT
        };

        inline const Template TEMPLATES[] = {
            { "OK", "OK", 0 },
            { "PEG_UNEXPECTED_EOF", "Unexpected end of file, the last rule is incomplete", 0 },
            { "PEG_UNEXPECTED_EOL", "Unexpected end of line, expected a rule", 0 },
            { "PEG_EMPTY_RULE", "Rule without terms", 0 },
            { "PEG_EMPTY_LITERAL", "Empty literal", 0 },
            { "PEG_EMPTY_CHARMAP", "Empty character map", 0 },
            { "PEG_SYNTAX_ERROR", "The PEG contains invalid syntax", 0 },
            { "PEG_NO_GRAMMAR_RULE", "Missing 'grammar' rule", 0 },
            { "PEG_UNKNOWN_RULE", "Unknown rule '{0}' referenced by '{1}'", 2 }
        };

        ERROR_FORMAT()
        ERROR_STRUCT()
    }
    
    namespace CST {
        
        enum Code : uint8_t {
            OK = 0x00,
            REQUIRED_TERM,
            PARSING_FAILED,
            PARSING_STOPPED,
            UNEXPECTED_TEXT,
            COUNT
        };

        inline const Template TEMPLATES[] = {
            { "OK", "OK", 0 },
            { "CST_REQUIRED_TERM", "{0} is required", 1 },
            { "CST_PARSING_FAILED", "Parsing failed", 0 },
            { "CST_PARSING_STOPPED", "Parsing stopped here, the {0} is incomplete", 1 },
            { "CST_UNEXPECTED_TEXT", "Unexpected text, nothing in the {0} reads it here", 1 },
        };

        ERROR_FORMAT()
        ERROR_STRUCT_NOPOS()
    }
    
    namespace Bundle {
        
        enum Code : uint8_t {
            OK = 0x00,
            INVALID_GRAMMAR,
            COUNT
        };

        inline const Template TEMPLATES[] = {
            { "OK", "OK", 0 },
            { "BUNDLE_INVALID_GRAMMAR", "The grammar of this parser is not valid: {0}", 1 }
        };

        ERROR_FORMAT()
        ERROR_STRUCT_NOPOS()
    }
}