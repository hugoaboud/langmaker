#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>

#include "bundler.h"
#include "syntax/writer.h"
#include "semantics/writer.h"
#include "styling/writer.h"
#include "vscode.h"
#include "wasm.h"

#ifdef WIN32
#define OS_SEP '\\'
#else
#define OS_SEP '/'
#endif

void print_syntax() {
    std::cout << "Syntax: langmaker LANGUAGE_NAME SYNTAX_DEF_PATH SEMANTICS_DEF_PATH [--lss=PATH] [--on-error=fail|stop|continue]" << std::endl;
    std::cout << "  --lss       style sheet used to generate the style and vscode folders" << std::endl;
    std::cout << "  --on-error  what the generated parser does when a prop does not resolve" << std::endl;
    std::cout << "              fail: build nothing, stop: stop at the failing prop (default)," << std::endl;
    std::cout << "              continue: keep every prop that resolves" << std::endl;
}

const semantics::writer::Config parse_config(const std::string& on_error) {
    if (on_error == "fail") return { .on_error = semantics::writer::Config::OnError::FAIL };
    if (on_error == "continue") return { .on_error = semantics::writer::Config::OnError::CONTINUE };
    return { .on_error = semantics::writer::Config::OnError::STOP };
}

/*
    Errors
*/

void print_errors(const std::string& path, const std::string& input, const diag::Errors& values) {
    if (values.size() == 0) return;

    auto sorted = values;
    std::sort(sorted.begin(), sorted.end(), [](const diag::Error& a, const diag::Error& b) {
        return a.pos < b.pos;
    });
    sorted.erase(std::unique(sorted.begin(), sorted.end(), [](const diag::Error& a, const diag::Error& b) {
        return a.pos == b.pos && a.message == b.message;
    }), sorted.end());

    std::cout << " - Errors:" << std::endl;

    size_t count = 0;
    for (const auto& it : sorted) {
        if (++count > 20) {
            std::cout << "     ... and " << (sorted.size() - 20) << " more" << std::endl;
            break;
        }

        if (it.pos == diag::NO_POSITION) {
            std::cout << "     " << path << " (" << it.kind_str() << ") " << it.message << std::endl;
            continue;
        }

        const auto location = diag::locate(input, it.pos);
        const auto line = diag::line_text(input, location.line);

        std::cout << "     " << path << ':' << location.line << ':' << location.column << " (" << it.kind_str() << ") " << it.message << std::endl;
        std::cout << "       " << line << std::endl;
        std::cout << "       " << std::string(location.column > 0 ? location.column - 1 : 0, ' ') << '^' << std::endl;
    }
}

/*
    Generated CLI

    Prints the AST of the input, as a string or as JSON, and exits with a
    non-zero code when the input has errors.
*/

void write_cli(const std::string& langname, const semantics::writer::Config& config) {
    std::ostringstream path;
    path << langname << OS_SEP << "src" << OS_SEP << "cli.cpp";
    std::cout << " - Writing language CLI at '" << path.str() << "'" << std::endl;
    std::ofstream file(path.str());

    file << "#include <iostream>\n";
    file << "#include <string>\n";
    file << "#include \"" << langname << ".h\"\n";
    file << "\n";
    file << "void print_usage() {\n";
    file << "  std::cout << \"Usage: " << langname << "-cli [--json|--str] INPUT\" << std::endl;\n";
    file << "  std::cout << \"  --json  print the AST as JSON\" << std::endl;\n";
    file << "  std::cout << \"  --str   print the AST as a string (default)\" << std::endl;\n";
    file << "  std::cout << \"  INPUT   the text to parse\" << std::endl;\n";
    file << "}\n";
    file << "\n";
    file << "int main(int argc, char* argv[]) {\n";
    file << "  bool json = false;\n";
    file << "  std::string input = \"\";\n";
    file << "\n";
    file << "  for (int i = 1; i < argc; i++) {\n";
    file << "    const std::string arg = argv[i];\n";
    file << "    if (arg == \"--json\") { json = true; continue; }\n";
    file << "    if (arg == \"--str\") { json = false; continue; }\n";
    file << "    if (arg == \"-h\" || arg == \"--help\") { print_usage(); return 0; }\n";
    file << "    input = arg;\n";
    file << "  }\n";
    file << "\n";
    file << "  if (input.size() == 0) {\n";
    file << "    print_usage();\n";
    file << "    return 2;\n";
    file << "  }\n";
    file << "\n";
    file << "  const auto ast = " << langname << "::build(input);\n";
    file << "  const auto errors = ast.all_errors();\n";
    file << "\n";
    file << "  for (const auto& it : errors) std::cerr << it.to_str() << std::endl;\n";
    file << "\n";
    // errors are never copied up the ast, so the cst errors are read where they are
    file << "  std::vector<CSTError> cst_errors;\n";
    file << "  if (ast.cst != nullptr) ast.cst->collect_errors(cst_errors);\n";
    file << "\n";
    file << "  for (const auto& it : cst_errors) {\n";
    file << "    std::cerr << \"error at \" << it.pos << \" (SYNTAX): \" << it.message << std::endl;\n";
    file << "  }\n";
    file << "\n";
    if (config.on_error == semantics::writer::Config::OnError::FAIL) {
        file << "  // OnError::FAIL builds nothing on error\n";
        file << "  if (errors.size() > 0) return 1;\n";
    }
    else {
        file << "  std::cout << (json ? ast.to_json() : ast.to_str()) << std::endl;\n";
        file << "  if (errors.size() > 0) return 1;\n";
    }
    file << "  return 0;\n";
    file << "}\n";

    file.close();
}

/*
    Generated CMake
*/

void write_cmake(const std::string& langname, const bool extension) {
    std::ostringstream path;
    path << langname << OS_SEP << "CMakeLists.txt";
    std::cout << " - Writing CMake file at '" << path.str() << "'" << std::endl;
    std::ofstream file(path.str());

    file << "cmake_minimum_required(VERSION 3.22.1)\n";
    file << "set (CMAKE_CXX_STANDARD 20)\n";
    file << "set (CMAKE_CXX_STANDARD_REQUIRED ON)\n";
    file << "set (CMAKE_CXX_FLAGS \"${CMAKE_CXX_FLAGS}\")\n";
    file << "\n";
    file << "set(CMAKE_BUILD_TYPE Release)\n";
    file << "project (" << langname << ")\n";
    file << "\n";
    file << "set(SOURCES\n";
    file << "    src/" << langname << ".cpp\n";
    file << ")\n";
    file << "set(CLI_SOURCES\n";
    file << "    src/cli.cpp\n";
    file << ")\n";
    file << "set(WASM_SOURCES\n";
    file << "    ${PROJECT_SOURCE_DIR}/src/" << langname << ".cpp\n";
    file << "    ${PROJECT_SOURCE_DIR}/src/wasm.cpp\n";
    file << ")\n";
    file << "\n";
    file << "# Static Lib (include/" << langname << ".h + lib" << langname << ".a)\n";
    file << "\n";
    file << "add_library(" << langname << " STATIC ${SOURCES})\n";
    file << "\n";
    file << "target_include_directories(" << langname << "\n";
    file << "    PUBLIC ${PROJECT_SOURCE_DIR}/include\n";
    file << ")\n";
    file << "\n";
    file << "set_target_properties(" << langname << " PROPERTIES\n";
    file << "    POSITION_INDEPENDENT_CODE ON\n";
    file << ")\n";
    file << "\n";
    file << "# Dynamic Lib (include/" << langname << ".h + lib" << langname << ".so)\n";
    file << "\n";
    file << "add_library(" << langname << "-shared SHARED ${SOURCES})\n";
    file << "\n";
    file << "target_include_directories(" << langname << "-shared\n";
    file << "    PUBLIC ${PROJECT_SOURCE_DIR}/include\n";
    file << ")\n";
    file << "\n";
    file << "set_target_properties(" << langname << "-shared PROPERTIES\n";
    file << "    OUTPUT_NAME " << langname << "\n";
    file << ")\n";
    file << "\n";
    file << "# CLI (" << langname << "-cli)\n";
    file << "\n";
    file << "add_executable(" << langname << "-cli ${CLI_SOURCES})\n";
    file << "\n";
    file << "target_link_libraries(" << langname << "-cli\n";
    file << "    PUBLIC " << langname << "\n";
    file << ")\n";
    file << "\n";
    file << "# WASM (" << langname << ".wasm + " << langname << ".mjs + " << langname << ".ts)\n";
    file << "\n";
    file << "find_program(EMXX em++)\n";
    file << "\n";
    file << "if(EMXX)\n";
    file << "add_custom_command(\n";
    file << "    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".mjs ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".wasm\n";
    file << "    COMMAND ${EMXX} ${WASM_SOURCES}\n";
    file << "        -I${PROJECT_SOURCE_DIR}/include\n";
    file << "        -std=c++20 -O2 --bind\n";
    file << "        -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH=1\n";
    file << "        -o ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".mjs\n";
    file << "    DEPENDS ${WASM_SOURCES} ${PROJECT_SOURCE_DIR}/include/" << langname << ".h\n";
    file << "    COMMENT \"Building " << langname << ".wasm\"\n";
    file << ")\n";
    file << "\n";
    file << "add_custom_target(" << langname << "-wasm\n";
    file << "    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".mjs ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".wasm\n";
    file << "    COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_SOURCE_DIR}/" << langname << ".ts ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".ts\n";
    file << ")\n";
    file << "else()\n";
    file << "add_custom_target(" << langname << "-wasm\n";
    file << "    COMMAND ${CMAKE_COMMAND} -E echo \"[langmaker] em++ not found, install Emscripten to build " << langname << ".wasm\"\n";
    file << "    COMMAND ${CMAKE_COMMAND} -E false\n";
    file << ")\n";
    file << "endif()\n";

    if (extension) {
        file << "\n";
        file << "# VSCode Extension (vscode/)\n";
        file << "\n";
        file << "add_custom_target(" << langname << "-vscode\n";
        file << "    DEPENDS " << langname << "-wasm\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_SOURCE_DIR}/vscode/syntaxes\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_SOURCE_DIR}/vscode/style\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_SOURCE_DIR}/vscode/wasm\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_SOURCE_DIR}/style/" << langname << ".tmLanguage.json ${PROJECT_SOURCE_DIR}/vscode/syntaxes/\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_SOURCE_DIR}/style/" << langname << ".lss.json ${PROJECT_SOURCE_DIR}/vscode/style/\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".mjs ${PROJECT_SOURCE_DIR}/vscode/wasm/\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/" << langname << ".wasm ${PROJECT_SOURCE_DIR}/vscode/wasm/\n";
        file << "    COMMAND ${CMAKE_COMMAND} -E echo \"[langmaker] VSCode extension built at vscode/\"\n";
        file << ")\n";
    }

    file.close();
}

/*
    Generated Build Script
*/

void write_build_sh(const std::string& langname, const bool extension) {
    std::ostringstream path;
    path << langname << OS_SEP << "build.sh";
    std::cout << " - Writing build script at '" << path.str() << "'" << std::endl;
    std::ofstream file(path.str());

    file << "set -e\n";
    file << "\n";
    file << "TARGET=\"$1\"\n";
    file << "\n";
    file << "if [ -z \"$TARGET\" ]; then\n";
    file << "    echo \"What do you want to build?\"\n";
    file << "    echo \"  1) Static library    include/" << langname << ".h + lib" << langname << ".a\"\n";
    file << "    echo \"  2) Dynamic library   include/" << langname << ".h + lib" << langname << ".so\"\n";
    file << "    echo \"  3) Binary            " << langname << "-cli\"\n";
    file << "    echo \"  4) WASM + TypeScript " << langname << ".wasm + " << langname << ".ts\"\n";
    if (extension) {
        file << "    echo \"  5) VSCode extension  " << langname << ".vsix\"\n";
        file << "    printf \"Choice [1-5]: \"\n";
    }
    else {
        file << "    printf \"Choice [1-4]: \"\n";
    }
    file << "    read TARGET || TARGET=\"\"\n";
    file << "fi\n";
    file << "\n";
    file << "case \"$TARGET\" in\n";
    file << "    1|static)\n";
    file << "        MAKE_TARGET=" << langname << "\n";
    file << "        ARTIFACTS=\"build/lib" << langname << ".a\"\n";
    file << "        ;;\n";
    file << "    2|dynamic)\n";
    file << "        MAKE_TARGET=" << langname << "-shared\n";
    file << "        ARTIFACTS=\"build/lib" << langname << ".so\"\n";
    file << "        ;;\n";
    file << "    3|binary)\n";
    file << "        MAKE_TARGET=" << langname << "-cli\n";
    file << "        ARTIFACTS=\"build/" << langname << "-cli\"\n";
    file << "        ;;\n";
    file << "    4|wasm)\n";
    file << "        if ! command -v em++ >/dev/null 2>&1; then\n";
    file << "            echo \"ERROR: em++ not found.\"\n";
    file << "            echo \" - Install and activate Emscripten to build " << langname << ".wasm\"\n";
    file << "            echo \" - See https://emscripten.org/docs/getting_started/downloads.html\"\n";
    file << "            exit 1\n";
    file << "        fi\n";
    file << "        MAKE_TARGET=" << langname << "-wasm\n";
    file << "        ARTIFACTS=\"build/" << langname << ".wasm build/" << langname << ".ts build/" << langname << ".mjs\"\n";
    file << "        ;;\n";
    if (extension) {
        file << "    5|vscode)\n";
        file << "        if ! command -v em++ >/dev/null 2>&1; then\n";
        file << "            echo \"ERROR: em++ not found.\"\n";
        file << "            echo \" - Install and activate Emscripten to build the " << langname << " VSCode extension\"\n";
        file << "            echo \" - See https://emscripten.org/docs/getting_started/downloads.html\"\n";
        file << "            exit 1\n";
        file << "        fi\n";
        file << "        MAKE_TARGET=" << langname << "-vscode\n";
        file << "        ARTIFACTS=\"build/" << langname << ".vsix\"\n";
        file << "        ;;\n";
    }
    file << "    *)\n";
    file << "        echo \"ERROR: invalid choice '$TARGET', expected 1-" << (extension ? 5 : 4) << "\"\n";
    file << "        exit 1\n";
    file << "        ;;\n";
    file << "esac\n";
    file << "\n";
    file << "rm -rf build\n";
    file << "mkdir build\n";
    file << "cd build\n";
    file << "cmake ..\n";
    file << "make \"$MAKE_TARGET\"\n";
    file << "cd ..\n";
    file << "\n";
    if (extension) {
        file << "\n";
        file << "if [ \"$MAKE_TARGET\" = \"" << langname << "-vscode\" ]; then\n";
        file << "    STAGE=\"build/vsix\"\n";
        file << "    VSIX=\"build/" << langname << ".vsix\"\n";
        file << "    rm -rf \"$STAGE\" \"$VSIX\"\n";
        file << "    mkdir -p \"$STAGE/extension\"\n";
        file << "    cp -R vscode/. \"$STAGE/extension/\"\n";
        file << "    rm -f \"$STAGE/extension/extension.vsixmanifest\" \"$STAGE/extension/[Content_Types].xml\"\n";
        file << "    cp vscode/extension.vsixmanifest vscode/\"[Content_Types].xml\" \"$STAGE/\"\n";
        file << "\n";
        file << "    if command -v python3 >/dev/null 2>&1; then\n";
        file << "        python3 - \"$VSIX\" <<'PY'\n";
        file << "import os\n";
        file << "import sys\n";
        file << "import zipfile\n";
        file << "\n";
        file << "with zipfile.ZipFile(sys.argv[1], \"w\", zipfile.ZIP_DEFLATED) as zf:\n";
        file << "    for name in [\"[Content_Types].xml\", \"extension.vsixmanifest\"]:\n";
        file << "        zf.write(\"build/vsix/\" + name, name)\n";
        file << "    for root, dirs, files in os.walk(\"build/vsix/extension\"):\n";
        file << "        dirs.sort()\n";
        file << "        for name in sorted(files):\n";
        file << "            path = os.path.join(root, name)\n";
        file << "            zf.write(path, os.path.relpath(path, \"build/vsix\").replace(os.sep, \"/\"))\n";
        file << "PY\n";
        file << "    elif command -v zip >/dev/null 2>&1; then\n";
        file << "        (cd \"$STAGE\" && zip -q -X -r \"../../$VSIX\" \"[Content_Types].xml\" extension.vsixmanifest extension)\n";
        file << "    else\n";
        file << "        echo \"ERROR: both python3 and zip are missing, cannot package " << langname << ".vsix\"\n";
        file << "        exit 1\n";
        file << "    fi\n";
        file << "\n";
        file << "    rm -rf \"$STAGE\"\n";
        file << "fi\n";
    }
    file << "\n";
    file << "echo \"Built: $ARTIFACTS\"\n";
    if (extension) {
        file << "if [ \"$MAKE_TARGET\" = \"" << langname << "-vscode\" ]; then\n";
        file << "    echo \" - Install it with: code --install-extension $ARTIFACTS\"\n";
        file << "    echo \" - Or run it in place with: code --extensionDevelopmentPath=vscode\"\n";
        file << "fi\n";
    }

    file.close();
}

/*
    Generated Wasm Module (bindings + typescript)
*/

void write_wasm(const std::string& langname, const semantics::Schema& schema) {
    auto module = wasm::write_module(langname, schema);

    if (module.code != wasm::res_t::Code::OK) {
        std::cout << "ERROR: Failed generating the wasm module." << std::endl;
        std::cout << " - Module error code:" << +module.code << std::endl;
        return;
    }

    std::ostringstream cpp_path;
    cpp_path << langname << OS_SEP << "src" << OS_SEP << "wasm.cpp";
    std::cout << " - Writing wasm bindings at '" << cpp_path.str() << "'" << std::endl;
    std::ofstream cpp_file(cpp_path.str());
    cpp_file << module.cpp;
    cpp_file.close();

    std::ostringstream ts_path;
    ts_path << langname << OS_SEP << langname << ".ts";
    std::cout << " - Writing wasm typings at '" << ts_path.str() << "'" << std::endl;
    std::ofstream ts_file(ts_path.str());
    ts_file << module.ts;
    ts_file.close();
}

/*
    Generated Style and VSCode Extension
*/

void write_style_files(const std::string& langname, const std::string& path, const std::string& input, const lss::Schema& style, const syntax::Schema& syntax) {
    auto res = lss::write_style(langname, style, syntax);

    if (res.code != lss::writer::res_t::Code::OK) {
        std::cout << "ERROR: Failed generating the style files." << std::endl;
        std::cout << " - Style error code:" << +res.code << std::endl;
        print_errors(path, input, res.errors);
        return;
    }

    for (const auto& it : res.warnings) {
        std::cout << "WARNING: " << it.message << std::endl;
    }

    std::ostringstream grammar_path;
    grammar_path << langname << OS_SEP << "style" << OS_SEP << langname << ".tmLanguage.json";
    std::cout << " - Writing textmate grammar at '" << grammar_path.str() << "'" << std::endl;
    std::ofstream grammar_file(grammar_path.str());
    grammar_file << res.grammar;
    grammar_file.close();

    std::ostringstream json_path;
    json_path << langname << OS_SEP << "style" << OS_SEP << langname << ".lss.json";
    std::cout << " - Writing style JSON at '" << json_path.str() << "'" << std::endl;
    std::ofstream json_file(json_path.str());
    json_file << res.json;
    json_file.close();

    auto extension = vscode::write_extension(langname, style, res.grammar);

    if (extension.code != vscode::res_t::Code::OK) {
        std::cout << "ERROR: Failed generating the VSCode extension." << std::endl;
        std::cout << " - Extension error code:" << +extension.code << std::endl;
        return;
    }

    for (const auto& it : extension.files) {
        std::ostringstream path;
        path << langname << OS_SEP << "vscode" << OS_SEP << it.path;
        std::cout << " - Writing VSCode extension file at '" << path.str() << "'" << std::endl;
        std::ofstream file(path.str());
        file << it.content;
        file.close();
    }
}

int main(int argc, char* argv[]) {

    if (argc < 4) {
        std::cout << "ERROR: Missing required arguments." << std::endl;
        print_syntax();
        return -1;
    }

    std::string langname = argv[1];
    std::cout << "Building language '" << langname << "'" << std::endl;

    std::string on_error = "continue";
    std::string lss_path = "";
    std::string lss_def = "";

    for (int i = 4; i < argc; i++) {
        const std::string arg = argv[i];
        if (arg.rfind("--on-error=", 0) == 0) { on_error = arg.substr(11); continue; }
        if (arg.rfind("--lss=", 0) == 0) { lss_path = arg.substr(6); continue; }
        std::cout << "ERROR: Unknown argument '" << arg << "'." << std::endl;
        print_syntax();
        return -1;
    }

    if (on_error != "fail" && on_error != "stop" && on_error != "continue") {
        std::cout << "ERROR: Invalid --on-error '" << on_error << "'." << std::endl;
        print_syntax();
        return -1;
    }
    
    // EBNF

    std::string ebnf_path = argv[2];
    std::cout << " - Reading EBNF file from '" << ebnf_path << "'" << std::endl;

    std::ifstream ebnf_file(argv[2]);
    std::ostringstream ebnf_file_str;
    ebnf_file_str << ebnf_file.rdbuf();
    std::string ebnf = ebnf_file_str.str();
    ebnf_file.close();
    std::cout << " - EBNF file has " << ebnf.size() << " bytes" << std::endl;
    
    if (ebnf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found EBNF file." << std::endl;
        return 1;
    }
    
    // GSF

    std::string gsf_path = argv[3];
    std::cout << " - Reading GSF file from '" << gsf_path << "'" << std::endl;

    std::ifstream gsf_file(argv[3]);
    std::ostringstream gsf_file_str;
    gsf_file_str << gsf_file.rdbuf();
    std::string gsf = gsf_file_str.str();
    gsf_file.close();
    std::cout << " - GSF file has " << gsf.size() << " bytes" << std::endl;
    
    if (gsf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found GSF file." << std::endl;
        return 1;
    }

    // Syntax

    std::cout << " - Generating syntax parser from EBNF" << std::endl;
    auto syntax = syntax::write_parser(langname, ebnf);

    if (syntax.code != syntax::writer::res_t::Code::OK) {
        std::cout << "ERROR: Failed parsing EBNF." << std::endl;
        std::cout << " - Parser error code:" << +syntax.code << std::endl;
        std::cout << " - EBNF error code:" << +syntax.syntax_error_code << std::endl;
        print_errors(ebnf_path, ebnf, syntax.errors);
        return -1;
    }
    
    // Semantics

    std::cout << " - Generating semantics parser from GSF" << std::endl;
    const auto config = parse_config(on_error);
    auto semantics = semantics::write_parser(langname, *syntax.schema, gsf, config);

    if (semantics.code != semantics::writer::res_t::Code::OK) {
        std::cout << "ERROR: Failed parsing GSF." << std::endl;
        std::cout << " - Parser error code:" << +semantics.code << std::endl;
        std::cout << " - GSF error code:" << +semantics.semantics_error_code << std::endl;
        print_errors(gsf_path, gsf, semantics.errors);
        return -1;
    }

    // Style

    std::optional<lss::res_t> style;
    if (lss_path.size() > 0) {
        std::cout << " - Reading LSS file from '" << lss_path << "'" << std::endl;

        std::ifstream lss_file(lss_path);
        std::ostringstream lss_file_str;
        lss_file_str << lss_file.rdbuf();
        lss_def = lss_file_str.str();
        lss_file.close();
        std::cout << " - LSS file has " << lss_def.size() << " bytes" << std::endl;

        if (lss_def.size() == 0) {
            std::cout << "ERROR: Empty or Not Found LSS file." << std::endl;
            return 1;
        }

        std::cout << " - Generating style parsers from LSS" << std::endl;
        style.emplace(lss::build(*syntax.schema, *semantics.schema, lss_def));

        if (style->code != lss::res_t::Code::OK) {
            std::cout << "ERROR: Failed parsing LSS." << std::endl;
            std::cout << " - LSS error code:" << +style->code << std::endl;
            print_errors(lss_path, lss_def, style->errors);
            delete syntax.schema;
            delete semantics.schema;
            return -1;
        }
    }

    // Project structure

    std::filesystem::create_directories(langname);

    if (style.has_value()) {
        std::ostringstream style_folder;
        style_folder << langname << OS_SEP << "style" << OS_SEP;
        std::filesystem::create_directories(style_folder.str());

        std::ostringstream vscode_folder;
        vscode_folder << langname << OS_SEP << "vscode" << OS_SEP << "syntaxes" << OS_SEP;
        std::filesystem::create_directories(vscode_folder.str());
    }
    
    std::ostringstream include_folder;
    include_folder << langname << OS_SEP << "include" << OS_SEP;
    std::filesystem::create_directories(include_folder.str());

    std::ostringstream src_folder;
    src_folder << langname << OS_SEP << "src" << OS_SEP;
    std::filesystem::create_directories(src_folder.str());
    
    // Project Bundle (Header and CPP)

    bundle(langname, syntax, &semantics, include_folder.str(), src_folder.str());

    // Project CLI

    write_cli(langname, config);

    // Project WASM Module

    write_wasm(langname, *semantics.schema);

    // Project Style and VSCode Extension

    if (style.has_value()) {
        write_style_files(langname, lss_path, lss_def, *style->schema, *syntax.schema);
        delete style->schema;
    }

    // Project CMake

    write_cmake(langname, style.has_value());

    // Project Build Script

    write_build_sh(langname, style.has_value());

    delete syntax.schema;
    delete semantics.schema;
}
