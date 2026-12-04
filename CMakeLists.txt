cmake_minimum_required(VERSION 3.22.1)
set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )

set(CMAKE_BUILD_TYPE Debug)
project (langmaker)

# `include/langs/peg.h` and `include/langs/csf.h`
# The parsers of the languages langmaker is based on, written by langmaker

add_executable(langmaker_boot langs/boot.cpp)

target_include_directories(langmaker_boot
    PRIVATE ${PROJECT_SOURCE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(langmaker_boot
    PRIVATE langmaker
)

add_custom_target(langs_headers
    COMMAND langmaker_boot
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    DEPENDS langmaker_boot
    COMMENT "Writing the PEG and GSF parsers..."
)

# `build/langmaker.h` + `build/assets.h`
# The headers of a generated parser, bundled as one before the library is built

add_executable(amalgamate_header src/header.cpp)

add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/assets.h
    COMMAND amalgamate_header
        ${PROJECT_SOURCE_DIR}/include/langmaker.h
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/langmaker.h
        ${CMAKE_BINARY_DIR}/assets.h
    DEPENDS
        amalgamate_header
        ${PROJECT_SOURCE_DIR}/include/langmaker.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/parser.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/schema.h
        ${PROJECT_SOURCE_DIR}/include/core/syntax/tree.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/parser.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/schema.h
        ${PROJECT_SOURCE_DIR}/include/core/semantics/tree.h
        ${PROJECT_SOURCE_DIR}/include/langmaker.h
        ${PROJECT_SOURCE_DIR}/include/core/bundler.h
        ${PROJECT_SOURCE_DIR}/include/errors.h
        ${PROJECT_SOURCE_DIR}/include/core/error.h
        ${PROJECT_SOURCE_DIR}/include/core/json.h
        ${PROJECT_SOURCE_DIR}/include/core/color.h
    COMMENT "Amalgamating langmaker.h..."
)

add_custom_target(langmaker_header
    DEPENDS ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/assets.cpp
)

# Tests

add_executable(test test/main.cpp)

target_include_directories(test
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(test
    PUBLIC langmaker
)