cmake_minimum_required(VERSION 3.22.1)
set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )

set(CMAKE_BUILD_TYPE Debug)
project (langmaker)

# `build/langmaker.h` and `build/assets.cpp`
# The headers of a generated parser, bundled as one, and the same text as the asset a
# language header is written with. Both are read by the build, so both are made first.

add_executable(amalgamate_header src/header.cpp)

add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/assets.cpp
    COMMAND amalgamate_header
        ${PROJECT_SOURCE_DIR}/include/langmaker.h
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/langmaker.h
        ${CMAKE_BINARY_DIR}/assets.cpp
    DEPENDS
        amalgamate_header
        ${PROJECT_SOURCE_DIR}/include/langmaker.h
        ${PROJECT_SOURCE_DIR}/include/errors.h
        ${PROJECT_SOURCE_DIR}/include/util/color.h
        ${PROJECT_SOURCE_DIR}/include/util/error.h
        ${PROJECT_SOURCE_DIR}/include/util/json.h
        ${PROJECT_SOURCE_DIR}/include/core/bundler.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/bundler.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/compiler.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/parser.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/schema.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/tree.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/bundler.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/compiler.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/parser.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/schema.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/tree.h
    COMMENT "Amalgamating langmaker.h..."
)

add_custom_target(langmaker_header
    DEPENDS ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/assets.cpp
)

# `include/langs/peg.h` and `include/langs/gsf.h`
# The parsers of the languages langmaker is based on, written by langmaker

# the tool writes the text of a header, which is the asset of the build
add_executable(langmaker_boot src/boot.cpp ${CMAKE_BINARY_DIR}/assets.cpp)

target_include_directories(langmaker_boot
    PRIVATE ${PROJECT_SOURCE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

add_dependencies(langmaker_boot langmaker_header)

add_custom_target(langs_headers
    COMMAND langmaker_boot
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    DEPENDS langmaker_boot
    COMMENT "Writing the PEG and GSF parsers..."
)

# Tests

add_executable(test test/main.cpp ${CMAKE_BINARY_DIR}/assets.cpp)

target_include_directories(test
    PRIVATE ${PROJECT_SOURCE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_BINARY_DIR}
)

# the tests read a grammar in memory, and write parsers of it
target_compile_definitions(test PRIVATE RUNTIME_MODE)

add_dependencies(test langmaker_header langs_headers)
