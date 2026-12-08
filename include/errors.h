#pragma once

#include "util/error.h"

namespace langmaker {

    namespace err {
        
        namespace CST {
            
            enum Code : uint8_t {
                OK = 0x00,
                UNEXPECTED_TEXT,
                UNEXPECTED_END,
                UNREAD_TEXT,
                COUNT
            };

            inline const Template TEMPLATES[] = {
                { "OK", "OK", 0 },
                { "CST_UNEXPECTED_TEXT", "Unexpected text, {0} is required", 1 },
                { "CST_UNEXPECTED_END", "Unexpected end of text, {0} is required", 1 },
                { "CST_UNREAD_TEXT", "Nothing in the {0} reads this text", 1 },
            };

            // an error is a place in the document: the text which is there, or the place it
            // should be, so a reader of a text is told where to look
            ERROR_FORMAT()
            ERROR_STRUCT()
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
                { "AST_MISSING_PROP", "{0}.{1}: no value reads it", 2 },
                { "AST_REQUIRED_PROPS", "{0}: required props did not resolve", 1 },
                { "AST_UNRESOLVED_REF", "Unresolved reference '{0}', no node matches '{1}'", 2 },
            };

            ERROR_FORMAT()
            ERROR_STRUCT()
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