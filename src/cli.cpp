#include <iostream>
#include <algorithm>
#include <fstream>
#include <optional>
#include <sstream>
#include <filesystem>
#include <string>
#include <vector>

#include "bundler.h"
#include "manifest/parser.h"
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

static const std::string MANIFEST_FILE = ".langmaker";

void print_syntax() {
    std::cout << "Syntax: langmaker [PROJECT_DIR] [--on-error=fail|stop|continue]" << std::endl;
    std::cout << "  PROJECT_DIR  directory holding a '" << MANIFEST_FILE << "' file (default: .)" << std::endl;
    std::cout << "  --on-error   what a generated parser does when a prop does not resolve" << std::endl;
    std::cout << "               fail: build nothing, stop: stop at the failing prop," << std::endl;
    std::cout << "               continue: keep every prop that resolves (default)" << std::endl;
}

static const semantics::writer::Config parse_config(const std::string& on_error) {
    if (on_error == "fail") return { .on_error = semantics::writer::Config::OnError::FAIL };
    if (on_error == "stop") return { .on_error = semantics::writer::Config::OnError::STOP };
    return { .on_error = semantics::writer::Config::OnError::CONTINUE };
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
        return a.pos == b.pos && a.message() == b.message();
    }), sorted.end());

    std::cout << " - Errors:" << std::endl;

    size_t count = 0;
    for (const auto& it : sorted) {
        if (++count > 20) {
            std::cout << "     ... and " << (sorted.size() - 20) << " more" << std::endl;
            break;
        }

        if (!it.located()) {
            std::cout << "     " << path << " (" << it.kind_str() << ") " << it.message() << std::endl;
            continue;
        }

        // an error of a tree knows its line and column, one of the text is a position
        const auto location = it.pos == diag::NO_POSITION
            ? diag::Location{ .line = it.line, .column = it.column }
            : diag::locate(input, it.pos);
        const auto line = diag::line_text(input, location.line);

        std::cout << "     " << path << ':' << location.line << ':' << location.column << " (" << it.kind_str() << ") " << it.message() << std::endl;
        std::cout << "       " << line << std::endl;
        std::cout << "       " << std::string(location.column > 0 ? location.column - 1 : 0, ' ') << '^' << std::endl;
    }
}

/*
    Files
*/

static const std::string read_file(const std::string& path) {
    std::ifstream file(path);
    std::ostringstream buf;
    buf << file.rdbuf();
    return buf.str();
}

static const std::string join(const std::string& dir, const std::string& path) {
    if (dir.size() == 0) return path;
    return dir + OS_SEP + path;
}

static void write_file(const std::string& path, const std::string& content) {
    const std::filesystem::path file_path(path);
    if (file_path.has_parent_path()) std::filesystem::create_directories(file_path.parent_path());
    std::ofstream file(path);
    file << content;
}

/*
    Built languages

    A language of the manifest that was read: its parsers, its style, and the
    files they generate.
*/

struct BuiltLanguage {
    const manifest::Language* info;
    const std::string id;
    const std::string ns;
    /** No EBNF: the language is styled by regular expressions only. */
    const std::optional<syntax::writer::res_t> syntax;
    const std::optional<semantics::writer::res_t> semantics;
    const std::optional<lss::res_t> style;
    const std::string style_json;
    const std::string grammar;

    bool has_syntax() const { return this->syntax.has_value(); }
    bool has_semantics() const { return this->semantics.has_value(); }
    bool has_style() const { return this->style.has_value(); }
};

// A language without an EBNF is highlighted by the patterns of its style sheet
static bool build_style(const std::string& dir, const manifest::Language& info, std::vector<BuiltLanguage>& out) {
    const std::string id = info.id();

    std::cout << "Language '" << info.name << "' (" << id << ")" << std::endl;
    std::cout << " - No EBNF, the language is styled without being parsed" << std::endl;

    const std::string lss_path = join(dir, info.style);
    const std::string lss_def = read_file(lss_path);
    std::cout << " - Reading LSS file from '" << lss_path << "' (" << lss_def.size() << " bytes)" << std::endl;

    if (lss_def.size() == 0) {
        std::cout << "ERROR: Empty or Not Found LSS file." << std::endl;
        return false;
    }

    auto style = lss::build(lss_def);
    if (style.code != err::Code::OK) {
        std::cout << "ERROR: Failed parsing LSS." << std::endl;
        std::cout << " - LSS error code:" << err::name(style.code) << std::endl;
        print_errors(lss_path, lss_def, style.errors);
        delete style.schema;
        return false;
    }

    auto written = lss::write_regex_style(id, *style.schema);
    for (const auto& it : written.warnings) std::cout << "WARNING: " << it.message() << std::endl;

    if (written.code != err::Code::OK) {
        std::cout << "ERROR: Failed generating the style files." << std::endl;
        std::cout << " - Style error code:" << err::name(written.code) << std::endl;
        print_errors(lss_path, lss_def, written.errors);
        delete style.schema;
        return false;
    }

    out.push_back(BuiltLanguage{
        .info = &info,
        .id = id,
        .ns = info.ns(),
        .syntax = std::nullopt,
        .semantics = std::nullopt,
        .style = style,
        .style_json = written.json,
        .grammar = written.grammar
    });

    return true;
}

static bool build_language(const std::string& dir, const manifest::Language& info, const semantics::writer::Config& config, std::vector<BuiltLanguage>& out) {
    const std::string id = info.id();
    const std::string ns = info.ns();

    std::cout << "Language '" << info.name << "' (" << id << ")" << std::endl;

    // Syntax

    const std::string syntax_path = join(dir, info.syntax);
    const std::string ebnf = read_file(syntax_path);
    std::cout << " - Reading EBNF file from '" << syntax_path << "' (" << ebnf.size() << " bytes)" << std::endl;

    if (ebnf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found EBNF file." << std::endl;
        return false;
    }

    std::cout << " - Generating syntax parser from EBNF" << std::endl;
    auto syntax = syntax::write_parser(ns, ebnf, { .header_path = id + ".h" });

    if (syntax.code != err::Code::OK) {
        std::cout << "ERROR: Failed parsing EBNF." << std::endl;
        std::cout << " - Parser error code:" << err::name(syntax.code) << std::endl;
        std::cout << " - EBNF error code:" << err::name(syntax.syntax_error_code) << std::endl;
        print_errors(syntax_path, ebnf, syntax.errors);
        delete syntax.schema;
        return false;
    }

    // Semantics

    std::optional<semantics::writer::res_t> semantics;

    if (info.has_semantics()) {
        const std::string gsf_path = join(dir, info.semantics);
        const std::string gsf = read_file(gsf_path);
        std::cout << " - Reading GSF file from '" << gsf_path << "' (" << gsf.size() << " bytes)" << std::endl;

        if (gsf.size() == 0) {
            std::cout << "ERROR: Empty or Not Found GSF file." << std::endl;
            delete syntax.schema;
            return false;
        }

        std::cout << " - Generating semantics parser from GSF" << std::endl;
        semantics.emplace(semantics::write_parser(ns, *syntax.schema, gsf, {
            .on_error = config.on_error,
            .header_path = id + ".h"
        }));

        if (semantics->code != err::Code::OK) {
            std::cout << "ERROR: Failed parsing GSF." << std::endl;
            std::cout << " - Parser error code:" << err::name(semantics->code) << std::endl;
            std::cout << " - GSF error code:" << err::name(semantics->semantics_error_code) << std::endl;
            print_errors(gsf_path, gsf, semantics->errors);
            delete semantics->schema;
            delete syntax.schema;
            return false;
        }
    }

    // Style

    std::optional<lss::res_t> style;
    std::string style_json = "";
    std::string grammar = "";

    if (info.has_style()) {
        const std::string lss_path = join(dir, info.style);
        const std::string lss_def = read_file(lss_path);
        std::cout << " - Reading LSS file from '" << lss_path << "' (" << lss_def.size() << " bytes)" << std::endl;

        if (lss_def.size() == 0) {
            std::cout << "ERROR: Empty or Not Found LSS file." << std::endl;
            if (semantics.has_value()) delete semantics->schema;
            delete syntax.schema;
            return false;
        }

        std::cout << " - Generating style parsers from LSS" << std::endl;
        style.emplace(semantics.has_value()
            ? lss::build(*syntax.schema, *semantics->schema, lss_def)
            : lss::build(lss_def));

        if (style->code != err::Code::OK) {
            std::cout << "ERROR: Failed parsing LSS." << std::endl;
            std::cout << " - LSS error code:" << err::name(style->code) << std::endl;
            print_errors(lss_path, lss_def, style->errors);
            delete style->schema;
            if (semantics.has_value()) delete semantics->schema;
            delete syntax.schema;
            return false;
        }

        // a parsed language derives its patterns from the EBNF
        auto written = lss::write_style(id, *style->schema, *syntax.schema);

        for (const auto& it : written.warnings) std::cout << "WARNING: " << it.message() << std::endl;

        if (written.code != err::Code::OK) {
            std::cout << "ERROR: Failed generating the style files." << std::endl;
            std::cout << " - Style error code:" << err::name(written.code) << std::endl;
            print_errors(lss_path, lss_def, written.errors);
            delete style->schema;
            if (semantics.has_value()) delete semantics->schema;
            delete syntax.schema;
            return false;
        }

        style_json = written.json;
        grammar = written.grammar;
    }

    out.push_back(BuiltLanguage{
        .info = &info,
        .id = id,
        .ns = ns,
        .syntax = syntax,
        .semantics = semantics,
        .style = style,
        .style_json = style_json,
        .grammar = grammar
    });

    return true;
}

/*
    Project files
*/

static void write_language_files(const std::string& dir, const BuiltLanguage& language) {
    if (!language.has_syntax()) return;

    const std::string include_dir = join(dir, "include");
    const std::string src_dir = join(dir, "src");
    std::filesystem::create_directories(include_dir);
    std::filesystem::create_directories(src_dir);

    // header and parser of the language

    std::cout << " - Writing language header at '" << join(include_dir, language.id + ".h") << "'" << std::endl;
    std::cout << " - Writing language parser at '" << join(src_dir, language.id + ".cpp") << "'" << std::endl;
    bundle(language.id, *language.syntax, language.has_semantics() ? &*language.semantics : nullptr, include_dir + OS_SEP, src_dir + OS_SEP);

    // wasm module and typings

    if (!language.has_semantics()) return;

    auto module = wasm::write_module(language.ns, *language.semantics->schema, { .header_path = language.id + ".h" });

    if (module.code != err::Code::OK) {
        std::cout << "WARNING: Failed generating the wasm module of '" << language.id << "'" << std::endl;
        return;
    }

    std::cout << " - Writing wasm bindings at '" << join(src_dir, "wasm_" + language.id + ".cpp") << "'" << std::endl;
    write_file(join(src_dir, "wasm_" + language.id + ".cpp"), module.cpp);

    std::cout << " - Writing wasm typings at '" << join(dir, language.id + ".ts") << "'" << std::endl;
    write_file(join(dir, language.id + ".ts"), module.ts);
}

static void write_style_files(const std::string& dir, const BuiltLanguage& language) {
    if (!language.has_style()) return;

    const std::string style_dir = join(dir, "style");
    std::filesystem::create_directories(style_dir);

    std::cout << " - Writing textmate grammar at '" << join(style_dir, language.id + ".tmLanguage.json") << "'" << std::endl;
    write_file(join(style_dir, language.id + ".tmLanguage.json"), language.grammar);

    std::cout << " - Writing style JSON at '" << join(style_dir, language.id + ".lss.json") << "'" << std::endl;
    write_file(join(style_dir, language.id + ".lss.json"), language.style_json);
}

/*
    Generated CLI

    One binary for every language of the project: it asks for the language to
    parse, by id, name or file extension, and prints its tree.
*/

static void write_cli_body(std::ostream& file, const BuiltLanguage& language) {
    const std::string fn = "parse_" + language.ns;

    file << "static int " << fn << "(bool json, const std::string& input) {" << std::endl;

    if (language.has_semantics()) {
        file << "  const auto ast = " << language.ns << "::build(input);" << std::endl;
        // the errors of the text are handed to the nodes they belong to, so the
        // tree holds every error of the document
        file << "  const auto errors = ast.all_errors();" << std::endl;
        file << "  for (const auto& it : errors) std::cerr << it.to_str() << std::endl;" << std::endl;
        file << std::endl;
        file << "  std::cout << (json ? ast.to_json() : ast.to_str()) << std::endl;" << std::endl;
        file << "  return errors.size() > 0 ? 1 : 0;" << std::endl;
    }
    else {
        file << "  const CSTNode cst = " << language.ns << "::parse(input);" << std::endl;
        file << "  std::vector<CSTError> errors;" << std::endl;
        file << "  cst.collect_errors(errors);" << std::endl;
        file << "  for (const auto& it : errors) std::cerr << \"error at \" << it.pos << " << "\" (SYNTAX): \" << it.message() << std::endl;" << std::endl;
        file << std::endl;
        file << "  std::cout << (json ? cst.to_json(input) : cst.to_str(input)) << std::endl;" << std::endl;
        file << "  return errors.size() > 0 ? 1 : 0;" << std::endl;
    }

    file << "}" << std::endl;
    file << std::endl;
}

static void write_cli(const std::string& dir, const std::string& project, const std::vector<BuiltLanguage>& languages) {
    const std::string path = join(join(dir, "src"), "cli.cpp");
    std::cout << " - Writing language CLI at '" << path << "'" << std::endl;

    std::ostringstream file;
    file << "#include <iostream>" << std::endl;
    file << "#include <string>" << std::endl;
    file << "#include <vector>" << std::endl;
    for (const auto& it : languages) {
        file << "#include \"" << it.id << ".h\"" << std::endl;
    }
    file << std::endl;

    file << "void print_usage() {" << std::endl;
    file << "  std::cout << \"Usage: " << project << "-cli [--json|--str] LANGUAGE INPUT\" << std::endl;" << std::endl;
    file << "  std::cout << \"  --json    print the tree as JSON\" << std::endl;" << std::endl;
    file << "  std::cout << \"  --str     print the tree as a string (default)\" << std::endl;" << std::endl;
    file << "  std::cout << \"  LANGUAGE  the language to parse, one of:\" << std::endl;" << std::endl;
    for (const auto& it : languages) {
        file << "  std::cout << \"            " << it.id << " (" << it.info->name << ", ." << it.info->file_ext << ")\" << std::endl;" << std::endl;
    }
    file << "  std::cout << \"  INPUT     the text to parse\" << std::endl;" << std::endl;
    file << "}" << std::endl;
    file << std::endl;

    // a language is named by its id, by its manifest name, or by its extension
    file << "int parse_language(const std::string& name) {" << std::endl;
    for (size_t i = 0; i < languages.size(); i++) {
        const auto& it = languages[i];
        file << "  if (name == \"" << it.id << "\" || name == \"" << it.info->name << "\" || name == \"" << it.info->file_ext << "\") return " << i << ";" << std::endl;
    }
    file << "  return -1;" << std::endl;
    file << "}" << std::endl;
    file << std::endl;

    for (const auto& it : languages) write_cli_body(file, it);

    file << "int main(int argc, char* argv[]) {" << std::endl;
    file << "  bool json = false;" << std::endl;
    file << "  std::vector<std::string> args;" << std::endl;
    file << std::endl;
    file << "  for (int i = 1; i < argc; i++) {" << std::endl;
    file << "    const std::string arg = argv[i];" << std::endl;
    file << "    if (arg == \"--json\") { json = true; continue; }" << std::endl;
    file << "    if (arg == \"--str\") { json = false; continue; }" << std::endl;
    file << "    if (arg == \"-h\" || arg == \"--help\") { print_usage(); return 0; }" << std::endl;
    file << "    args.push_back(arg);" << std::endl;
    file << "  }" << std::endl;
    file << std::endl;
    file << "  if (args.size() < 2) {" << std::endl;
    file << "    print_usage();" << std::endl;
    file << "    return 2;" << std::endl;
    file << "  }" << std::endl;
    file << std::endl;
    file << "  const int language = parse_language(args[0]);" << std::endl;
    file << "  if (language < 0) {" << std::endl;
    file << "    std::cerr << \"ERROR: Unknown language '\" << args[0] << \"'.\" << std::endl;" << std::endl;
    file << "    print_usage();" << std::endl;
    file << "    return 2;" << std::endl;
    file << "  }" << std::endl;
    file << std::endl;
    file << "  switch (language) {" << std::endl;
    for (size_t i = 0; i < languages.size(); i++) {
        file << "    case " << i << ": return parse_" << languages[i].ns << "(json, args[1]);" << std::endl;
    }
    file << "  }" << std::endl;
    file << std::endl;
    file << "  return 2;" << std::endl;
    file << "}" << std::endl;

    write_file(path, file.str());
}

/*
    Generated CMake
*/

static void write_cmake(const std::string& dir, const std::string& project, const std::vector<BuiltLanguage>& languages, const bool extension) {
    const std::string path = join(dir, "CMakeLists.txt");
    std::cout << " - Writing CMake file at '" << path << "'" << std::endl;

    std::ostringstream file;
    file << "cmake_minimum_required(VERSION 3.22.1)" << std::endl;
    file << "set (CMAKE_CXX_STANDARD 20)" << std::endl;
    file << "set (CMAKE_CXX_STANDARD_REQUIRED ON)" << std::endl;
    file << "set (CMAKE_CXX_FLAGS \"${CMAKE_CXX_FLAGS}\" )" << std::endl;
    file << std::endl;
    file << "set(CMAKE_BUILD_TYPE Release)" << std::endl;
    file << "project (" << project << ")" << std::endl;
    file << std::endl;
    file << "set(SOURCES" << std::endl;
    file << "    src/runtime.cpp" << std::endl;
    for (const auto& it : languages) file << "    src/" << it.id << ".cpp" << std::endl;
    file << ")" << std::endl;
    file << "set(CLI_SOURCES" << std::endl;
    file << "    src/cli.cpp" << std::endl;
    file << ")" << std::endl;
    file << std::endl;

    file << "# Static Lib (include/*.h + lib" << project << ".a)" << std::endl;
    file << std::endl;
    file << "add_library(" << project << " STATIC ${SOURCES})" << std::endl;
    file << std::endl;
    file << "target_include_directories(" << project << std::endl;
    file << "    PUBLIC ${PROJECT_SOURCE_DIR}/include" << std::endl;
    file << ")" << std::endl;
    file << std::endl;
    file << "set_target_properties(" << project << " PROPERTIES" << std::endl;
    file << "    POSITION_INDEPENDENT_CODE ON" << std::endl;
    file << ")" << std::endl;
    file << std::endl;
    file << "# Dynamic Lib (include/*.h + lib" << project << ".so)" << std::endl;
    file << std::endl;
    file << "add_library(" << project << "-shared SHARED ${SOURCES})" << std::endl;
    file << std::endl;
    file << "target_include_directories(" << project << "-shared" << std::endl;
    file << "    PUBLIC ${PROJECT_SOURCE_DIR}/include" << std::endl;
    file << ")" << std::endl;
    file << std::endl;
    file << "set_target_properties(" << project << "-shared PROPERTIES" << std::endl;
    file << "    OUTPUT_NAME " << project << std::endl;
    file << ")" << std::endl;
    file << std::endl;
    file << "# CLI (" << project << "-cli)" << std::endl;
    file << std::endl;
    file << "add_executable(" << project << "-cli ${CLI_SOURCES})" << std::endl;
    file << std::endl;
    file << "target_link_libraries(" << project << "-cli" << std::endl;
    file << "    PUBLIC " << project << std::endl;
    file << ")" << std::endl;
    file << std::endl;

    // one wasm module per language that has an AST
    file << "# WASM (wasm/<language>.wasm + .mjs + .ts)" << std::endl;
    file << std::endl;
    file << "find_program(EMXX em++)" << std::endl;
    file << std::endl;

    std::vector<const BuiltLanguage*> wasm_languages;
    for (const auto& it : languages) {
        if (it.has_semantics()) wasm_languages.push_back(&it);
    }

    file << "set(WASM_OUTPUTS)" << std::endl;
    file << std::endl;

    for (const auto* it : wasm_languages) {
        file << "set(WASM_SOURCES_" << it->ns << std::endl;
        file << "    ${PROJECT_SOURCE_DIR}/src/runtime.cpp" << std::endl;
        file << "    ${PROJECT_SOURCE_DIR}/src/" << it->id << ".cpp" << std::endl;
        file << "    ${PROJECT_SOURCE_DIR}/src/wasm_" << it->id << ".cpp" << std::endl;
        file << ")" << std::endl;
        file << std::endl;
    }

    file << "if(EMXX)" << std::endl;
    for (const auto* it : wasm_languages) {
        file << "add_custom_command(" << std::endl;
        file << "    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".mjs ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".wasm" << std::endl;
        file << "    COMMAND ${EMXX} ${WASM_SOURCES_" << it->ns << "}" << std::endl;
        file << "        -I${PROJECT_SOURCE_DIR}/include" << std::endl;
        file << "        -std=c++20 -O2 --bind" << std::endl;
        file << "        -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH=1" << std::endl;
        file << "        -o ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".mjs" << std::endl;
        file << "    DEPENDS ${WASM_SOURCES_" << it->ns << "} ${PROJECT_SOURCE_DIR}/include/" << it->id << ".h" << std::endl;
        file << "    COMMENT \"Building " << it->id << ".wasm\"" << std::endl;
        file << ")" << std::endl;
        file << std::endl;
        file << "list(APPEND WASM_OUTPUTS ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".mjs ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".wasm)" << std::endl;
        file << std::endl;
    }
    file << "add_custom_target(" << project << "-wasm" << std::endl;
    file << "    DEPENDS ${WASM_OUTPUTS}" << std::endl;
    for (const auto* it : wasm_languages) {
        file << "    COMMAND ${CMAKE_COMMAND} -E copy ${PROJECT_SOURCE_DIR}/" << it->id << ".ts ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".ts" << std::endl;
    }
    file << ")" << std::endl;
    file << "else()" << std::endl;
    file << "add_custom_target(" << project << "-wasm" << std::endl;
    file << "    COMMAND ${CMAKE_COMMAND} -E echo \"[langmaker] em++ not found, install Emscripten to build the wasm modules\"" << std::endl;
    file << "    COMMAND ${CMAKE_COMMAND} -E false" << std::endl;
    file << ")" << std::endl;
    file << "endif()" << std::endl;

    if (extension) {
        file << std::endl;
        file << "# VSCode Extension (vscode/)" << std::endl;
        file << std::endl;
        file << "add_custom_target(" << project << "-vscode" << std::endl;
        file << "    COMMAND ${CMAKE_COMMAND} -E make_directory ${PROJECT_SOURCE_DIR}/vscode/wasm" << std::endl;
        for (const auto* it : wasm_languages) {
            file << "    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".mjs ${PROJECT_SOURCE_DIR}/vscode/wasm/" << std::endl;
            file << "    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_BINARY_DIR}/" << it->id << ".wasm ${PROJECT_SOURCE_DIR}/vscode/wasm/" << std::endl;
        }
        file << "    COMMAND ${CMAKE_COMMAND} -E echo \"[langmaker] VSCode extension built at vscode/\"" << std::endl;
        if (wasm_languages.size() > 0) file << "    DEPENDS ${WASM_OUTPUTS}" << std::endl;
        file << ")" << std::endl;
    }

    write_file(path, file.str());
}

/*
    Generated Build Script
*/

static void write_build_sh(const std::string& dir, const std::string& project, const std::vector<BuiltLanguage>& languages, const bool extension) {
    const std::string path = join(dir, "build.sh");
    std::cout << " - Writing build script at '" << path << "'" << std::endl;

    bool any_wasm = false;
    for (const auto& it : languages) {
        if (it.has_semantics()) any_wasm = true;
    }

    std::ostringstream file;
    file << "set -e" << std::endl;
    file << std::endl;
    file << "TARGET=\"$1\"" << std::endl;
    file << std::endl;
    file << "if [ -z \"$TARGET\" ]; then" << std::endl;
    file << "    echo \"What do you want to build?\"" << std::endl;
    file << "    echo \"  1) Static library    include/*.h + lib" << project << ".a\"" << std::endl;
    file << "    echo \"  2) Dynamic library   include/*.h + lib" << project << ".so\"" << std::endl;
    file << "    echo \"  3) Binary            " << project << "-cli\"" << std::endl;
    if (any_wasm) {
        file << "    echo \"  4) WASM + TypeScript wasm/*.wasm + *.ts\"" << std::endl;
    }
    if (extension) {
        file << "    echo \"  5) VSCode extension  " << project << ".vsix\"" << std::endl;
        file << "    printf \"Choice [1-5]: \"" << std::endl;
    }
    else {
        file << "    printf \"Choice [1-4]: \"" << std::endl;
    }
    file << "    read TARGET || TARGET=\"\"" << std::endl;
    file << "fi" << std::endl;
    file << std::endl;
    file << "case \"$TARGET\" in" << std::endl;
    file << "    1|static)" << std::endl;
    file << "        MAKE_TARGET=" << project << std::endl;
    file << "        ARTIFACTS=\"build/lib" << project << ".a\"" << std::endl;
    file << "        ;;" << std::endl;
    file << "    2|dynamic)" << std::endl;
    file << "        MAKE_TARGET=" << project << "-shared" << std::endl;
    file << "        ARTIFACTS=\"build/lib" << project << ".so\"" << std::endl;
    file << "        ;;" << std::endl;
    file << "    3|binary)" << std::endl;
    file << "        MAKE_TARGET=" << project << "-cli" << std::endl;
    file << "        ARTIFACTS=\"build/" << project << "-cli\"" << std::endl;
    file << "        ;;" << std::endl;
    file << "    4|wasm)" << std::endl;
    file << "        if ! command -v em++ >/dev/null 2>&1; then" << std::endl;
    file << "            echo \"ERROR: em++ not found.\"" << std::endl;
    file << "            echo \" - Install and activate Emscripten to build the wasm modules\"" << std::endl;
    file << "            echo \" - See https://emscripten.org/docs/getting_started/downloads.html\"" << std::endl;
    file << "            exit 1" << std::endl;
    file << "        fi" << std::endl;
    file << "        MAKE_TARGET=" << project << "-wasm" << std::endl;
    std::ostringstream artifacts;
    for (const auto& it : languages) {
        if (!it.has_semantics()) continue;
        artifacts << " build/" << it.id << ".wasm build/" << it.id << ".mjs build/" << it.id << ".ts";
    }
    const std::string listed = artifacts.str();
    file << "        ARTIFACTS=\"" << (listed.size() > 0 ? listed.substr(1) : "") << "\"" << std::endl;
    file << "        ;;" << std::endl;
    if (extension) {
        file << "    5|vscode)" << std::endl;
        file << "        if ! command -v em++ >/dev/null 2>&1; then" << std::endl;
        file << "            echo \"ERROR: em++ not found.\"" << std::endl;
        file << "            echo \" - Install and activate Emscripten to build the " << project << " VSCode extension\"" << std::endl;
        file << "            echo \" - See https://emscripten.org/docs/getting_started/downloads.html\"" << std::endl;
        file << "            exit 1" << std::endl;
        file << "        fi" << std::endl;
        file << "        MAKE_TARGET=" << project << "-vscode" << std::endl;
        file << "        ARTIFACTS=\"build/" << project << ".vsix\"" << std::endl;
        file << "        ;;" << std::endl;
    }
    file << "    *)" << std::endl;
    file << "        echo \"ERROR: invalid choice '$TARGET', expected 1-" << (extension ? 5 : 4) << "\"" << std::endl;
    file << "        exit 1" << std::endl;
    file << "        ;;" << std::endl;
    file << "esac" << std::endl;
    file << std::endl;
    file << "rm -rf build" << std::endl;
    file << "mkdir build" << std::endl;
    file << "cd build" << std::endl;
    file << "cmake .." << std::endl;
    file << "make \"$MAKE_TARGET\"" << std::endl;
    file << "cd .." << std::endl;
    file << std::endl;

    if (extension) {
        file << "if [ \"$MAKE_TARGET\" = \"" << project << "-vscode\" ]; then" << std::endl;
        file << "    STAGE=\"build/vsix\"" << std::endl;
        file << "    VSIX=\"build/" << project << ".vsix\"" << std::endl;
        file << "    rm -rf \"$STAGE\" \"$VSIX\"" << std::endl;
        file << "    mkdir -p \"$STAGE/extension\"" << std::endl;
        file << "    cp -R vscode/. \"$STAGE/extension/\"" << std::endl;
        file << "    rm -f \"$STAGE/extension/extension.vsixmanifest\" \"$STAGE/extension/[Content_Types].xml\"" << std::endl;
        file << "    cp vscode/extension.vsixmanifest vscode/\"[Content_Types].xml\" \"$STAGE/\"" << std::endl;
        file << std::endl;
        file << "    if command -v python3 >/dev/null 2>&1; then" << std::endl;
        file << "        python3 - \"$VSIX\" <<'PY'" << std::endl;
        file << "import os" << std::endl;
        file << "import sys" << std::endl;
        file << "import zipfile" << std::endl;
        file << std::endl;
        file << "with zipfile.ZipFile(sys.argv[1], \"w\", zipfile.ZIP_DEFLATED) as zf:" << std::endl;
        file << "    for name in [\"[Content_Types].xml\", \"extension.vsixmanifest\"]:" << std::endl;
        file << "        zf.write(\"build/vsix/\" + name, name)" << std::endl;
        file << "    for root, dirs, files in os.walk(\"build/vsix/extension\"):" << std::endl;
        file << "        dirs.sort()" << std::endl;
        file << "        for name in sorted(files):" << std::endl;
        file << "            path = os.path.join(root, name)" << std::endl;
        file << "            zf.write(path, os.path.relpath(path, \"build/vsix\").replace(os.sep, \"/\"))" << std::endl;
        file << "PY" << std::endl;
        file << "    elif command -v zip >/dev/null 2>&1; then" << std::endl;
        file << "        (cd \"$STAGE\" && zip -q -X -r \"../../$VSIX\" \"[Content_Types].xml\" extension.vsixmanifest extension)" << std::endl;
        file << "    else" << std::endl;
        file << "        echo \"ERROR: both python3 and zip are missing, cannot package " << project << ".vsix\"" << std::endl;
        file << "        exit 1" << std::endl;
        file << "    fi" << std::endl;
        file << std::endl;
        file << "    rm -rf \"$STAGE\"" << std::endl;
        file << "fi" << std::endl;
        file << std::endl;
    }

    file << "echo \"Built: $ARTIFACTS\"" << std::endl;
    if (extension) {
        file << "if [ \"$MAKE_TARGET\" = \"" << project << "-vscode\" ]; then" << std::endl;
        file << "    echo \" - Install it with: code --install-extension $ARTIFACTS\"" << std::endl;
        file << "    echo \" - Or run it in place with: code --extensionDevelopmentPath=vscode\"" << std::endl;
        file << "fi" << std::endl;
    }

    write_file(path, file.str());
}

/*
    Generated VSCode Extension
*/

static void write_extension(const std::string& dir, const manifest::Schema& schema, const std::vector<BuiltLanguage>& languages, const std::string& readme) {
    std::vector<vscode::Language> entries;
    for (const auto& it : languages) {
        entries.push_back({
            .name = it.id,
            .display = it.info->name,
            .extensions = {"." + it.info->file_ext},
            .parser = it.has_syntax(),
            .ast = it.has_semantics(),
            .style = it.has_style() ? *it.style->schema : lss::Schema{},
            .style_json = it.style_json,
            .grammar = it.grammar
        });
    }

    auto extension = vscode::write_extension(vscode::Extension{
        .name = schema.name,
        .display = schema.name,
        .publisher = schema.author,
        .version = schema.version,
        .readme = readme,
        .languages = entries
    });

    if (extension.code != err::Code::OK) {
        std::cout << "ERROR: Failed generating the VSCode extension." << std::endl;
        std::cout << " - Extension error code:" << err::name(extension.code) << std::endl;
        return;
    }

    for (const auto& it : extension.files) {
        const std::string path = join(join(dir, "vscode"), it.path);
        std::cout << " - Writing VSCode extension file at '" << path << "'" << std::endl;
        write_file(path, it.content);
    }
}

/*
    Main
*/

int main(int argc, char* argv[]) {
    std::string project_dir = ".";
    std::string on_error = "continue";

    for (int i = 1; i < argc; i++) {
        const std::string arg = argv[i];
        if (arg.rfind("--on-error=", 0) == 0) { on_error = arg.substr(11); continue; }
        if (arg.rfind("--", 0) == 0) {
            std::cout << "ERROR: Unknown argument '" << arg << "'." << std::endl;
            print_syntax();
            return -1;
        }
        project_dir = arg;
    }

    if (on_error != "fail" && on_error != "stop" && on_error != "continue") {
        std::cout << "ERROR: Invalid --on-error '" << on_error << "'." << std::endl;
        print_syntax();
        return -1;
    }

    // Manifest

    const std::string manifest_path = join(project_dir, MANIFEST_FILE);
    std::cout << "Reading manifest from '" << manifest_path << "'" << std::endl;

    const std::string manifest_def = read_file(manifest_path);
    if (manifest_def.size() == 0) {
        std::cout << "ERROR: Empty or Not Found manifest file '" << manifest_path << "'." << std::endl;
        print_syntax();
        return 1;
    }

    auto manifest = manifest::build(manifest_def);

    if (manifest.code != err::Code::OK) {
        std::cout << "ERROR: Failed parsing the manifest." << std::endl;
        std::cout << " - Manifest error code:" << err::name(manifest.code) << std::endl;
        print_errors(manifest_path, manifest_def, manifest.errors);
        delete manifest.schema;
        return -1;
    }

    const std::string project = vscode::extension_id(manifest.schema->name);
    // the generated project is a `lang` folder next to the manifest, so the manifest
    // and the notations stay where they are, beside it
    const std::string out_dir = join(project_dir, "lang");
    std::cout << "Building project '" << manifest.schema->name << "' " << manifest.schema->version << " (" << project << ")" << std::endl;

    // Languages

    const auto config = parse_config(on_error);
    std::vector<BuiltLanguage> languages;

    for (const auto& it : manifest.schema->languages) {
        const bool ok = it.has_syntax()
            ? build_language(project_dir, it, config, languages)
            : build_style(project_dir, it, languages);

        if (ok) continue;

        for (const auto& built : languages) {
            if (built.has_syntax()) delete built.syntax->schema;
            if (built.has_semantics()) delete built.semantics->schema;
            if (built.has_style()) delete built.style->schema;
        }
        delete manifest.schema;
        return -1;
    }

    // the CLI and the wasm modules are built for the languages that are parsed
    std::vector<BuiltLanguage> parsed;
    for (const auto& it : languages) {
        if (!it.has_syntax()) continue;
        parsed.push_back(it);
    }

    // Files

    const std::string include_dir = join(out_dir, "include");
    const std::string src_dir = join(out_dir, "src");
    std::filesystem::create_directories(include_dir);
    std::filesystem::create_directories(join(include_dir, "util"));
    std::filesystem::create_directories(join(include_dir, "syntax"));
    std::filesystem::create_directories(join(include_dir, "semantics"));
    std::filesystem::create_directories(src_dir);

    // the shared runtime holds paths as wide as the widest selector of the project
    uint16_t ast_path_terms = 0;
    uint16_t selector_terms = 0;
    for (const auto& it : languages) {
        if (!it.has_semantics()) continue;
        const auto ast_terms = semantics::max_ast_path_terms(*it.semantics->schema);
        if (ast_terms > ast_path_terms) ast_path_terms = ast_terms;
        const auto cst_terms = semantics::max_selector_terms(*it.semantics->schema);
        if (cst_terms > selector_terms) selector_terms = cst_terms;
    }

    std::cout << " - Writing the shared runtime at '" << include_dir << "'" << std::endl;
    bundle_runtime(include_dir + OS_SEP, src_dir + OS_SEP, ast_path_terms, selector_terms);

    for (const auto& it : languages) {
        write_language_files(out_dir, it);
        write_style_files(out_dir, it);
    }

    write_cli(out_dir, project, parsed);
    write_cmake(out_dir, project, parsed, true);

    const std::string readme_path = join(project_dir, "README.md");
    const std::string readme = read_file(readme_path);
    if (readme.size() > 0) std::cout << " - Including '" << readme_path << "' in the extension" << std::endl;

    write_extension(out_dir, *manifest.schema, languages, readme);
    write_build_sh(out_dir, project, parsed, true);

    // Cleanup

    for (const auto& it : languages) {
        if (it.has_syntax()) delete it.syntax->schema;
        if (it.has_semantics()) delete it.semantics->schema;
        if (it.has_style()) delete it.style->schema;
    }
    delete manifest.schema;

    std::cout << "Done: " << languages.size() << " language(s) generated in '" << out_dir << "'" << std::endl;
    return 0;
}
