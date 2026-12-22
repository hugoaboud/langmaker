// langmaker vscode: a VS Code extension for the languages of a manifest.
//
// The manifest is read with the parser of the cfgt notation, so what the cli writes of it is
// what the notation says it is: a language holds a syntax, and may hold a semantics and a
// style. The extension it writes reads each language with the module langmaker compiles of it,
// which is the module the `wasm` command writes, and styles it with the `lss` sheet of it.
//
// What is written, beside the manifest:
//
//     vscode/
//         package.json          what the editor reads of the extension
//         README.md             what it is, and how it is built
//         tsconfig.json         how its sources are compiled
//         .vscodeignore         what is not bundled, which is what the build reads
//         scripts/wasm.js       builds the modules, with Emscripten and CMake
//         src/                  the sources of the extension, and the typings of each language
//         src/impl/             with `--impl`: the sources of each custom feature of the
//                               extension, which `src/boot.ts` boots when it activates
//         syntaxes/             the TextMate grammar of each language, and its configuration
//         style/                the style sheet of each language, as json
//         wasm/                 the project which builds the module of each language, and the
//                               compiler which the live server reads a language with
//
// The `src/` and `wasm/` folders are the sources of what is built: the editor reads `out/` and
// the modules the project writes into `dist/`, and neither source is bundled with the extension.

#include "cli/vscode.h"
#include "cli/wasm.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "cfgt.h"
#include "lss.h"
#include "util/json.h"
#include "vscode/assets/compiler.h"
#include "vscode/assets/extension.h"
#include "vscode/assets/files.h"
#include "vscode/assets/hover.h"
#include "vscode/assets/inspector.h"
#include "vscode/assets/language.h"
#include "vscode/assets/live.h"
#include "vscode/assets/offsets.h"
#include "vscode/assets/style.h"
#include "vscode/assets/webview.h"

namespace langmaker::cli {

    namespace {

        namespace assets = langmaker::vscode::assets;

        // Names

        /** A text with a word of it in capitals, as a name of a language is shown. */
        std::string capitalize(const std::string& text) {
            if (text.empty()) return text;
            std::string out = text;
            out[0] = (char) std::toupper((unsigned char) out[0]);
            return out;
        }

        /** The id a language, and the extension of it, is named by. */
        std::string extension_id(const std::string& name) {
            std::string id = {};
            for (const char it : name) {
                const unsigned char ch = (unsigned char) it;
                if (std::islower(ch) || std::isdigit(ch)) id += (char) ch;
                else if (std::isupper(ch)) id += (char) std::tolower(ch);
                else id += '-';
            }
            if (id.empty()) return "";
            if (!std::islower((unsigned char) id.front()) && !std::isdigit((unsigned char) id.front())) id = "lang-" + id;
            return id;
        }

        /** The id of the live language of the extension: the one of the extension, and `-live`. */
        std::string live_id(const std::string& name) {
            return extension_id(name) + "-live";
        }

        /** The text of a value a gsf read, which is where it was on the file. */
        std::string text_of(const AST::Data& data, const std::string& file) {
            return data.text(file);
        }

        /** A template with what its keys name replaced by what they hold. */
        std::string substitute(const std::string& text, const std::string& key, const std::string& value) {
            const std::string marker = "{{" + key + "}}";

            std::string out = {};
            size_t at = 0;
            while (true) {
                const size_t found = text.find(marker, at);
                if (found == std::string::npos) break;
                out += text.substr(at, found - at) + value;
                at = found + marker.size();
            }
            return out + text.substr(at);
        }

        /** The lines of a text, each with the prefix it is written with inside a list. */
        std::string indented(const std::vector<std::string>& lines, const std::string& prefix) {
            std::string out = {};
            for (size_t at = 0; at < lines.size(); at++) {
                if (at > 0) out += ",\n";
                out += prefix + lines[at];
            }
            return out;
        }

        /**
            The source of the extension as a build of it reads it: a block between `#ifdef LIVE`
            and `#endif` is written only when the live server is part of the extension, and the
            block after `#else` only when it is not. The directives are C++ ones so the asset
            reads as the source it is, and no directive is written: a generated extension which
            holds no live server holds none of its code either.
        */
        std::string preprocess(const std::string& text, const bool live) {
            std::istringstream input(text);
            std::ostringstream output;

            bool active = true;
            bool else_active = true;
            std::string line = {};
            while (std::getline(input, line)) {
                const size_t first = line.find_first_not_of(" \t\r");
                const size_t last = line.find_last_not_of(" \t\r");
                const std::string trimmed = first == std::string::npos ? "" : line.substr(first, last - first + 1);

                if (trimmed == "// #ifdef LIVE") {
                    active = live;
                    else_active = !live;
                    continue;
                }
                if (trimmed == "// #ifndef LIVE") {
                    active = !live;
                    else_active = live;
                    continue;
                }
                if (trimmed == "// #else") {
                    active = else_active;
                    continue;
                }
                if (trimmed == "// #endif") {
                    active = true;
                    else_active = true;
                    continue;
                }

                if (active) output << line << '\n';
            }

            return output.str();
        }

        // The manifest

        /** A style sheet of a language, as the `lss` notation says it. */
        struct Style {

            struct Type {
                std::string name = {};
                std::string color = {};
                std::optional<bool> italic = {};
                std::optional<bool> bold = {};
                std::optional<bool> underline = {};
            };

            struct Assignment {
                std::string selector = {};
                std::string type = {};
                std::vector<std::string> modifiers = {};
            };

            /** The types a node is styled as, and the modifiers of it. */
            std::vector<Type> types = {};
            std::vector<Type> modifiers = {};
            /** The nodes and the references styled by the parser, and the patterns of the text. */
            std::vector<Assignment> semantics = {};
            std::vector<Assignment> regex = {};
        };

        /** A language of the manifest: what it is, and where its notations are. */
        struct Language {
            std::string id = {};
            std::string display = {};
            std::vector<std::string> extensions = {};
            std::string peg = {};
            std::string gsf = {};
            std::string lss = {};
            /** The lspec of the tests of the language, which the live server runs. */
            std::string lspec = {};
            Style style = {};
        };

        /** A project, as its manifest says it. */
        struct Manifest {
            std::string name = {};
            std::string version = {};
            std::string author = {};
            std::string publisher = {};
            /** The folder the manifest is in, which the paths of it are read from. */
            std::string folder = {};
            std::vector<Language> languages = {};
        };

        /**
            The style sheet of a language, or the empty style of one which holds none: a pattern
            of the text of a language is a regex between quotes, or the name of a rule of the
            language, which is the regex the terms of that rule expand into.
        */
        Style style_of(const std::string& text, const syntax::Grammar* syntax, std::vector<std::string>& errors) {
            Style style = {};

            const syntax::res_t read = lss::parse(text);
            if (!read.ok || read.cst == nullptr) {
                for (const auto& one : read.errors) errors.push_back(one.message());
                return style;
            }

            const lss::Grammar* ast = lss::build(*read.cst, text);

            // a declaration is a type, a modifier of a type, or an assignment, which the
            // variant of the ruleset of it says at run time
            for (const auto& one : ast->declarations) {
                // a type is a name, and the color and the style the editor draws it with
                const auto* type_decl = std::get_if<lss::TypeDecl*>(&one);
                const auto* modifier_decl = std::get_if<lss::ModifierDecl*>(&one);
                const bool is_type = type_decl != nullptr && *type_decl != nullptr;
                const bool is_modifier = modifier_decl != nullptr && *modifier_decl != nullptr;
                if (is_type || is_modifier) {
                    // a type and a modifier of it are both a name and the styles of it
                    Style::Type type = {};
                    const auto held = [&](const auto& declaration) {
                        type.name = text_of(declaration.name, text);

                        for (const auto* param : declaration.params) {
                            const std::string key = text_of(param->key, text);
                            const std::string value = text_of(param->value, text);

                            if (key == "color") type.color = value;
                            else if (key == "italic") type.italic = value == "true";
                            else if (key == "bold") type.bold = value == "true";
                            else if (key == "underline") type.underline = value == "true";
                        }
                    };
                    if (is_type) held(**type_decl);
                    else held(**modifier_decl);

                    (is_type ? style.types : style.modifiers).push_back(type);
                    continue;
                }

                // an assignment says what a node, a reference or a text is styled as
                const auto* assign_decl = std::get_if<lss::AssignDecl*>(&one);
                const lss::AssignDecl* declaration = assign_decl == nullptr ? nullptr : *assign_decl;
                if (declaration == nullptr) continue;
                const std::string scope = text_of(declaration->scope, text);

                for (const auto* param : declaration->params) {
                    Style::Assignment assignment = {};
                    assignment.selector = text_of(param->key, text);
                    assignment.type = text_of(param->type, text);

                    // the key of a pattern is quoted, and the pattern of it is what it quotes
                    if (assignment.selector.size() >= 2 && assignment.selector.front() == '"' && assignment.selector.back() == '"') {
                        assignment.selector = assignment.selector.substr(1, assignment.selector.size() - 2);
                    }
                    // a pattern which is not quoted names a rule of the language, which is a
                    // regex of the terms the rule reads, when it is one
                    else if (scope == "regex") {
                        const std::string name = assignment.selector;
                        if (syntax == nullptr) {
                            errors.push_back("the pattern `" + name + "` is no regex: no language is read to expand a rule of it with");
                        }
                        else {
                            const syntax::Regex held = syntax::regex_of(*syntax, name);
                            if (!held.ok) errors.push_back("the pattern `" + name + "` is no regex: " + held.error);
                            else assignment.selector = held.pattern;
                        }
                    }
                    for (const auto& modifier : param->modifiers) assignment.modifiers.push_back(text_of(modifier, text));

                    // a pattern of the text names the type its matches are styled as, and a
                    // selector names the nodes of the parser styled that way
                    (scope == "regex" ? style.regex : style.semantics).push_back(assignment);
                }
            }

            // a node of an ast owns the nodes it holds, so a tree is deleted at its root
            delete ast;
            return style;
        }

        /** The words of a list of extensions, split on the whitespace and the commas of it. */
        std::vector<std::string> extensions_of(const std::string& text) {
            std::vector<std::string> out = {};
            std::string word = {};

            for (const char it : text) {
                if (std::isspace((unsigned char) it) || it == ',') {
                    if (!word.empty()) out.push_back(word);
                    word.clear();
                    continue;
                }
                word += it;
            }
            if (!word.empty()) out.push_back(word);

            for (auto& it : out) {
                if (!it.empty() && it[0] != '.') it = "." + it;
            }
            return out;
        }

        /** A path of a manifest, which is read from the folder the manifest is in. */
        std::string path_of(const std::string& folder, const std::string& path) {
            if (path.empty() || std::filesystem::path(path).is_absolute()) return path;
            return (std::filesystem::path(folder) / path).lexically_normal().string();
        }

        /** The project a manifest describes, as the cfgt notation of it reads it. */
        Manifest manifest_of(const std::string& text, const std::string& folder, std::vector<std::string>& errors) {
            Manifest manifest = {};
            manifest.folder = folder;

            const syntax::res_t read = cfgt::parse(text);
            if (!read.ok || read.cst == nullptr) {
                for (const auto& one : read.errors) errors.push_back(one.message());
                return manifest;
            }

            const cfgt::Config* config = cfgt::build(*read.cst, text);

            for (const auto* entry : config->entries) {
                const std::string key = text_of(entry->key, text);
                const std::string value = text_of(entry->value, text);

                if (key == "name") { manifest.name = value; continue; }
                if (key == "version") { manifest.version = value; continue; }
                if (key == "author") { manifest.author = value; continue; }
                if (key == "publisher") { manifest.publisher = value; continue; }
                if (key != "languages") continue;

                for (const auto* one : entry->children) {
                    Language language = {};
                    language.id = extension_id(text_of(one->key, text));
                    language.display = text_of(one->key, text);

                    for (const auto* field : one->children) {
                        const std::string name = text_of(field->key, text);
                        const std::string held = text_of(field->value, text);

                        if (name == "syntax") language.peg = path_of(folder, held);
                        else if (name == "semantics") language.gsf = path_of(folder, held);
                        else if (name == "style" || name == "styling") language.lss = path_of(folder, held);
                        else if (name == "spec") language.lspec = path_of(folder, held);
                        else if (name == "extensions") language.extensions = extensions_of(held);
                        else if (name == "display") language.display = held;
                    }

                    // a language of a manifest reads a syntax, or holds no parser at all and
                    // is styled by the patterns of the text of it: what no language is, is a
                    // language of neither, and a semantics is read by a syntax alone
                    if (language.peg.empty() && language.lss.empty()) {
                        errors.push_back(language.display + " holds neither a syntax nor a styling: a language of a manifest reads one of them");
                        continue;
                    }
                    if (language.peg.empty() && !language.gsf.empty()) {
                        errors.push_back(language.display + " holds a semantics but no syntax, and no semantics is read without one");
                        continue;
                    }
                    if (language.extensions.empty()) language.extensions.push_back("." + language.id);

                    manifest.languages.push_back(language);
                }
            }

            // a node of an ast owns the nodes it holds, so a tree is deleted at its root
            delete config;

            if (manifest.languages.empty()) errors.push_back("the manifest names no language: a project reads at least one");
            return manifest;
        }

        // The manifest of the extension

        /** The types and the modifiers of every language of the project, once each. */
        std::vector<std::string> names_of(const Manifest& manifest, const bool modifiers) {
            std::vector<std::string> out = {};
            for (const auto& language : manifest.languages) {
                for (const auto& one : (modifiers ? language.style.modifiers : language.style.types)) {
                    if (std::find(out.begin(), out.end(), one.name) == out.end()) out.push_back(one.name);
                }
            }
            return out;
        }

        /** The languages of the extension, as `package.json` declares them. */
        std::string languages_json(const Manifest& manifest) {
            std::vector<std::string> lines = {};
            for (const auto& language : manifest.languages) {
                std::ostringstream ss;
                ss << "{\n";
                ss << "        \"id\": \"" << language.id << "\",\n";
                ss << "        \"aliases\": [\"" << json_escape(language.display) << "\"],\n";
                ss << "        \"extensions\": [";
                for (size_t at = 0; at < language.extensions.size(); at++) {
                    ss << (at > 0 ? ", " : "") << '"' << json_escape(language.extensions[at]) << '"';
                }
                ss << "],\n";
                ss << "        \"configuration\": \"./syntaxes/" << language.id << ".language-configuration.json\"\n";
                ss << "      }";
                lines.push_back(ss.str());
            }
            return indented(lines, "      ");
        }

        /** The grammars of the extension, as `package.json` declares them. */
        std::string grammars_json(const Manifest& manifest) {
            std::vector<std::string> lines = {};
            for (const auto& language : manifest.languages) {
                std::ostringstream ss;
                ss << "{\n";
                ss << "        \"language\": \"" << language.id << "\",\n";
                ss << "        \"scopeName\": \"source." << language.id << "\",\n";
                ss << "        \"path\": \"./syntaxes/" << language.id << ".tmLanguage.json\"\n";
                ss << "      }";
                lines.push_back(ss.str());
            }
            return indented(lines, "      ");
        }

        /** The scope a type of a language is named by, which no other language names it by. */
        std::string scope_of(const std::string& language, const std::string& type) {
            return language + "." + type;
        }

        /** A type, or a modifier, of the tokens of a language, as the extension declares it: a
            name of a sheet is a name of the language it is written for, so no two languages name
            a token alike, and an editor draws a token as the extension draws it. */
        std::string token_json(const std::string& language, const std::string& name, const std::string& noun) {
            const std::string description = name + " " + noun + " of the " + language + " language";
            return "{\"id\": \"" + json_escape(scope_of(language, name)) + "\", \"description\": \"" + json_escape(description) + "\"}";
        }

        /** The types of the tokens which the languages of a manifest declare, and the ones of the
            live language, when the extension holds one, which reads the sheet of any of them. */
        std::string token_types_json(const Manifest& manifest, const bool live) {
            std::vector<std::string> lines = {};
            for (const auto& language : manifest.languages) {
                for (const auto& type : language.style.types) {
                    lines.push_back(token_json(language.id, type.name, "token"));
                }
            }
            if (live) {
                for (const auto& name : names_of(manifest, false)) {
                    lines.push_back(token_json(live_id(manifest.name), name, "token"));
                }
            }
            return indented(lines, "      ");
        }

        /** The modifiers of the tokens which the languages of a manifest declare, and the ones of
            the live language, when the extension holds one. */
        std::string token_modifiers_json(const Manifest& manifest, const bool live) {
            std::vector<std::string> lines = {};
            for (const auto& language : manifest.languages) {
                for (const auto& modifier : language.style.modifiers) {
                    lines.push_back(token_json(language.id, modifier.name, "modifier"));
                }
            }
            if (live) {
                for (const auto& name : names_of(manifest, true)) {
                    lines.push_back(token_json(live_id(manifest.name), name, "modifier"));
                }
            }
            return indented(lines, "      ");
        }

        /**
            The defaults of the editor for the languages of the extension.

            The tokens of a document are the ones of the ast of it, which the editor reads of the
            parser of its language as the document is read, and not the ones of the grammar of its
            text, which it reads of the manifest of the extension once. The colors of a token are
            the ones of the style sheet of its language, which the extension draws on a document
            itself: a color of a sheet is a color of the language it is of, and no color of a theme
            is one of them.
        */
        std::string defaults_json(const Manifest& manifest, const bool live) {
            std::vector<std::string> lines = {};

            // a language which holds an ast is highlighted by the parser of it, and one which
            // does not is drawn by the patterns of its sheet alone
            for (const auto& language : manifest.languages) {
                if (language.gsf.empty()) continue;
                lines.push_back("\"[" + json_escape(language.id) + "]\": { \"editor.semanticHighlighting.enabled\": true }");
            }

            // the live language is highlighted by the style sheet of the language it reads,
            // which is read as it is written, so it holds no grammar of its own
            if (live) {
                lines.push_back("\"[" + json_escape(live_id(manifest.name)) + "]\": { \"editor.semanticHighlighting.enabled\": true }");
            }

            return indented(lines, "      ");
        }

        /** The languages of the extension, as the sources of it read them. */
        std::string config_json(const Manifest& manifest, const bool live) {
            const std::vector<std::string> types = names_of(manifest, false);
            const std::vector<std::string> modifiers = names_of(manifest, true);

            std::vector<std::string> languages = {};
            for (const auto& language : manifest.languages) {
                std::ostringstream ss;
                ss << "{\n";
                ss << "            id: \"" << language.id << "\",\n";
                ss << "            display: \"" << json_escape(language.display) << "\",\n";
                ss << "            extensions: [";
                for (size_t at = 0; at < language.extensions.size(); at++) {
                    ss << (at > 0 ? ", " : "") << '"' << json_escape(language.extensions[at]) << '"';
                }
                ss << "],\n";
                // a language which holds no parser is styled by the text of it alone, so it
                // holds no module, and the extension reads it as a grammar
                if (!language.peg.empty()) ss << "            wasm: \"" << language.id << ".js\",\n";
                ss << "            style: \"style/" << language.id << ".lss.json\",\n";
                ss << "            ast: " << (language.gsf.empty() ? "false" : "true") << "\n";
                ss << "        }";
                languages.push_back(ss.str());
            }

            std::ostringstream ss;
            ss << "{\n";
            ss << "    id: \"" << extension_id(manifest.name) << "\",\n";
            ss << "    name: \"" << json_escape(manifest.name) << "\",\n";
            if (live) ss << "    live: \"" << live_id(manifest.name) << "\",\n";
            ss << "    languages: [\n" << indented(languages, "        ") << "\n    ],\n";
            ss << "    types: [";
            for (size_t at = 0; at < types.size(); at++) ss << (at > 0 ? ", " : "") << '"' << json_escape(types[at]) << '"';
            ss << "],\n";
            ss << "    modifiers: [";
            for (size_t at = 0; at < modifiers.size(); at++) ss << (at > 0 ? ", " : "") << '"' << json_escape(modifiers[at]) << '"';
            ss << "]\n";
            ss << "}";
            return ss.str();
        }

        /** The style sheet of a language, as the sources of the extension read it. */
        std::string style_json(const Style& style) {
            auto types_of = [](const std::vector<Style::Type>& types) {
                std::vector<std::string> lines = {};
                for (const auto& type : types) {
                    std::ostringstream ss;
                    ss << "{\"name\": \"" << json_escape(type.name) << "\", "
                        << "\"color\": " << (type.color.empty() ? "null" : "\"" + json_escape(type.color) + "\"") << ", "
                        << "\"italic\": " << (type.italic.has_value() ? (*type.italic ? "true" : "false") : "null") << ", "
                        << "\"bold\": " << (type.bold.has_value() ? (*type.bold ? "true" : "false") : "null") << ", "
                        << "\"underline\": " << (type.underline.has_value() ? (*type.underline ? "true" : "false") : "null") << "}";
                    lines.push_back(ss.str());
                }
                return indented(lines, "        ");
            };

            auto assignments_of = [](const std::vector<Style::Assignment>& assignments) {
                std::vector<std::string> lines = {};
                for (const auto& assignment : assignments) {
                    std::ostringstream ss;
                    ss << "{\"selector\": \"" << json_escape(assignment.selector) << "\", "
                        << "\"type\": \"" << json_escape(assignment.type) << "\", \"modifiers\": [";
                    for (size_t at = 0; at < assignment.modifiers.size(); at++) {
                        ss << (at > 0 ? ", " : "") << '"' << json_escape(assignment.modifiers[at]) << '"';
                    }
                    ss << "]}";
                    lines.push_back(ss.str());
                }
                return indented(lines, "        ");
            };

            std::ostringstream ss;
            ss << "{\n";
            ss << "    \"types\": [\n" << types_of(style.types) << "\n    ],\n";
            ss << "    \"modifiers\": [\n" << types_of(style.modifiers) << "\n    ],\n";
            ss << "    \"semantics\": [\n" << assignments_of(style.semantics) << "\n    ],\n";
            ss << "    \"regex\": [\n" << assignments_of(style.regex) << "\n    ]\n";
            ss << "}";
            return ss.str();
        }

        // What the cli writes

        /** Writes a file of the extension, making the folder of it as it goes. */
        bool write(const std::string& path, const std::string& text) {
            return save(path, text);
        }

        // The custom features of the extension

        /** A folder of a custom feature of the extension: the name it is written into the
            sources of it as, the name the boot of it is called by, and where it is read from. */
        struct Impl {
            std::string name = {};
            std::string id = {};
            std::string path = {};
        };

        /** Whether a source exports a `boot`, which is what the extension calls of a custom
            feature when it activates: a source which writes an export and the `boot` of it on
            one line is a source which is booted. */
        bool exports_boot(const std::string& text) {
            std::istringstream input(text);
            std::string line = {};
            while (std::getline(input, line)) {
                if (line.find("export") != std::string::npos && line.find("boot") != std::string::npos) return true;
            }
            return false;
        }

        /** The folders a command line named as the custom features of an extension. A feature
            is a folder which holds an `index.ts`, and the `boot` of that file is what the
            extension calls when it activates: a folder which is no such folder is an error,
            and not a feature the extension boots nothing of. */
        bool impls_of(const std::vector<std::string>& folders, std::vector<Impl>& out, std::string& error) {
            for (const auto& folder : folders) {
                const std::filesystem::path path(folder);
                const std::string name = extension_id(path.filename().string());
                if (name.empty()) {
                    error = folder + " names no folder of a custom feature of the extension";
                    return false;
                }
                if (!std::filesystem::is_directory(path)) {
                    error = folder + " is no folder of a custom feature of the extension";
                    return false;
                }

                const std::string index = (path / "index.ts").string();
                const std::string text = load(index);
                if (text.empty()) {
                    error = "cannot read " + index + ": a custom feature of the extension is a folder which holds the index.ts of it";
                    return false;
                }
                if (!exports_boot(text)) {
                    error = index + " exports no boot: a custom feature of the extension is booted by one";
                    return false;
                }

                // a feature is imported by the name of the folder of it, so no two of them are
                // named alike
                for (const auto& one : out) {
                    if (one.name != name) continue;
                    error = folder + " and " + one.path + " are both named " + name + ": a custom feature of the extension is named by the folder of it";
                    return false;
                }

                Impl impl = {};
                impl.name = name;
                impl.id = {};
                for (const char it : name) impl.id += it == '-' ? '_' : it;
                impl.path = folder;
                out.push_back(impl);
            }
            return true;
        }

        /** Writes the sources of a custom feature into the extension: the folder of it as it is
            written, and not the packages a build of it holds, nor the history of it. */
        bool write_impl(const std::filesystem::path& from, const std::filesystem::path& to, std::string& error) {
            std::error_code none = {};

            std::filesystem::create_directories(to, none);
            if (none) {
                error = "cannot write " + to.string();
                return false;
            }

            for (const auto& entry : std::filesystem::directory_iterator(from, none)) {
                if (none) break;

                const std::string name = entry.path().filename().string();
                if (entry.is_directory(none)) {
                    if (name == "node_modules" || name == ".git") continue;
                    if (!write_impl(entry.path(), to / name, error)) return false;
                    continue;
                }
                if (!entry.is_regular_file(none)) continue;

                std::filesystem::copy_file(entry.path(), to / name, std::filesystem::copy_options::overwrite_existing, none);
                if (none) {
                    error = "cannot write " + (to / name).string();
                    return false;
                }
            }
            return true;
        }

        /** `src/boot.ts`, as the extension boots the custom features it was written with: each
            of them is imported by the name of the folder it was read from, and its `boot` is
            called when the extension activates. An extension of no custom feature boots none. */
        std::string boot_ts(const std::vector<Impl>& impls) {
            std::string imports = {};
            std::string boots = {};

            for (const auto& impl : impls) {
                imports += "\nimport * as impl_" + impl.id + " from \"./impl/" + impl.name + "/index\";";
                boots += std::string(boots.empty() ? "" : "\n") + "    impl_" + impl.id + ".boot(api);";
            }
            if (impls.empty()) {
                imports = "\n// this extension holds no custom feature: `-i, --impl <folder>` writes one in";
                boots = "    // a custom feature of the extension registers what it offers of a document here";
            }

            // the imports of the features are read apart from the ones of the extension, and a
            // line is left after them, as it is written between two groups of imports
            imports += "\n";

            std::string out = assets::BOOT_TS;
            out = substitute(out, "IMPORTS", imports);
            out = substitute(out, "BOOTS", boots);
            return out;
        }

        /** The features the README of the extension says it has, as the languages of it allow. */
        std::string features_of(const Manifest& manifest, const bool live) {
            bool ast = false;
            bool style = false;
            bool regex = false;
            bool tests = false;
            for (const auto& language : manifest.languages) {
                if (!language.gsf.empty()) ast = true;
                if (!language.style.semantics.empty()) style = true;
                if (!language.style.regex.empty()) regex = true;
                if (!language.lspec.empty()) tests = true;
            }

            std::string out = "- The syntax of a document is read by the parser of its language, written as a\n"
                              "  wasm module, so a document is read exactly as the language says it is.\n";
            if (ast) out += "- What a language could not read of a document is marked in the editor, node by node,\n"
                             "  and what it could read is drawn as it is written, so a document which is being\n"
                             "  written is styled around the part of it which is not read yet.\n";
            if (ast) out += "- A reference of a document goes to the declaration it names, as the semantics of the\n"
                             "  language resolved it.\n";
            if (style || regex) out += "- A document is colored in the colors of the style sheet of its language, which the\n"
                                      "  extension draws on the document, whatever the theme of the editor is.\n";
            if (style) out += "- The nodes of a document are highlighted by the semantics of the language, as its\n"
                              "  style sheet assigns them, and a name goes to what it names.\n";
            out += "- The trees of a document are shown by the inspector of the extension, node by node.\n";
            out += "- A token of a document says what node of the ast it is of, what it holds, and what a\n"
                   "  reference of it names.\n";
            if (live) {
                out += "- A language which is being written is read by the live server of the extension, which\n"
                       "  compiles it as it is written, so the editor says what the language says of a document.\n";
                out += "- The inspector shows the tree a language of the workspace reads as it does a generated\n"
                       "  one.\n";
                if (tests) out += "- The tests of the spec of a language are run by the live server as the language is\n"
                                  "  written, and each of them says whether it read what it expects.\n";
            }
            out += "- The output channel of the extension says what it loaded, what it drew, and what it\n"
                   "  could not read, and is shown by the `Show Output` command of it.\n";
            return out;
        }

        /** The languages of a manifest, as the README of the extension lists them. */
        std::string readme_languages(const Manifest& manifest) {
            std::string out = {};
            for (const auto& language : manifest.languages) {
                out += "| `" + language.display + "` | `" + language.id + "` |";
                for (size_t at = 0; at < language.extensions.size(); at++) {
                    out += (at > 0 ? ", " : "") + std::string("`") + language.extensions[at] + "`";
                }
                out += " | ";
                if (language.peg.empty()) out += "None";
                else out += language.gsf.empty() ? "Syntax" : "Syntax + Semantics";
                out += " |\n";
            }
            return out;
        }

        /** The extension of a manifest, written where it is asked for. */
        int write_extension(const Manifest& manifest, const std::string& folder, const bool live, const std::vector<std::string>& impl_dirs) {
            std::vector<Language> languages = manifest.languages;

            // the spec of a language is where the tests of it are written: the live server of
            // the extension reads it as it is written, and a spec which is not one is no spec
            for (const auto& language : languages) {
                if (language.lspec.empty()) continue;
                if (!std::filesystem::exists(language.lspec)) return fail("cannot read " + language.lspec);
            }

            // the custom features of the extension are read before anything is written: a
            // folder which is no feature of one writes no extension at all
            std::vector<Impl> impls = {};
            {
                std::string error = {};
                if (!impls_of(impl_dirs, impls, error)) return fail(error);
            }

            // what each language is read by: the tables of a language are what a pattern of a
            // rule of it is expanded with, and what the module of it is written of
            std::vector<Read> reads = std::vector<Read>(languages.size());
            for (size_t at = 0; at < languages.size(); at++) {
                const Language& language = languages[at];
                if (language.peg.empty()) continue;

                reads[at] = read_language(language.peg, language.gsf);
                if (!reads[at].ok()) return fail(reads[at].error, reads[at].errors);
            }

            // the style sheet of each language, as the notation of it says it
            for (size_t at = 0; at < languages.size(); at++) {
                auto& language = languages[at];
                if (language.lss.empty()) continue;
                if (!std::filesystem::exists(language.lss)) return fail("cannot read " + language.lss);

                // a style sheet with nothing in it styles nothing, which is a choice
                const std::string text = load(language.lss);
                if (text.empty()) continue;

                const syntax::Grammar* tables = reads[at].syntax == nullptr ? nullptr : &reads[at].syntax->grammar;

                std::vector<std::string> errors = {};
                language.style = style_of(text, tables, errors);
                if (!errors.empty()) return fail(language.lss + " is not a style sheet a language is styled with", errors);
            }

            Manifest held = manifest;
            held.languages = languages;

            const std::string id = extension_id(held.name);
            const std::string display = held.name.empty() ? "Languages" : held.name;
            const std::string version = held.version.empty() ? "0.0.1" : held.version;
            const std::string publisher = !held.publisher.empty() ? held.publisher : (!held.author.empty() ? held.author : id);

            // what the editor reads of the extension
            std::string marker = {};
            for (const auto& language : held.languages) {
                // a language of a grammar alone activates nothing: its text is colored by
                // the editor, and the extension holds no parser for it
                if (language.peg.empty()) continue;
                marker += (marker.empty() ? "" : ",\n") + std::string("    \"onLanguage:") + language.id + "\"";
            }

            // the inspector is opened by a command of its own, which activates the extension as
            // well, and so is the live server, when the extension holds one
            if (live) marker += (marker.empty() ? "" : ",\n") + std::string("    \"onCommand:") + id + ".live\"";
            marker += (marker.empty() ? "" : ",\n") + std::string("    \"onCommand:") + id + ".inspect\"";

            // the inspector shows trees, so it is offered for the languages which read one,
            // and for the live language, which reads the documents of the workspace
            std::string when = "editorLangId =~ /^(";
            bool first_when = true;
            for (const auto& language : held.languages) {
                if (language.peg.empty()) continue;
                when += (first_when ? "" : "|") + language.id;
                first_when = false;
            }
            if (live) when += (first_when ? "" : "|") + live_id(held.name);
            when += ")$/";

            const std::string live_language = live
                ? "      {\n        \"id\": \"" + live_id(held.name) + "\",\n        \"aliases\": [\"" + json_escape(display) + " Live\"]\n      },\n"
                : "";
            const std::string live_command = live
                ? "      {\n        \"command\": \"" + id + ".live\",\n        \"title\": \"Live Language Server\",\n        \"category\": \"" + json_escape(display) + "\"\n      },\n"
                : "";
            const std::string live_palette = live
                ? "        {\n          \"command\": \"" + id + ".live\"\n        },\n"
                : "";

            std::string package = assets::PACKAGE_JSON;
            package = substitute(package, "ID", id);
            package = substitute(package, "LIVE", live_id(held.name));
            package = substitute(package, "DISPLAY", json_escape(display));
            package = substitute(package, "VERSION", version);
            package = substitute(package, "PUBLISHER", json_escape(publisher));
            package = substitute(package, "ACTIVATION", marker);
            package = substitute(package, "WHEN", when);
            package = substitute(package, "LIVE_LANGUAGE", live_language);
            package = substitute(package, "LIVE_COMMAND", live_command);
            package = substitute(package, "LIVE_PALETTE", live_palette);
            package = substitute(package, "LANGUAGES", languages_json(held));
            package = substitute(package, "GRAMMARS", grammars_json(held));
            package = substitute(package, "TOKEN_TYPES", token_types_json(held, live));
            package = substitute(package, "TOKEN_MODIFIERS", token_modifiers_json(held, live));
            package = substitute(package, "DEFAULTS", defaults_json(held, live));

            if (!write((std::filesystem::path(folder) / "package.json").string(), package)) return fail("cannot write " + folder + "/package.json");
            if (!write((std::filesystem::path(folder) / "tsconfig.json").string(), assets::TSCONFIG_JSON)) return fail("cannot write " + folder + "/tsconfig.json");
            if (!write((std::filesystem::path(folder) / ".vscodeignore").string(), assets::VSCODE_IGNORE)) return fail("cannot write " + folder + "/.vscodeignore");

            std::string underline = std::string(display.size(), '=');
            std::string readme = assets::README_MD;
            const std::string live_commands = live
                ? "| `" + display + ": Live Language Server` | Run a live Language Server controlled by the meta-grammars on the folder. Useful for developing and debugging languages. |\n"
                : "";
            readme = substitute(readme, "DISPLAY", display);
            readme = substitute(readme, "UNDERLINE", underline);
            readme = substitute(readme, "FEATURES", features_of(held, live));
            readme = substitute(readme, "LANGUAGES", readme_languages(held));
            readme = substitute(readme, "LIVE_COMMANDS", live_commands);
            if (!write((std::filesystem::path(folder) / "README.md").string(), readme)) return fail("cannot write " + folder + "/README.md");

            // the sources of the extension, which are the same for every language of it: the
            // live server is written only when the extension holds one, and the source which
            // reads it holds no code of it when it does not
            const std::pair<std::string, std::string> sources[] = {
                { preprocess(assets::EXTENSION_TS, live), "extension.ts" },
                { assets::LANGUAGE_TS, "language.ts" },
                { assets::INSPECTOR_TS, "inspector.ts" },
                { assets::HOVER_TS, "hover.ts" },
                { assets::WEBVIEW_TS, "webview.ts" },
                { assets::STYLE_TS, "style.ts" },
                { assets::OFFSETS_TS, "offsets.ts" }
            };
            for (const auto& [source, name] : sources) {
                const std::string path = (std::filesystem::path(folder) / "src" / name).string();
                if (!write(path, source)) return fail("cannot write " + path);
            }
            if (live) {
                const std::string path = (std::filesystem::path(folder) / "src" / "live.ts").string();
                if (!write(path, assets::LIVE_TS)) return fail("cannot write " + path);
            }

            // the custom features of the extension: the sources of each are written into the
            // extension whole, and the boot of it is called by the one of the extension. What
            // an extension written before holds is written again, so a feature no command line
            // names anymore is booted no more, and is not compiled either
            const std::filesystem::path impl_folder = std::filesystem::path(folder) / "src" / "impl";
            {
                std::error_code none = {};
                std::filesystem::remove_all(impl_folder, none);

                for (const auto& impl : impls) {
                    std::string error = {};
                    if (!write_impl(std::filesystem::path(impl.path), impl_folder / impl.name, error)) return fail(error);
                }
            }
            const std::string boot_path = (std::filesystem::path(folder) / "src" / "boot.ts").string();
            if (!write(boot_path, boot_ts(impls))) return fail("cannot write " + boot_path);

            const std::string live_field = live
                ? "    /** The id of the language of the live server, which the documents of a language of the\n        workspace are read as while the server reads it. */\n    live: string;\n"
                : "";
            std::string config = substitute(assets::CONFIG_TS, "LIVE_FIELD", live_field);
            config = substitute(config, "CONFIG", config_json(held, live));
            if (!write((std::filesystem::path(folder) / "src" / "config.ts").string(), config)) return fail("cannot write " + folder + "/src/config.ts");

            // the build of the modules, which is a project of one file for each of them
            std::string sources_of_wasm = {};
            for (const auto& language : held.languages) {
                if (language.peg.empty()) continue;
                sources_of_wasm += (sources_of_wasm.empty() ? "" : "\n") + std::string("    ") + language.id;
            }
            const std::string compiler = live
                ? "# The compiler of the live server: it reads a language out of the notations of it at run time,\n"
                  "# so a language which is being written is read by the editor without a module of it being\n"
                  "# built. It says what it compiled, and reads a document with what it compiled last, and it\n"
                  "# reads the style sheet of a language and the spec of its tests as well, so the editor styles\n"
                  "# a document of a language as it is written and runs the tests of it.\n"
                  "add_executable(compiler live/compiler.wasm.cpp)\n"
                  "\n"
                  "# the core of langmaker, and the parsers of the notations a language is written in, are the\n"
                  "# ones of the build of the cli this extension was written by\n"
                  "target_include_directories(compiler PRIVATE \"${CMAKE_CURRENT_SOURCE_DIR}/live\")\n"
                  "\n"
                  "target_link_options(compiler PRIVATE\n"
                  "    \"-sMODULARIZE=1\"\n"
                  "    \"-sEXPORT_NAME=create_compiler\"\n"
                  "    \"-sALLOW_MEMORY_GROWTH=1\"\n"
                  "    \"-sENVIRONMENT=web,node\"\n"
                  "    \"-sEXPORTED_FUNCTIONS=['_langmaker_syntax','_langmaker_semantics','_langmaker_lss','_langmaker_alloc','_langmaker_compile','_langmaker_style','_langmaker_parse','_langmaker_cst','_langmaker_spec','_langmaker_free','_malloc','_free']\"\n"
                  "    \"-sEXPORTED_RUNTIME_METHODS=['UTF8ToString','stringToUTF8','lengthBytesUTF8']\"\n"
                  ")\n"
                  "\n"
                  "set_target_properties(compiler PROPERTIES\n"
                  "    OUTPUT_NAME compiler\n"
                  "    SUFFIX \".js\"\n"
                  "    RUNTIME_OUTPUT_DIRECTORY \"${EXTENSION}/dist\"\n"
                  ")\n"
                : "# The extension holds no live server, so no compiler of one is built.\n";

            std::string cmake = substitute(assets::WASM_CMAKE, "LANGUAGES", sources_of_wasm);
            cmake = substitute(cmake, "COMPILER", compiler);
            if (!write((std::filesystem::path(folder) / "wasm" / "CMakeLists.txt").string(), cmake)) return fail("cannot write " + folder + "/wasm/CMakeLists.txt");
            if (!write((std::filesystem::path(folder) / "scripts" / "wasm.js").string(), assets::WASM_SCRIPT_JS)) return fail("cannot write " + folder + "/scripts/wasm.js");

            // the compiler of the live server, and the notations a language of the workspace
            // is read with: a language is compiled as it is written, so it is read as it is
            // the compiler reads the core and the notations of it from a folder of its own, so
            // that a language of the project named after a notation does not shadow them
            if (live) {
                const std::filesystem::path wasm = std::filesystem::path(folder) / "wasm" / "live";

                const std::string core_path = (wasm / "langmaker.h").string();
                if (!write(core_path, LANGMAKER_HEADER)) return fail("cannot write " + core_path);

                const std::pair<const char* const, const char*> notations[] = {
                    { LANGMAKER_PEG_PARSER, "peg.h" },
                    { LANGMAKER_GSF_PARSER, "gsf.h" },
                    { LANGMAKER_LSPEC_PARSER, "lspec.h" },
                    { LANGMAKER_LSS_PARSER, "lss.h" }
                };
                for (const auto& [path, name] : notations) {
                    const std::string text = load(path);
                    if (text.empty()) {
                        return fail(std::string("cannot read ") + path + ", which is the parser the live server of the extension reads a language with");
                    }

                    const std::string held = (wasm / name).string();
                    if (!write(held, text)) return fail("cannot write " + held);
                }

                const std::string compiler_path = (wasm / "compiler.wasm.cpp").string();
                if (!write(compiler_path, assets::COMPILER_WASM_CPP)) return fail("cannot write " + compiler_path);
            }

            // what each language is read by, and what it is styled with
            for (size_t at = 0; at < held.languages.size(); at++) {
                const Language& language = held.languages[at];

                // the style of a language is written of every language, and the parser of it
                // only of the ones which read one
                if (!language.peg.empty()) {
                    const Read& read = reads[at];

                    const bool ast = read.semantics != nullptr;
                    const semantics::Grammar& grammar = ast ? read.semantics->grammar : semantics::Grammar();
                    const std::string root = ast && grammar.root != nullptr ? grammar.root->name : "";
                    if (ast && root.empty()) return fail(language.gsf + " names no root rule, so no module of it is written");

                    // the header of the language and the module which reads it, as `wasm` writes them
                    const bundler::res_t parser = ast
                        ? bundler::bundle(language.id, *read.syntax, *read.semantics, true)
                        : bundler::bundle(language.id, *read.syntax, true);
                    if (!parser.ok) return fail("the parser of " + language.id + " was not written", parser.errors);

                    const std::string header_path = (std::filesystem::path(folder) / "wasm" / (language.id + ".h")).string();
                    if (!write(header_path, parser.parser)) return fail("cannot write " + header_path);

                    const std::string module_path = (std::filesystem::path(folder) / "wasm" / (language.id + ".wasm.cpp")).string();
                    if (!write(module_path, module_of(language.id, parser.parser, root, ast, false))) return fail("cannot write " + module_path);

                    const std::string typings_path = (std::filesystem::path(folder) / "src" / (language.id + ".ts")).string();
                    if (!write(typings_path, typings_of(language.id, grammar, root, ast))) return fail("cannot write " + typings_path);

                }

                const std::string style_path = (std::filesystem::path(folder) / "style" / (language.id + ".lss.json")).string();
                if (!write(style_path, style_json(language.style))) return fail("cannot write " + style_path);

                std::string grammar_json_text = assets::GRAMMAR_JSON;
                grammar_json_text = substitute(grammar_json_text, "DISPLAY", json_escape(language.display));
                grammar_json_text = substitute(grammar_json_text, "ID", language.id);

                std::vector<std::string> patterns = {};
                for (const auto& assignment : language.style.regex) {
                    std::ostringstream ss;
                    ss << "{\n            \"match\": \"" << json_escape(assignment.selector) << "\",\n"
                        << "            \"name\": \"" << json_escape(scope_of(language.id, assignment.type)) << "\"\n        }";
                    patterns.push_back(ss.str());
                }
                grammar_json_text = substitute(grammar_json_text, "PATTERNS", indented(patterns, "        "));

                const std::string grammar_path = (std::filesystem::path(folder) / "syntaxes" / (language.id + ".tmLanguage.json")).string();
                if (!write(grammar_path, grammar_json_text)) return fail("cannot write " + grammar_path);

                const std::string configuration_path = (std::filesystem::path(folder) / "syntaxes" / (language.id + ".language-configuration.json")).string();
                if (!write(configuration_path, assets::LANGUAGE_CONFIGURATION)) return fail("cannot write " + configuration_path);
            }

            return 0;
        }
    }

    int run_vscode(const Args& args) {
        if (args.words.size() != 1) {
            return fail("vscode reads the manifest of a project: see `langmaker vscode -h`");
        }

        const std::string manifest_path = args.words[0];
        const std::string text = load(manifest_path);
        if (text.empty()) return fail("cannot read " + manifest_path);

        std::error_code none;
        const std::filesystem::path absolute = std::filesystem::absolute(manifest_path, none);
        const std::string folder = (none ? std::filesystem::path(manifest_path) : absolute).parent_path().string();

        std::vector<std::string> errors = {};
        const Manifest manifest = manifest_of(text, folder, errors);
        if (!errors.empty()) return fail(manifest_path + " is not a manifest a project is read of", errors);

        // the extension is written where it is asked for, in the folder of the manifest by
        // default: the folder of it is the one which holds the peg of every language of it
        const std::string out = args.output.empty()
            ? (std::filesystem::path(folder) / "vscode").string()
            : (names_file(args.output) ? std::filesystem::path(args.output).parent_path().string() : args.output);

        const int code = write_extension(manifest, out, args.live, args.impl);
        if (code != 0) return code;

        std::cout << out << std::endl;
        return 0;
    }
}
