cmake_minimum_required(VERSION 3.22.1)
set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )

set(CMAKE_BUILD_TYPE Debug)
project (langmaker)

set(PEG_SOURCES
    src/lang/peg.cpp
)

set(PARSER_SOURCES
    src/syntax/parser.cpp
)

# Static Lib (llangmaker.a)

add_library(langmaker STATIC ${PEG_SOURCES} ${PARSER_SOURCES})

target_include_directories(langmaker
    PRIVATE ${INLINE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

# Tests

add_executable(test test/lib/main.cpp)

target_include_directories(test
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(test
    PUBLIC langmaker
)