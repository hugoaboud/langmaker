/*
    Generates the VSCode extension of the langmaker meta grammars, driven by the
    manifest of the `schema` project: `schema/.langmaker` names the languages, the
    files they are made of, and the version and author of the extension. The
    sources are written next to this tool, in `tools/vscode`, and
    `tools/vscode/build.sh` compiles their wasm parsers.
*/

#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "bundler.h"
#include "manifest/parser.h"
#include "styling/parser.h"
#include "styling/writer.h"
#include "semantics/parser.h"
#include "semantics/writer.h"
#include "syntax/parser.h"
#include "syntax/writer.h"
#include "vscode.h"
#include "wasm.h"

// the project whose manifest drives the extension
static const std::string PROJECT = "schema";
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
    for (const auto& it : errors) std::cout << " - " << it.message() << std::endl;
}

static void print_warnings(const diag::Errors& warnings) {
    for (const auto& it : warnings) std::cout << " - WARNING: " << it.message() << std::endl;
}

/*
    Build script

    One wasm module per parsed language, over the shared runtime of the project.
*/

static const std::string write_build_script(const std::vector<const manifest::Language*>& languages) {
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

    for (const auto* it : languages) {
        if (!it->has_syntax()) continue;
        ss << "echo \" - Building wasm/" << it->id() << ".mjs\"" << std::endl;
        ss << "\"$EMXX\" src/runtime.cpp src/" << it->id() << ".cpp src/wasm_" << it->id() << ".cpp \\" << std::endl;
        ss << "    -Iinclude \\" << std::endl;
        ss << "    -std=c++20 -O2 --bind \\" << std::endl;
        ss << "    -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH=1 \\" << std::endl;
        ss << "    -o wasm/" << it->id() << ".mjs" << std::endl;
        ss << std::endl;
    }

    ss << "echo \"Built the langmaker extension, run it with: code --extensionDevelopmentPath=$(pwd)\"" << std::endl;
    return ss.str();
}

int main() {
    // Manifest

    const std::string manifest_path = PROJECT + "/.langmaker";
    std::string manifest_def;
    if (!read_file(manifest_path, manifest_def)) return 1;

    auto manifest = manifest::build(manifest_def);
    if (manifest.code != manifest::res_t::Code::OK) {
        std::cout << "ERROR: Failed parsing '" << manifest_path << "'." << std::endl;
        std::cout << " - Manifest error code: " << err::name(manifest.code) << std::endl;
        print_errors(manifest.errors);
        delete manifest.schema;
        return 1;
    }

    std::cout << "Project '" << manifest.schema->name << "' " << manifest.schema->version << std::endl;

    for (const auto& it : {"/include/", "/include/util/", "/include/syntax/", "/include/semantics/", "/src/", "/syntaxes/", "/style/", "/wasm/"}) {
        std::filesystem::create_directories(OUT + it);
    }

    // runtime shared by every language of the extension
    bundle_runtime(OUT + "/include/", OUT + "/src/");

    std::vector<vscode::Language> languages;
    std::vector<const manifest::Language*> parsed;

    for (const auto& it : manifest.schema->languages) {
        const std::string id = it.id();
        std::cout << "Language '" << it.name << "' (" << id << ")" << std::endl;

        const lss::Schema* style = nullptr;
        std::string style_json = "";
        std::string grammar = "";

        // Style: the extension needs it for every language
        if (it.has_style()) {
            std::string style_def;
            if (!read_file(PROJECT + "/" + it.style, style_def)) return 1;

            auto built = lss::build(style_def);
            if (built.code != lss::res_t::Code::OK) {
                std::cout << "ERROR: Failed parsing '" << it.style << "'." << std::endl;
                std::cout << " - LSS error code: " << err::name(built.code) << std::endl;
                print_errors(built.errors);
                delete built.schema;
                delete manifest.schema;
                return 1;
            }
            style = built.schema;
        }

        if (it.has_syntax()) {
            std::string ebnf;
            if (!read_file(PROJECT + "/" + it.syntax, ebnf)) return 1;

            std::cout << " - Generating syntax parser from '" << it.syntax << "'" << std::endl;
            // the extension reports the first error of a document it cannot read
            // as a whole: recovery is what the generated language CLIs are for
            auto syntax = syntax::write_parser(it.ns(), ebnf, {
                .on_error = syntax::writer::Config::OnError::CONTINUE,
                .header_path = id + ".h"
            });
            if (syntax.code != syntax::writer::res_t::Code::OK) {
                std::cout << "ERROR: Failed parsing '" << it.syntax << "'." << std::endl;
                std::cout << " - Parser error code: " << err::name(syntax.code) << std::endl;
                print_errors(syntax.errors);
                delete syntax.schema;
                delete manifest.schema;
                return 1;
            }

            std::optional<semantics::writer::res_t> semantics = std::nullopt;
            if (it.has_semantics()) {
                std::string gsf;
                if (!read_file(PROJECT + "/" + it.semantics, gsf)) return 1;

                std::cout << " - Generating semantics parser from '" << it.semantics << "'" << std::endl;
                semantics.emplace(semantics::write_parser(it.ns() + "_ast", *syntax.schema, gsf, {
                    .on_error = semantics::writer::Config::OnError::CONTINUE,
                    .header_path = id + ".h",
                    .build_function = false
                }));
                if (semantics->code != semantics::writer::res_t::Code::OK) {
                    std::cout << "ERROR: Failed parsing '" << it.semantics << "'." << std::endl;
                    std::cout << " - Parser error code: " << err::name(semantics->code) << std::endl;
                    print_errors(semantics->errors);
                    delete semantics->schema;
                    delete syntax.schema;
                    delete manifest.schema;
                    return 1;
                }
            }

            std::cout << " - Writing " << OUT << "/include/" << id << ".h and " << OUT << "/src/" << id << ".cpp" << std::endl;
            bundle(id, syntax, semantics.has_value() ? &*semantics : nullptr, OUT + "/include/", OUT + "/src/");

            std::cout << " - Writing " << OUT << "/src/wasm_" << id << ".cpp and " << OUT << "/" << id << ".ts" << std::endl;
            const auto module = semantics.has_value()
                ? wasm::write_module(it.ns(), *semantics->schema, {
                    .ast_ns = it.ns() + "_ast",
                    .header_path = id + ".h",
                    .ast_from_cst = true
                })
                : wasm::write_cst_module(it.ns());
            if (module.code != wasm::res_t::Code::OK) {
                std::cout << "ERROR: Failed generating the wasm module of '" << id << "'." << std::endl;
                delete manifest.schema;
                return 1;
            }
            if (!write_file(OUT + "/src/wasm_" + id + ".cpp", module.cpp)) return 1;
            if (!write_file(OUT + "/" + id + ".ts", module.ts)) return 1;

            if (style != nullptr) {
                auto written = lss::write_style(id, *style, *syntax.schema);
                print_warnings(written.warnings);
                if (written.code != lss::writer::res_t::Code::OK) {
                    std::cout << "ERROR: Failed generating the style of '" << id << "'." << std::endl;
                    print_errors(written.errors);
                    if (semantics.has_value()) delete semantics->schema;
                    delete syntax.schema;
                    delete style;
                    delete manifest.schema;
                    return 1;
                }
                style_json = written.json;
                grammar = written.grammar;
            }

            languages.push_back({
                .name = id,
                .display = it.name,
                .extensions = {"." + it.file_ext},
                .parser = true,
                .ast = semantics.has_value(),
                .style = style == nullptr ? lss::Schema{} : *style,
                .style_json = style_json,
                .grammar = grammar
            });
            parsed.push_back(&it);

            if (semantics.has_value()) delete semantics->schema;
            delete syntax.schema;
            delete style;
            continue;
        }

        // a language without a parser is highlighted by the patterns of its style
        if (style != nullptr) {
            auto written = lss::write_regex_style(id, *style);
            print_warnings(written.warnings);
            if (written.code != lss::writer::res_t::Code::OK) {
                std::cout << "ERROR: Failed generating the style of '" << id << "'." << std::endl;
                print_errors(written.errors);
                delete style;
                delete manifest.schema;
                return 1;
            }
            style_json = written.json;
            grammar = written.grammar;

            if (!write_file(OUT + "/syntaxes/" + id + ".tmLanguage.json", grammar)) return 1;
        }

        languages.push_back({
            .name = id,
            .display = it.name,
            .extensions = {"." + it.file_ext},
            .parser = false,
            .ast = false,
            .style = style == nullptr ? lss::Schema{} : *style,
            .style_json = style_json,
            .grammar = grammar
        });

        delete style;
    }

    // Extension

    std::cout << "Extension" << std::endl;

    std::string readme = "";
    read_file("README.md", readme);

    auto extension = vscode::write_extension(vscode::Extension{
        .name = manifest.schema->name,
        .display = manifest.schema->name,
        .publisher = manifest.schema->author,
        .version = manifest.schema->version,
        .readme = readme,
        .languages = languages
    });

    if (extension.code != vscode::res_t::Code::OK) {
        std::cout << "ERROR: Failed generating the extension." << std::endl;
        std::cout << " - Extension error code: " << err::name(extension.code) << std::endl;
        delete manifest.schema;
        return 1;
    }

    for (const auto& it : extension.files) {
        std::cout << " - Writing " << OUT << "/" << it.path << std::endl;
        if (!write_file(OUT + "/" + it.path, it.content)) return 1;
    }

    std::cout << " - Writing " << OUT << "/build.sh" << std::endl;
    if (!write_file(OUT + "/build.sh", write_build_script(parsed))) return 1;

    std::cout << "Run 'sh " << OUT << "/build.sh' to build the wasm parsers." << std::endl;

    delete manifest.schema;
    return 0;
}
