#pragma once

#include <cctype>
#include <string>

inline const std::string capitalize(const std::string& str) {
    auto out = std::string(str);
    if (out.size() > 0) out[0] = (char) std::toupper((unsigned char) out[0]);
    return out;
}

inline const std::string pad(const std::string& input, const std::string& pad = "  ", const std::string& pad0 = "") {
    auto str = std::string(input);
    for (size_t i = 0; i + 1 < str.size(); i++) {
        if (str[i] != '\n') continue;
        str.replace(i+1, 0, pad);
        i += pad.length();
    }
    return pad0 + str;
}