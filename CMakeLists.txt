cmake_minimum_required(VERSION 3.22.1)
set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )

set(CMAKE_BUILD_TYPE Debug)
project (langmaker)

set(SYNTAX_SOURCES
    src/lang/peg.cpp
    src/syntax/bundler.cpp
)

# The headers of a generated parser, bundled as one before the library is built

add_executable(write_syntax_assets src/syntax/assets.cpp)

add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/assets.cpp
    COMMAND write_syntax_assets
        ${PROJECT_SOURCE_DIR}/include/syntax/parser.h
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/langmaker.h
        ${CMAKE_BINARY_DIR}/assets.cpp
    DEPENDS
        write_syntax_assets
        ${PROJECT_SOURCE_DIR}/include/syntax/parser.h
        ${PROJECT_SOURCE_DIR}/include/syntax/cst.h
        ${PROJECT_SOURCE_DIR}/include/errors.h
        ${PROJECT_SOURCE_DIR}/include/core/error.h
        ${PROJECT_SOURCE_DIR}/include/core/json.h
        ${PROJECT_SOURCE_DIR}/include/core/color.h
    COMMENT "Bundling syntax assets..."
)

add_custom_target(langmaker_header
    DEPENDS ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/assets.cpp
)

# Static Lib (llangmaker.a)

add_library(langmaker STATIC ${SYNTAX_SOURCES} ${CMAKE_BINARY_DIR}/assets.cpp)

add_dependencies(langmaker langmaker_header)

target_include_directories(langmaker
    PRIVATE ${INLINE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

# Tests

add_executable(test test/main.cpp)

target_include_directories(test
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(test
    PUBLIC langmaker
)