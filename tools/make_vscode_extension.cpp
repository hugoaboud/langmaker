/*
    Generates the VSCode extension of the langmaker meta grammars: EBNF, GSF
    and LSS. The extension sources are written next to this tool, in
    `tools/vscode`, and `tools/vscode/build.sh` compiles their wasm parsers.
*/

#include <filesystem>
#include <fstream>
#include <optional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bundler.h"
#include "styling/parser.h"
#include "styling/writer.h"
#include "semantics/parser.h"
#include "semantics/writer.h"
#include "syntax/parser.h"
#include "syntax/writer.h"
#include "vscode.h"
#include "wasm.h"

static const std::string OUT = "tools/vscode";

static bool read_file(const std::string& path, std::string& out) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "ERROR: Cannot read '" << path << "'." << std::endl;
        return false;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    out = ss.str();
    return true;
}

static bool write_file(const std::string& path, const std::string& content) {
    const std::filesystem::path file_path(path);
    if (file_path.has_parent_path()) std::filesystem::create_directories(file_path.parent_path());

    std::ofstream file(path);
    if (!file.is_open()) {
        std::cout << "ERROR: Cannot write '" << path << "'." << std::endl;
        return false;
    }
    file << content;
    return true;
}

static void print_errors(const diag::Errors& errors) {
    for (const auto& it : errors) std::cout << " - " << it.message << std::endl;
}

struct MetaGrammar {
    const std::string name;
    const std::string display;
    const std::string ebnf = "";
    const std::string gsf = "";
    const std::string style = "";
    const std::vector<std::string> extensions = {};
    /** False for a grammar that is styled by regex only, without a parser. */
    const bool parser = true;
};

static const std::string write_build_script(const std::vector<MetaGrammar>& grammars) {
    std::ostringstream ss;
    ss << "#!/bin/sh" << std::endl;
    ss << "# Builds the wasm parsers of the langmaker extension." << std::endl;
    ss << "#" << std::endl;
    ss << "# Requires Emscripten: em++ must be on the PATH, or EMSDK must point at an" << std::endl;
    ss << "# emsdk installation (see https://emscripten.org/docs/getting_started)." << std::endl;
    ss << std::endl;
    ss << "set -e" << std::endl;
    ss << std::endl;
    ss << "cd \"$(dirname \"$0\")\"" << std::endl;
    ss << std::endl;
    ss << "EMXX=em++" << std::endl;
    ss << "if ! command -v \"$EMXX\" > /dev/null 2>&1; then" << std::endl;
    ss << "    if [ -n \"$EMSDK\" ] && [ -x \"$EMSDK/upstream/emscripten/em++\" ]; then" << std::endl;
    ss << "        EMXX=\"$EMSDK/upstream/emscripten/em++\"" << std::endl;
    ss << "    elif [ -n \"$EMSDK\" ] && [ -f \"$EMSDK/emsdk_env.sh\" ]; then" << std::endl;
    ss << "        . \"$EMSDK/emsdk_env.sh\" > /dev/null 2>&1 || true" << std::endl;
    ss << "    fi" << std::endl;
    ss << "fi" << std::endl;
    ss << "if ! command -v \"$EMXX\" > /dev/null 2>&1 && [ ! -x \"$EMXX\" ]; then" << std::endl;
    ss << "    echo \"ERROR: em++ not found, install Emscripten to build the extension\" >&2" << std::endl;
    ss << "    exit 1" << std::endl;
    ss << "fi" << std::endl;
    ss << std::endl;
    ss << "mkdir -p wasm" << std::endl;
    ss << std::endl;
    for (const auto& it : grammars) {
        if (!it.parser) continue;
        ss << "echo \" - Building wasm/" << it.name << ".mjs\"" << std::endl;
        ss << "\"$EMXX\" src/" << it.name << ".cpp src/" << it.name << "_wasm.cpp \\" << std::endl;
        ss << "    -std=c++20 -O2 --bind \\" << std::endl;
        ss << "    -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH=1 \\" << std::endl;
        ss << "    -o wasm/" << it.name << ".mjs" << std::endl;
        ss << std::endl;
    }
    ss << "echo \"Built the langmaker extension, run it with: code --extensionDevelopmentPath=$(pwd)\"" << std::endl;
    return ss.str();
}

int main() {
    const std::vector<MetaGrammar> grammars = {
        // EBNF is not parsed: the extension styles it with the regexes declared
        // in its style sheet, so there is no syntax, no AST and no wasm module.
        {
            .name = "ebnf",
            .display = "EBNF",
            .style = "schema/style/ebnf.lss",
            .extensions = {".ebnf"},
            .parser = false
        },
        {
            .name = "gsf",
            .display = "GSF",
            .ebnf = "schema/gsf.ebnf",
            .style = "schema/style/gsf.lss",
            .extensions = {".gsf"}
        },
        {
            .name = "lss",
            .display = "LSS",
            .ebnf = "schema/lss.ebnf",
            .gsf = "schema/lss.gsf",
            .style = "schema/style/lss.lss",
            .extensions = {".lss"}
        }
    };

    for (const auto& it : {"/src/", "/syntaxes/", "/style/", "/wasm/"}) {
        std::filesystem::create_directories(OUT + it);
    }

    std::vector<vscode::Language> languages;

    for (const auto& it : grammars) {
        std::cout << "Language '" << it.name << "'" << std::endl;

        if (!it.parser) {
            std::string style_def;
            if (!read_file(it.style, style_def)) return 1;
            auto style = lss::build(style_def);
            if (style.code != lss::res_t::Code::OK) {
                std::cout << "ERROR: Failed parsing '" << it.style << "'." << std::endl;
                std::cout << " - LSS error code: " << +style.code << std::endl;
                print_errors(style.errors);
                return 1;
            }

            std::cout << " - Writing " << OUT << "/syntaxes/" << it.name << ".tmLanguage.json and style" << std::endl;
            auto written = lss::write_regex_style(it.name, *style.schema);
            if (written.code != lss::writer::res_t::Code::OK) {
                std::cout << "ERROR: Failed generating the style of '" << it.name << "'." << std::endl;
                std::cout << " - Style error code: " << +written.code << std::endl;
                print_errors(written.errors);
                delete style.schema;
                return 1;
            }
            print_errors(written.warnings);
            if (!write_file(OUT + "/syntaxes/" + it.name + ".tmLanguage.json", written.grammar)) return 1;
            if (!write_file(OUT + "/style/" + it.name + ".lss.json", written.json)) return 1;

            languages.push_back({
                .name = it.name,
                .display = it.display,
                .extensions = it.extensions,
                .parser = false,
                .ast = false,
                .style = *style.schema,
                .grammar = written.grammar
            });

            delete style.schema;
            continue;
        }

        std::string ebnf;
        if (!read_file(it.ebnf, ebnf)) return 1;

        std::cout << " - Generating " << it.name << " syntax parser from '" << it.ebnf << "'" << std::endl;
        // the extension reports the first error of a document that it cannot read
        // as a whole: recovery is what the generated language CLIs are for
        auto syntax = syntax::write_parser(it.name, ebnf, {
            .on_error = syntax::writer::Config::OnError::STOP,
            .header_path = it.name + ".h"
        });
        if (syntax.code != syntax::writer::res_t::Code::OK) {
            std::cout << "ERROR: Failed parsing '" << it.ebnf << "'." << std::endl;
            std::cout << " - Parser error code: " << +syntax.code << std::endl;
            print_errors(syntax.errors);
            return 1;
        }

        std::optional<semantics::writer::res_t> semantics = std::nullopt;

        if (it.gsf.size() > 0) {
            std::string gsf;
            if (!read_file(it.gsf, gsf)) return 1;
            std::cout << " - Generating " << it.name << " semantics parser from '" << it.gsf << "'" << std::endl;
            semantics.emplace(semantics::write_parser(it.name + "_ast", *syntax.schema, gsf, {
                .on_error = semantics::writer::Config::OnError::STOP,
                .header_path = it.name + ".h",
                .build_function = false
            }));
            if (semantics->code != semantics::writer::res_t::Code::OK) {
                std::cout << "ERROR: Failed parsing '" << it.gsf << "'." << std::endl;
                std::cout << " - Parser error code: " << +semantics->code << std::endl;
                print_errors(semantics->errors);
                return 1;
            }
        }

        std::cout << " - Writing " << OUT << "/src/" << it.name << ".h and .cpp" << std::endl;
        bundle(it.name, syntax, semantics.has_value() ? &*semantics : nullptr, OUT + "/src/", OUT + "/src/");

        std::cout << " - Writing " << OUT << "/src/" << it.name << "_wasm.cpp and .ts" << std::endl;
        const auto module = semantics.has_value()
            ? wasm::write_module(it.name, *semantics->schema, {
                .ast_ns = it.name + "_ast",
                .ast_from_cst = true
            })
            : wasm::write_cst_module(it.name);
        if (module.code != wasm::res_t::Code::OK) {
            std::cout << "ERROR: Failed generating the wasm module of '" << it.name << "'." << std::endl;
            std::cout << " - Module error code: " << +module.code << std::endl;
            return 1;
        }
        if (!write_file(OUT + "/src/" + it.name + "_wasm.cpp", module.cpp)) return 1;
        if (!write_file(OUT + "/src/" + it.name + ".ts", module.ts)) return 1;

        std::string style_def;
        if (!read_file(it.style, style_def)) return 1;
        auto style = semantics.has_value()
            ? lss::build(*syntax.schema, *semantics->schema, style_def)
            : lss::build(style_def);
        if (style.code != lss::res_t::Code::OK) {
            std::cout << "ERROR: Failed parsing '" << it.style << "'." << std::endl;
            std::cout << " - LSS error code: " << +style.code << std::endl;
            print_errors(style.errors);
            return 1;
        }

        std::cout << " - Writing " << OUT << "/syntaxes/" << it.name << ".tmLanguage.json and style" << std::endl;
        auto written = lss::write_style(it.name, *style.schema, *syntax.schema);
        if (written.code != lss::writer::res_t::Code::OK) {
            std::cout << "ERROR: Failed generating the style of '" << it.name << "'." << std::endl;
            std::cout << " - Style error code: " << +written.code << std::endl;
            print_errors(written.errors);
            delete style.schema;
            return 1;
        }
        if (!write_file(OUT + "/syntaxes/" + it.name + ".tmLanguage.json", written.grammar)) return 1;
        if (!write_file(OUT + "/style/" + it.name + ".lss.json", written.json)) return 1;

        languages.push_back({
            .name = it.name,
            .display = it.display,
            .extensions = it.extensions,
            .parser = true,
            .ast = semantics.has_value(),
            .style = *style.schema,
            .grammar = written.grammar
        });

        delete style.schema;
        if (semantics.has_value() && semantics->schema != nullptr) delete semantics->schema;
        delete syntax.schema;
    }

    std::cout << "Extension" << std::endl;
    auto extension = vscode::write_extension(vscode::Extension{
        .name = "langmaker",
        .display = "Langmaker",
        .languages = languages
    });
    if (extension.code != vscode::res_t::Code::OK) {
        std::cout << "ERROR: Failed generating the extension." << std::endl;
        std::cout << " - Extension error code: " << +extension.code << std::endl;
        return 1;
    }

    for (const auto& it : extension.files) {
        std::cout << " - Writing " << OUT << "/" << it.path << std::endl;
        if (!write_file(OUT + "/" + it.path, it.content)) return 1;
    }

    std::cout << " - Writing " << OUT << "/build.sh" << std::endl;
    if (!write_file(OUT + "/build.sh", write_build_script(grammars))) return 1;

    std::cout << "Run 'sh " << OUT << "/build.sh' to build the wasm parsers." << std::endl;
    return 0;
}
