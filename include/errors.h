#pragma once

#include "core/error.h"

namespace err {
    
    namespace PEG {
        
        enum Code : uint8_t {
            OK = 0x00,
            PEG_UNEXPECTED_EOF,
            PEG_UNEXPECTED_EOL,
            PEG_EMPTY_RULE,
            PEG_EMPTY_LITERAL,
            PEG_EMPTY_CHARMAP,
            PEG_INVALID_SYNTAX,
            PEG_NO_GRAMMAR_RULE,
            PEG_UNKNOWN_RULE,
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
}