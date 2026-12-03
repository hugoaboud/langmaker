#pragma once

#define __AT_END (it >= input.size())
#define __AT_LINE_END (__AT_END || input[it] == '\n')

#define __IS_BLANK (input[it] == ' ' || input[it] == '\t' || input[it] == '\r')
#define __IS_NL (input[it] == '\n')
#define __IS_NAME (input[it] >= 'a' && input[it] <= 'z') || (input[it] >= 'A' && input[it] <= 'Z') || (input[it] >= '0' && input[it] <= '9') || input[it] == '_'

#define __PEEK1(CH) (it <= len && input[it] == CH)
#define __PEEK2(CH1, CH2) (it < len && input[it] == CH1 && *(&input[it]+1) == CH2)

#define __UNEXPECTED_END_CODE(TAG) (__AT_END ? err::TAG::UNEXPECTED_EOF : err::TAG::UNEXPECTED_EOL)

#define __SKIP_LINE \
    while (!__AT_END && input[it] != '\n') it++; \
    if (!__AT_END) it++;

#define __SKIP(COND) while (!__AT_END && COND) it++;

#define __CAPTURE(NAME, COND, ELSE...) \
    const size_t start_##NAME = it; \
    while (!__AT_END && COND) it++; \
    const std::string NAME = input.substr(start_##NAME, it - start_##NAME); \
\
    if (NAME.empty()) { \
        ELSE \
    }
