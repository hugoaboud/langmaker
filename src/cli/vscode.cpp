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

        // The manifest

        /** A style sheet of a language, as the `lss` notation says it. */
        struct Style {

            struct Type {
                std::string name = {};
                std::string color = {};
                bool italic = false;
                bool bold = false;
                bool underline = false;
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
                delete read.cst;
                return style;
            }

            const lss::Grammar* ast = lss::build(*read.cst, text);
            delete read.cst;

            for (const auto* one : ast->declarations) {
                const std::string kind = one->kind_str();

                // a type is a name, and the color and the style the editor draws it with
                if (kind == "TypeDecl" || kind == "ModifierDecl") {
                    const auto* declaration = static_cast<const lss::TypeDecl*>(one);
                    Style::Type type = {};
                    type.name = text_of(declaration->name, text);

                    for (const auto* param : declaration->params) {
                        const std::string key = text_of(param->key, text);
                        const std::string value = text_of(param->value, text);

                        if (key == "color") type.color = value;
                        else if (key == "italic") type.italic = value == "true";
                        else if (key == "bold") type.bold = value == "true";
                        else if (key == "underline") type.underline = value == "true";
                    }

                    (kind == "TypeDecl" ? style.types : style.modifiers).push_back(type);
                    continue;
                }

                // an assignment says what a node, a reference or a text is styled as
                const auto* declaration = static_cast<const lss::AssignDecl*>(one);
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

            // a tree of nodes is destroyed at its root, which owns the nodes below it
            ast->destroy();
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
                delete read.cst;
                return manifest;
            }

            const cfgt::Config* config = cfgt::build(*read.cst, text);
            delete read.cst;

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

            // a tree of nodes is destroyed at its root, which owns the nodes below it
            config->destroy();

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

        /** The types of the tokens which an editor holds by itself: a type of a style sheet
            which is one of them is a type the editor colors whether the extension says it or
            not, and a type it does not hold is one the extension says. */
        bool standard_type(const std::string& name) {
            static const char* const held[] = {
                "namespace", "type", "class", "enum", "interface", "struct", "typeParameter",
                "parameter", "variable", "property", "enumMember", "event", "function",
                "method", "macro", "keyword", "modifier", "comment", "string", "number",
                "regexp", "operator", "decorator"
            };
            for (const char* one : held) {
                if (name == one) return true;
            }
            return false;
        }

        /** The type of an editor a type of a style sheet is drawn as, which is the meaning of
            the editor the meaning of the sheet is closest to: a theme colors a type it knows,
            so a type it does not know is drawn as the one it knows. */
        std::string super_of(const std::string& name) {
            if (name == "identifier") return "variable";
            if (name == "regex") return "regexp";
            if (name == "title") return "namespace";
            if (name == "test") return "function";
            if (name == "tag") return "decorator";
            if (name == "code") return "string";
            return "";
        }

        /** The settings of a type, as a rule of the colors of the editor. */
        std::string settings_of(const Style::Type& type, const Style::Type* modifier = nullptr) {
            std::ostringstream ss;
            ss << "{";

            std::string style = {};
            auto add = [&style](const bool held, const char* name) {
                if (!held) return;
                style += (style.empty() ? "" : " ") + std::string(name);
            };
            add(type.italic, "italic");
            add(type.bold, "bold");
            add(type.underline, "underline");
            if (modifier != nullptr) {
                add(modifier->italic, "italic");
                add(modifier->bold, "bold");
                add(modifier->underline, "underline");
            }

            const std::string color = type.color.empty() ? (modifier == nullptr ? "" : modifier->color) : type.color;

            bool first = true;
            if (!color.empty()) {
                ss << "\"foreground\": \"" << json_escape(color) << "\"";
                first = false;
            }
            // a style of no font is the font it would be drawn with anyway
            if (!style.empty()) ss << (first ? "" : ", ") << "\"fontStyle\": \"" << style << "\"";
            ss << "}";
            return ss.str();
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

        /** The types, or the modifiers, of the tokens of the extension, as it declares them: a
            type of a sheet names a meaning of the sheet, which is drawn as the meaning of the
            editor it is of when a theme holds no rule for the meaning of the sheet. */
        std::string tokens_json(const std::vector<std::string>& names, const std::string& noun, const std::string& display, const bool types) {
            std::vector<std::string> lines = {};
            for (const auto& name : names) {
                std::ostringstream ss;
                ss << "{\"id\": \"" << json_escape(name) << "\"";

                const std::string held = types && !standard_type(name) ? super_of(name) : "";
                if (!held.empty()) ss << ", \"superType\": \"" << json_escape(held) << "\"";

                ss << ", \"description\": \"" << json_escape(name) << " " << noun << " of the " << json_escape(display) << " style sheets\"}";
                lines.push_back(ss.str());
            }
            return indented(lines, "      ");
        }

        /** The type a style sheet declares by a name, or nothing when it declares none. */
        const Style::Type* type_of(const Style& style, const std::string& name) {
            for (const auto& one : style.types) {
                if (one.name == name) return &one;
            }
            return nullptr;
        }

        /** The settings of a type, as a rule of the colors of the text of a document. */
        std::string rule_of(const std::string& scope, const std::string& settings) {
            return "{\"scope\": \"" + json_escape(scope) + "\", \"settings\": " + settings + "}";
        }

        /** The name a rule of the colors of a meaning is of, which is the type of a node, and
            the modifiers the style sheet gives it. */
        std::string selector_of(const Style::Assignment& assignment) {
            std::string out = assignment.type;
            for (const auto& modifier : assignment.modifiers) out += "." + modifier;
            return out;
        }

        /** What a modifier adds to the type it is of: the colors of the sheet say a font, and a
            color of the modifier is taken only when the type holds none. */
        Style::Type modifier_of(const Style& style, const Style::Assignment& assignment) {
            Style::Type held = {};
            for (const auto& name : assignment.modifiers) {
                for (const auto& one : style.modifiers) {
                    if (one.name != name) continue;
                    held.bold |= one.bold;
                    held.italic |= one.italic;
                    held.underline |= one.underline;
                    if (held.color.empty()) held.color = one.color;
                }
            }
            return held;
        }

        /**
            The defaults of the editor for the languages of the extension, and the colors of it.

            The colors are the ones of the style sheets, and every type a sheet declares is
            colored, whether a selector of the sheet names it or not: a type is a meaning of a
            document, and the sheet says what a meaning is drawn as. A type is drawn as the text
            of a document says it, which the patterns of the sheet style, and as the tree of it
            says it, which its selectors style: one palette, read of the one sheet.
        */
        std::string defaults_json(const Manifest& manifest) {
            std::ostringstream ss;

            // a language which holds an ast is highlighted by the parser of it, and one which
            // does not is highlighted by the grammar of its text
            for (const auto& language : manifest.languages) {
                if (language.gsf.empty()) continue;
                ss << "      \"[" << json_escape(language.id) << "]\": { \"editor.semanticHighlighting.enabled\": true },\n";
            }

            // the live language is highlighted by the style sheet of the language it reads,
            // which is read as it is written, so it holds no grammar of its own
            ss << "      \"[" << json_escape(live_id(manifest.name)) << "]\": { \"editor.semanticHighlighting.enabled\": true },\n";

            // a type is colored once, however many sheets of the extension declare it, and the
            // text of a document is drawn as the tree of it is
            std::vector<std::string> textmate = {};
            std::vector<std::string> semantic = {};
            std::vector<std::string> named = {};

            auto once = [&named](const std::string& name) {
                if (std::find(named.begin(), named.end(), name) != named.end()) return false;
                named.push_back(name);
                return true;
            };

            // the type of every meaning of every sheet, as the sheet says it is drawn
            for (const auto& language : manifest.languages) {
                for (const auto& type : language.style.types) {
                    // a meaning which a sheet says nothing of is drawn as the editor draws it
                    const std::string settings = settings_of(type);
                    if (settings == "{}") continue;
                    if (!once(type.name)) continue;

                    textmate.push_back(rule_of("langmaker." + type.name, settings));
                    semantic.push_back("\"" + json_escape(type.name) + "\": " + settings);
                }
            }

            // a meaning the sheet gives modifiers to is drawn as the meaning it is of, with what
            // the modifiers say of it
            for (const auto& language : manifest.languages) {
                for (const auto& assignment : language.style.semantics) {
                    if (assignment.modifiers.empty()) continue;

                    const Style::Type* type = type_of(language.style, assignment.type);
                    if (type == nullptr) continue;

                    const std::string selector = selector_of(assignment);
                    if (!once(selector)) continue;

                    const Style::Type held = modifier_of(language.style, assignment);
                    const std::string settings = settings_of(*type, &held);
                    if (settings == "{}") continue;

                    textmate.push_back(rule_of("langmaker." + selector, settings));
                    semantic.push_back("\"" + json_escape(selector) + "\": " + settings);
                }
            }

            ss << "      \"editor.tokenColorCustomizations\": {\n";
            ss << "        \"textMateRules\": [\n" << indented(textmate, "          ") << "\n        ]\n";
            ss << "      },\n";

            ss << "      \"editor.semanticTokenColorCustomizations\": {\n";
            ss << "        \"rules\": {\n" << indented(semantic, "          ") << "\n        }\n";
            ss << "      }";

            return ss.str();
        }

        /** The scope every type of a set of sheets is named by, and every meaning a selector of
            one gives modifiers to, which is a scope for each of them. */
        std::vector<std::string> scopes_of(const std::vector<const Style*>& styles) {
            std::vector<std::string> out = {};
            std::vector<std::string> named = {};

            auto add = [&out, &named](const std::string& name) {
                if (std::find(named.begin(), named.end(), name) != named.end()) return;
                named.push_back(name);

                // the scope of a meaning is the scope the grammars of the extension name it by,
                // which the colors of the sheet color as well
                out.push_back("\"" + json_escape(name) + "\": [\"" + json_escape("langmaker." + name) + "\"]");
            };

            for (const Style* style : styles) {
                for (const auto& type : style->types) add(type.name);
            }
            for (const Style* style : styles) {
                for (const auto& assignment : style->semantics) {
                    if (assignment.modifiers.empty()) continue;
                    add(selector_of(assignment));
                }
            }

            return out;
        }

        /** A language and the scopes of the meanings of it, as the colors of a theme read them. */
        std::string scopes_jsons(const std::string& language, const std::vector<std::string>& scopes) {
            return "{\n        \"language\": \"" + json_escape(language) + "\",\n        \"scopes\": {\n"
                + indented(scopes, "          ") + "\n        }\n      }";
        }

        /**
            The scopes of the tokens of the extension, which the colors of a theme fall back on:
            a meaning of a style sheet is a scope, so a token of the tree of a document is drawn
            as the token of the text of it is drawn, both of them being of the same sheet. A
            language is mapped for the documents of it alone, so that a token of another language
            is drawn as the theme of it says.
        */
        std::string scopes_json(const Manifest& manifest) {
            std::vector<std::string> lines = {};
            std::vector<const Style*> every = {};

            for (const auto& language : manifest.languages) {
                const std::vector<std::string> own = scopes_of({ &language.style });
                if (!own.empty()) lines.push_back(scopes_jsons(language.id, own));

                every.push_back(&language.style);
            }

            // the live language reads a document with the sheet of the language of the workspace
            // which is selected, which is any of them, so it holds the meanings of them all
            const std::vector<std::string> all = scopes_of(every);
            if (!all.empty()) lines.push_back(scopes_jsons(live_id(manifest.name), all));

            return indented(lines, "      ");
        }

        /** The languages of the extension, as the sources of it read them. */
        std::string config_json(const Manifest& manifest) {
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
            ss << "    live: \"" << live_id(manifest.name) << "\",\n";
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
                        << "\"italic\": " << (type.italic ? "true" : "false") << ", "
                        << "\"bold\": " << (type.bold ? "true" : "false") << ", "
                        << "\"underline\": " << (type.underline ? "true" : "false") << "}";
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

        /** The features the README of the extension says it has, as the languages of it allow. */
        std::string features_of(const Manifest& manifest) {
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
            if (ast) out += "- What a language could not read of a document is marked in the editor, node by node.\n";
            if (regex) out += "- The notation of a language is colored by its TextMate grammar.\n";
            if (style) out += "- The nodes of a document are highlighted by the semantics of the language, as its\n"
                              "  style sheet assigns them, and a name goes to what it names.\n";
            out += "- The trees of a document are shown by the inspector of the extension, node by node,\n"
                   "  which shows the tree a language of the workspace reads as it does a generated one.\n";
            out += "- A token of a document says what node of the ast it is of, what it holds, and what a\n"
                   "  reference of it names.\n";
            out += "- A language which is being written is read by the live server of the extension, which\n"
                   "  compiles it as it is written, so the editor says what the language says of a document.\n";
            if (tests) out += "- The tests of the spec of a language are run by the live server as the language is\n"
                              "  written, and each of them says whether it read what it expects.\n";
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
                if (language.peg.empty()) out += "its text only";
                else out += language.gsf.empty() ? "its syntax" : "its syntax and its ast";
                out += " |\n";
            }
            return out;
        }

        /** The extension of a manifest, written where it is asked for. */
        int write_extension(const Manifest& manifest, const std::string& folder) {
            std::vector<Language> languages = manifest.languages;

            // the spec of a language is where the tests of it are written: the live server of
            // the extension reads it as it is written, and a spec which is not one is no spec
            for (const auto& language : languages) {
                if (language.lspec.empty()) continue;
                if (!std::filesystem::exists(language.lspec)) return fail("cannot read " + language.lspec);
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

            // the live server is opened by a command of its own, which activates the
            // extension as well, and so is the inspector, which reads a document the live
            // server reads as it reads one of a language of the extension
            marker += (marker.empty() ? "" : ",\n") + std::string("    \"onCommand:") + id + ".live\"";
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
            when += (first_when ? "" : "|") + live_id(held.name);
            when += ")$/";

            std::string package = assets::PACKAGE_JSON;
            package = substitute(package, "ID", id);
            package = substitute(package, "LIVE", live_id(held.name));
            package = substitute(package, "DISPLAY", json_escape(display));
            package = substitute(package, "VERSION", version);
            package = substitute(package, "PUBLISHER", json_escape(publisher));
            package = substitute(package, "ACTIVATION", marker);
            package = substitute(package, "WHEN", when);
            package = substitute(package, "LANGUAGES", languages_json(held));
            package = substitute(package, "GRAMMARS", grammars_json(held));
            package = substitute(package, "TOKEN_TYPES", tokens_json(names_of(held, false), "token", display, true));
            package = substitute(package, "TOKEN_MODIFIERS", tokens_json(names_of(held, true), "modifier", display, false));
            package = substitute(package, "TOKEN_SCOPES", scopes_json(held));
            package = substitute(package, "DEFAULTS", defaults_json(held));

            if (!write((std::filesystem::path(folder) / "package.json").string(), package)) return fail("cannot write " + folder + "/package.json");
            if (!write((std::filesystem::path(folder) / "tsconfig.json").string(), assets::TSCONFIG_JSON)) return fail("cannot write " + folder + "/tsconfig.json");
            if (!write((std::filesystem::path(folder) / ".vscodeignore").string(), assets::VSCODE_IGNORE)) return fail("cannot write " + folder + "/.vscodeignore");

            std::string underline = std::string(display.size(), '=');
            std::string readme = assets::README_MD;
            readme = substitute(readme, "DISPLAY", display);
            readme = substitute(readme, "UNDERLINE", underline);
            readme = substitute(readme, "FEATURES", features_of(held));
            readme = substitute(readme, "LANGUAGES", readme_languages(held));
            if (!write((std::filesystem::path(folder) / "README.md").string(), readme)) return fail("cannot write " + folder + "/README.md");

            // the sources of the extension, which are the same for every language of it
            const std::pair<const char* const*, std::string> sources[] = {
                { &assets::EXTENSION_TS, "extension.ts" },
                { &assets::LANGUAGE_TS, "language.ts" },
                { &assets::INSPECTOR_TS, "inspector.ts" },
                { &assets::HOVER_TS, "hover.ts" },
                { &assets::WEBVIEW_TS, "webview.ts" },
                { &assets::LIVE_TS, "live.ts" },
                { &assets::STYLE_TS, "style.ts" },
                { &assets::OFFSETS_TS, "offsets.ts" }
            };
            for (const auto& [source, name] : sources) {
                const std::string path = (std::filesystem::path(folder) / "src" / name).string();
                if (!write(path, *source)) return fail("cannot write " + path);
            }

            const std::string config = substitute(assets::CONFIG_TS, "CONFIG", config_json(held));
            if (!write((std::filesystem::path(folder) / "src" / "config.ts").string(), config)) return fail("cannot write " + folder + "/src/config.ts");

            // the build of the modules, which is a project of one file for each of them
            std::string sources_of_wasm = {};
            for (const auto& language : held.languages) {
                if (language.peg.empty()) continue;
                sources_of_wasm += (sources_of_wasm.empty() ? "" : "\n") + std::string("    ") + language.id;
            }
            const std::string cmake = substitute(assets::WASM_CMAKE, "LANGUAGES", sources_of_wasm);
            if (!write((std::filesystem::path(folder) / "wasm" / "CMakeLists.txt").string(), cmake)) return fail("cannot write " + folder + "/wasm/CMakeLists.txt");
            if (!write((std::filesystem::path(folder) / "scripts" / "wasm.js").string(), assets::WASM_SCRIPT_JS)) return fail("cannot write " + folder + "/scripts/wasm.js");

            // the compiler of the live server, and the notations a language of the workspace
            // is read with: a language is compiled as it is written, so it is read as it is
            // the compiler reads the core and the notations of it from a folder of its own, so
            // that a language of the project named after a notation does not shadow them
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
                        << "            \"name\": \"langmaker." << json_escape(assignment.type) << "\"\n        }";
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

        const int code = write_extension(manifest, out);
        if (code != 0) return code;

        std::cout << out << std::endl;
        return 0;
    }
}
