#pragma once

#include <cstdint>
#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>
#include "json.h"

#define ERROR_FORMAT() \
    static_assert( \
        sizeof(TEMPLATES) / sizeof(TEMPLATES[0]) == (size_t) Code::COUNT, \
        "Error codes and templates are out of sync" \
    ); \
    inline std::string format(const Code code) { \
        return err::format(TEMPLATES[(size_t) code], std::vector<std::string>{}); \
    } \
    inline std::string format(const Code code, std::initializer_list<std::string> refs) { \
        return err::format(TEMPLATES[(size_t) code], std::vector<std::string>(refs)); \
    }

#define ERROR_STRUCT() \
    struct Error { \
        Code code; \
        std::vector<std::string> refs = {}; \
        uint32_t start = err::NOPOS; \
        uint32_t end = err::NOPOS; \
        const char* code_str() const { \
            return TEMPLATES[(size_t) code].name; \
        } \
        const std::string message() const { \
            return err::format(TEMPLATES[(size_t) code], this->refs); \
        } \
        bool has_position() const { \
            return this->start != NOPOS; \
        } \
        const std::string to_json() const { \
            std::ostringstream ss; \
            ss << "{\"code\":\"" << this->code_str() << '"'; \
            ss << ",\"message\":\"" << json_escape(this->message()) << '"'; \
            if (this->has_position()) ss << ",\"start\":" << this->start << ",\"end\":" << this->end; \
            ss << '}'; \
            return ss.str(); \
        } \
    };

#define ERROR_STRUCT_NOPOS() \
    struct Error { \
        Code code; \
        std::vector<std::string> refs = {}; \
        const char* code_str() const { \
            return TEMPLATES[(size_t) code].name; \
        } \
        const std::string message() const { \
            return err::format(TEMPLATES[(size_t) code], this->refs); \
        } \
        const std::string to_json() const { \
            std::ostringstream ss; \
            ss << "{\"code\":\"" << this->code_str() << '"'; \
            ss << ",\"message\":\"" << json_escape(this->message()) << '"'; \
            ss << "}"; \
            return ss.str(); \
        } \
    };

namespace langmaker {

    namespace err {
    
        constexpr uint32_t NOPOS = 0xFFFFFFFF;
    
        struct Template {
            /** The name of the code, for logs and for the tests. */
            const char* name;
            /** The message, with the refs it interpolates written `{0}`, `{1}`, ... */
            const char* tmpl;
            /** How many refs the message interpolates. */
            uint8_t refs;
        };
    
        /** The message of a code, its refs interpolated in the template. */
        template <typename R>
        inline std::string format(const Template& tmpl_obj, const R& refs) {
            const std::string tmpl = tmpl_obj.tmpl;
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
    
    }
    
}

