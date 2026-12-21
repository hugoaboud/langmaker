cmake_minimum_required(VERSION 3.22.1)
set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )

set(CMAKE_BUILD_TYPE Release)
project (langmaker)

# `include/langs/peg.h` and `include/langs/gsf.h`
# The parsers of the languages langmaker is based on, written by langmaker

add_executable(boot src/boot.cpp)

target_include_directories(boot
    PRIVATE ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/langs
)

target_compile_definitions(boot PRIVATE BOOT_MODE)

add_custom_target(lang_headers
    COMMAND boot
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    DEPENDS boot
    COMMENT "Writing the language parsers..."
)

# `build/langmaker.h` and `build/assets.cpp`
# The headers of a generated parser, bundled as one, and the same text as the asset a
# language header is written with. Both are read by the build, so both are made first.

add_executable(amalgamate src/header.cpp)

add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/assets.cpp
    COMMAND amalgamate
        ${PROJECT_SOURCE_DIR}/include/langmaker.h
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/langmaker.h
        ${CMAKE_BINARY_DIR}/assets.cpp
        ${PROJECT_SOURCE_DIR}/langs
    DEPENDS
        amalgamate
        ${PROJECT_SOURCE_DIR}/include/langmaker.h
        ${PROJECT_SOURCE_DIR}/include/errors.h
        ${PROJECT_SOURCE_DIR}/include/util/color.h
        ${PROJECT_SOURCE_DIR}/include/util/error.h
        ${PROJECT_SOURCE_DIR}/include/util/json.h
        ${PROJECT_SOURCE_DIR}/include/core/bundler.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/bundler.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/compiler.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/parser.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/regex.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/schema.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/tree.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/bundler.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/checker.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/compiler.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/parser.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/schema.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/tree.h
    COMMENT "Amalgamating langmaker.h..."
)

add_custom_target(langmaker_header
    DEPENDS ${CMAKE_BINARY_DIR}/langmaker.h
)

# the parsers of the notations are written by boot, and read by the amalgamation
add_dependencies(langmaker_header lang_headers)

# CLI

set_source_files_properties(${CMAKE_BINARY_DIR}/assets.cpp PROPERTIES GENERATED TRUE)

add_executable(langmaker
    src/cli/main.cpp
    src/cli/header.cpp
    src/cli/wasm.cpp
    src/cli/vscode.cpp
    src/cli/test.cpp
    src/cli/parse.cpp
    ${CMAKE_BINARY_DIR}/assets.cpp
)

target_include_directories(langmaker
    PRIVATE ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/langs
    PRIVATE ${PROJECT_SOURCE_DIR}/src
)

# the parsers of the notations, which a language is read, styled and tested with at run time:
# the extension the `vscode` command writes reads a language of its workspace with the ones of
# this build, and the style sheet and the lspec of it as well
target_compile_definitions(langmaker PRIVATE
    LANGMAKER_PEG_PARSER="${PROJECT_SOURCE_DIR}/langs/peg.h"
    LANGMAKER_GSF_PARSER="${PROJECT_SOURCE_DIR}/langs/gsf.h"
    LANGMAKER_LSPEC_PARSER="${PROJECT_SOURCE_DIR}/langs/lspec.h"
    LANGMAKER_LSS_PARSER="${PROJECT_SOURCE_DIR}/langs/lss.h"
)

add_dependencies(langmaker langmaker_header lang_headers)

# Tests

# the cases of the cli read the parser of a language out of the asset a header is written
# with, as the cli itself does
add_executable(test
    test/main.cpp
    ${CMAKE_BINARY_DIR}/assets.cpp
)

target_include_directories(test
    PRIVATE ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/langs
)

# the cases of the cli run the one this build writes, and build a parser with the compiler
# it was made with
target_compile_definitions(test PRIVATE LANGMAKER_CXX="${CMAKE_CXX_COMPILER}")

add_dependencies(test lang_headers langmaker)
