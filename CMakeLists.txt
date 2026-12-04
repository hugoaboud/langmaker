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

set(BUNDLE_SOURCES
    src/bundle/syntax.cpp
)

# The headers of a generated parser, bundled as one before the library is built

add_executable(write_langmaker_header src/bundle/write_langmaker_header.cpp)

add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/langmaker_asset.cpp
    COMMAND write_langmaker_header
        ${PROJECT_SOURCE_DIR}/include/syntax/parser.h
        ${PROJECT_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/langmaker.h
        ${CMAKE_BINARY_DIR}/langmaker_asset.cpp
    DEPENDS
        ${PROJECT_SOURCE_DIR}/include/syntax/parser.h
        ${PROJECT_SOURCE_DIR}/include/syntax/cst.h
        ${PROJECT_SOURCE_DIR}/include/errors.h
        ${PROJECT_SOURCE_DIR}/include/core/error.h
        ${PROJECT_SOURCE_DIR}/include/core/json.h
        ${PROJECT_SOURCE_DIR}/include/core/color.h
    COMMENT "Bundling the headers of a generated parser"
)

add_custom_target(langmaker_header
    DEPENDS ${CMAKE_BINARY_DIR}/langmaker.h ${CMAKE_BINARY_DIR}/langmaker_asset.cpp
)

# Static Lib (llangmaker.a)

add_library(langmaker STATIC ${PEG_SOURCES} ${PARSER_SOURCES} ${BUNDLE_SOURCES} ${CMAKE_BINARY_DIR}/langmaker_asset.cpp)

add_dependencies(langmaker langmaker_header)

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