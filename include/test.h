#pragma once

#include <cstdint>
#include <iostream>
#include <sstream>
#define __OK "\033[32mOK\033[0m"
#define __ERROR "\033[31mERROR\033[0m"

#define CYAN "\033[36m"
#define YELLOW "\033[33m"
#define PURPLE "\033[35m"
#define GRAY "\033[30m"
#define NC "\033[0m"

#define LOG(X) { \
    std::stringstream ss; \
    ss << X; \
    std::cout << #X " = " << ss.str() << std::endl; \
}
#define LOG_KEYS(MAP) { \
    std::stringstream ss; \
    for (const auto& kv: MAP) { \
      ss << kv.first << ','; \
    } \
    std::cout << #MAP " = " << ss.str() << std::endl; \
}

namespace test {
    // the cases of a suite are counted once, though the header of them is read by many files
    inline uint16_t total = 0;
    inline uint16_t ok = 0;
    inline uint16_t error = 0;
}

#define qb_suite(FN, NAME, CODE) \
    inline void test_##FN() { \
        std::cout << std::endl << PURPLE << "[" << NAME << "]" << NC << std::endl; \
        CODE \
    }

#define qb_describe_skip(NAME, CODE) {}

#define qb_describe(NAME, CODE) \
    std::cout << "  " << YELLOW << "[" << NAME << "]" << NC << std::endl; \
    CODE

#define qb_test(NAME, CODE...) \
  { \
    bool ok = true; \
    while (true) { \
        CODE \
        break; \
    } \
    if (ok) { \
        ::test::ok++; \
        std::cout << "    " << __OK << " " << NAME << NC << std::endl; \
    } \
    else { \
        ::test::error++; \
        std::cout << "    " << __ERROR << " " << NAME << NC << std::endl; \
    } \
    ::test::total++; \
  }

#define qb_assert(CODE) \
  if (!(CODE)) { \
    std::cout << "    - \033[31m" << #CODE << NC << std::endl; \
    ok = false; \
    break; \
  }

#define qb_assert_or(CODE, ELSE) \
  if (!(CODE)) { \
    ELSE \
    std::cout << "    - \033[31m" << #CODE << NC << std::endl; \
    ok = false; \
    break; \
  }

#define qb_fail() \
  ok = false; \
  break;

#define report_test_results() \
  std::cout << std::endl; \
  std::cout << CYAN << "TOTAL" << NC << " : " << ::test::total << std::endl; \
  std::cout << __OK << "    : " << ::test::ok << std::endl; \
  std::cout << __ERROR << " : " << ::test::error << std::endl; \
  std::cout << std::endl;
  