#pragma once

#include <cstdint>
#include <string>
#include <sstream>

namespace langmaker {
        
    inline const std::string json_escape(const std::string& input) {
        static const char* hex = "0123456789abcdef";
        std::ostringstream ss;
        for (const auto it : input) {
            switch (it) {
                case '"': ss << "\\\""; break;
                case '\\': ss << "\\\\"; break;
                case '\b': ss << "\\b"; break;
                case '\f': ss << "\\f"; break;
                case '\n': ss << "\\n"; break;
                case '\r': ss << "\\r"; break;
                case '\t': ss << "\\t"; break;
                default: {
                    if ((uint8_t) it < 0x20) ss << "\\u00" << hex[((uint8_t) it) >> 4] << hex[((uint8_t) it) & 0xf];
                    else ss << it;
                    break;
                }
            }
        }
        return ss.str();
    }
}