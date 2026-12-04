#pragma once

#include "util/error.h"

namespace langmaker {

    namespace err {
        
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
        
        namespace AST {
            
            enum Code : uint8_t {
                OK = 0x00,
                MISSING_PROP,
                REQUIRED_PROPS,
                UNRESOLVED_REF,
                COUNT
            };

            inline const Template TEMPLATES[] = {
                { "OK", "OK", 0 },
                { "AST_MISSING_PROP", "{0}.{1}: no match", 2 },
                { "AST_REQUIRED_PROPS", "{0}: required props did not resolve", 1 },
                { "AST_UNRESOLVED_REF", "Unresolved reference '{0}', no {1} is named that", 2 },
            };

            ERROR_FORMAT()
            ERROR_STRUCT_NOPOS()
        }

        namespace Bundle {
            
            enum Code : uint8_t {
                OK = 0x00,
                INVALID_GRAMMAR,
                NO_GRAMMAR_RULE,
                NO_ROOT_RULE,
                COUNT
            };

            inline const Template TEMPLATES[] = {
                { "OK", "OK", 0 },
                { "BUNDLE_INVALID_GRAMMAR", "The grammar of this parser is not valid: {0}", 1 },
                { "BUNDLE_NO_GRAMMAR_RULE", "The grammar names no 'grammar' rule, so there is no document to parse", 0 },
                { "BUNDLE_NO_ROOT_RULE", "The gsf names no root rule, so there is no document to build", 0 }
            };

            ERROR_FORMAT()
            ERROR_STRUCT_NOPOS()
        }
        
    }
}