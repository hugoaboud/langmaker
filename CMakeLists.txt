cmake_minimum_required(VERSION 3.22.1)
set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )

set(CMAKE_BUILD_TYPE Debug)
project (langmaker)

set(SYNTAX_SOURCES
    src/syntax/parser.cpp
    src/syntax/impl.cpp
    src/syntax/writer.cpp
)

set(SEMANTICS_SOURCES
    src/semantics/parser.cpp
    src/semantics/impl.cpp
    src/semantics/writer.cpp
)

set(LSS_SOURCES
    src/lss/parser.cpp
    src/lss/impl.cpp
    src/lss/ast.cpp
    src/lss/writer.cpp
)

set(MAIN_SOURCES
    src/bundler.cpp
    src/vscode.cpp
    src/wasm.cpp
)

# Assets inlined into generated languages (see tools/make_inline_header.cpp).
# Keep this list authoritative: the inline header is generated from it, so it
# can never drift from the headers langmaker is built with.

set(INLINE_ASSETS
    "include/cst.h=__INLINE_CST"
    "include/ast.h=__INLINE_AST"
    "include/util/string.h=__INLINE_UTIL_STRING"
    "include/syntax/impl.h=__INLINE_SYNTAX_IMPL"
    "include/semantics/impl.h=__INLINE_SEMANTICS_IMPL"
)

set(INLINE_DIR ${CMAKE_CURRENT_BINARY_DIR}/include)
set(INLINE_HEADER ${INLINE_DIR}/inline.h)

set(INLINE_FILES)
foreach(ASSET ${INLINE_ASSETS})
    string(REPLACE "=" ";" ASSET_PARTS ${ASSET})
    list(GET ASSET_PARTS 0 ASSET_PATH)
    list(APPEND INLINE_FILES ${PROJECT_SOURCE_DIR}/${ASSET_PATH})
endforeach()

# Tool: Make Semantics Parser (make-semantics)

add_executable(make-semantics ${SYNTAX_SOURCES} tools/make_semantics_parser.cpp)

target_include_directories(make-semantics
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

add_custom_command(
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  OUTPUT ${PROJECT_SOURCE_DIR}/src/semantics/impl.cpp
  DEPENDS ${PROJECT_SOURCE_DIR}/schema/gsf.ebnf tools/make_semantics_parser.cpp
  COMMAND make-semantics
)

# Tool: Make LSS Parser (make-lss)

add_executable(make-lss ${SYNTAX_SOURCES} tools/make_lss_parser.cpp)

target_include_directories(make-lss
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

add_custom_command(
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  OUTPUT ${PROJECT_SOURCE_DIR}/src/lss/impl.cpp
  DEPENDS ${PROJECT_SOURCE_DIR}/schema/lss.ebnf tools/make_lss_parser.cpp
  COMMAND make-lss
)

# Tool: Make LSS Semantics Parser (make-lss-ast)

add_executable(make-lss-ast ${SYNTAX_SOURCES} ${SEMANTICS_SOURCES} src/lss/impl.cpp tools/make_lss_semantics.cpp)

target_include_directories(make-lss-ast
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

add_custom_command(
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  OUTPUT ${PROJECT_SOURCE_DIR}/src/lss/ast.cpp ${PROJECT_SOURCE_DIR}/include/lss/nodes.h
  DEPENDS ${PROJECT_SOURCE_DIR}/schema/lss.ebnf ${PROJECT_SOURCE_DIR}/schema/lss.gsf tools/make_lss_semantics.cpp
  COMMAND make-lss-ast
)

# Tool: Make Inline Header (make-inline)

add_executable(make-inline tools/make_inline_header.cpp)

add_custom_command(
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  OUTPUT ${INLINE_HEADER}
  DEPENDS tools/make_inline_header.cpp make-inline ${INLINE_FILES}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${INLINE_DIR}
  COMMAND make-inline ${INLINE_HEADER} ${INLINE_ASSETS}
)

# Static Lib (llang.a)

add_library(lang STATIC ${SYNTAX_SOURCES} ${SEMANTICS_SOURCES} ${LSS_SOURCES} ${MAIN_SOURCES} ${INLINE_HEADER})

target_include_directories(lang
    PRIVATE ${INLINE_DIR}
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

# Tests

add_executable(test test/lib/main.cpp)

target_include_directories(test
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(test
    PUBLIC lang
)

# CLI

add_executable(langmaker src/cli.cpp)

target_include_directories(langmaker
    PRIVATE ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(langmaker
    PUBLIC lang
)

## Target
#add_subdirectory(target)