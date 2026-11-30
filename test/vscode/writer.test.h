#pragma once
#include <string>
#include "../lib/test.h"
#include "vscode.h"

static bool vscode_contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

static const vscode::Extension multi_language_extension() {
    return {
        .name = "langmaker",
        .display = "Langmaker",
        .languages = {
            { .name = "ebnf", .extensions = {".ebnf"}, .parser = false, .ast = false, .theme = "{\"ebnf\": true}" },
            { .name = "gsf", .extensions = {".gsf"}, .ast = false, .theme = "{\"gsf\": true}" },
            { .name = "lss", .extensions = {".lss"}, .ast = true, .theme = "{\"lss\": true}" }
        }
    };
}

qb_suite(test_vscode_writer, "vscode > writer", {

    qb_describe("Extension", {

        qb_test("extension id", {
            qb_assert(vscode::extension_id("mylang") == "mylang")
            qb_assert(vscode::extension_id("MyLang") == "mylang")
            qb_assert(vscode::extension_id("my_lang 2") == "my-lang-2")
            qb_assert(vscode::extension_id("_lang") == "lang--lang")
        })

        qb_test("files", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            qb_assert(res.code == vscode::res_t::Code::OK)
            qb_assert(res.files.size() == 5)
            qb_assert(res.files[0].path == "package.json")
            qb_assert(res.files[1].path == "extension.js")
            qb_assert(res.files[2].path == "themes/mylang.json")
            qb_assert(res.files[2].content == "{}")
            qb_assert(res.files[3].path == "extension.vsixmanifest")
            qb_assert(res.files[4].path == "[Content_Types].xml")
        })
    })

    qb_describe("Package", {

        qb_test("manifest", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"name\": \"mylang\""))
            qb_assert(vscode_contains(pkg, "\"displayName\": \"Mylang\""))
            qb_assert(vscode_contains(pkg, "\"main\": \"./extension.js\""))
            qb_assert(vscode_contains(pkg, "\"onLanguage:mylang\""))
        })

        qb_test("language contribution", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"id\": \"mylang\""))
            qb_assert(vscode_contains(pkg, "\"extensions\": [\".mylang\"]"))
        })

        qb_test("grammar and theme contributions", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"scopeName\": \"source.mylang\""))
            qb_assert(vscode_contains(pkg, "\"path\": \"./syntaxes/mylang.tmLanguage.json\""))
            qb_assert(vscode_contains(pkg, "\"path\": \"./themes/mylang.json\""))
        })

        qb_test("semantic token color defaults", {
            auto style = lss::build(
                "#keyword {\n  color: #c678dd\n}\n"
                "@deprecated {\n  strikethrough: true\n}\n"
                "syntax {\n  flag: keyword\n}\n"
                "semantics {\n  Flag: [deprecated]\n}\n"
            );
            qb_assert(style.code == lss::res_t::Code::OK)

            auto res = vscode::write_extension("mylang", *style.schema, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"configurationDefaults\": {"))
            qb_assert(vscode_contains(pkg, "\"editor.semanticTokenColorCustomizations\": {"))
            qb_assert(vscode_contains(pkg, "\"rules\": {"))
            qb_assert(vscode_contains(pkg, "\"keyword\": \"#c678dd\""))
            qb_assert(vscode_contains(pkg, "\"*.deprecated\": {\"strikethrough\": true}"))

            delete style.schema;
        })
    })

    qb_describe("VSIX", {

        qb_test("manifest", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& manifest = res.files[3].content;
            qb_assert(vscode_contains(manifest, "<PackageManifest Version=\"2.0.0\""))
            qb_assert(vscode_contains(manifest, "<Identity Language=\"en-US\" Id=\"mylang\" Version=\"0.0.1\" Publisher=\"mylang\" />"))
            qb_assert(vscode_contains(manifest, "<DisplayName>Mylang</DisplayName>"))
            qb_assert(vscode_contains(manifest, "Microsoft.VisualStudio.Code.Engine\" Value=\"^1.75.0\""))
            qb_assert(vscode_contains(manifest, "<InstallationTarget Id=\"Microsoft.VisualStudio.Code\"/>"))
            qb_assert(vscode_contains(manifest, "Type=\"Microsoft.VisualStudio.Code.Manifest\" Path=\"extension/package.json\""))
        })

        qb_test("content types", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& types = res.files[4].content;
            qb_assert(vscode_contains(types, "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"))
            qb_assert(vscode_contains(types, "Extension=\".js\""))
            qb_assert(vscode_contains(types, "Extension=\".mjs\""))
            qb_assert(vscode_contains(types, "Extension=\".json\""))
            qb_assert(vscode_contains(types, "Extension=\".wasm\""))
            qb_assert(vscode_contains(types, "Extension=\".vsixmanifest\""))
        })
    })

    qb_describe("Parser-less languages", {

        qb_test("configuration", {
            const vscode::Extension extension = {
                .name = "langmaker",
                .languages = {
                    { .name = "ebnf", .extensions = {".ebnf"}, .parser = false, .ast = false },
                    { .name = "lss", .extensions = {".lss"}, .parser = true, .ast = true }
                }
            };
            auto res = vscode::write_extension(extension);
            qb_assert(res.code == vscode::res_t::Code::OK)
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "{\"id\": \"ebnf\", \"parser\": false, \"ast\": false"))
            qb_assert(vscode_contains(code, "{\"id\": \"lss\", \"parser\": true, \"ast\": true"))
            qb_assert(vscode_contains(code, "if (!this.config.parser) {\n            log(this.config.id + \": regex styling only\");"))
            qb_assert(vscode_contains(code, "if (!config.parser) {\n            log(config.id + \": no diagnostics, no hover (regex styling only)\")"))
        })
    })

    qb_describe("Extension script", {

        qb_test("semantic tokens provider", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "const EXTENSION = {\"name\": \"mylang\""))
            qb_assert(vscode_contains(code, "\"wasm\": \"wasm/mylang.mjs\""))
            qb_assert(vscode_contains(code, "\"style\": \"style/mylang.lss.json\""))
            qb_assert(vscode_contains(code, "registerDocumentSemanticTokensProvider"))
            qb_assert(vscode_contains(code, "new vscode.SemanticTokensLegend(language.legend.types, language.legend.modifiers)"))
            qb_assert(vscode_contains(code, "onDidChangeSemanticTokens: language.changed.event"))
            qb_assert(vscode_contains(code, "module.exports = { activate, deactivate };"))
        })

        qb_test("diagnostics", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "vscode.languages.createDiagnosticCollection(config.id)"))
            qb_assert(vscode_contains(code, "new vscode.Diagnostic("))
            qb_assert(vscode_contains(code, "vscode.DiagnosticSeverity.Warning"))
            qb_assert(vscode_contains(code, "this.diagnostics.set(uri, list);"))
        })

        qb_test("hover", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "registerHoverProvider"))
            qb_assert(vscode_contains(code, "new vscode.Hover("))
            qb_assert(vscode_contains(code, "**AST node**: `\" + escape(rule) + \"`"))
            qb_assert(vscode_contains(code, "**CST node**: `\" + escape(kind) + \"`"))
            // the tooltip describes the hovered node only, never its subtree
            qb_assert(!vscode_contains(code, "appendCodeblock"))
            qb_assert(!vscode_contains(code, "toStr()"))
            // it is built once, when the document is parsed, and read from memory
            qb_assert(vscode_contains(code, "tooltip: \"**AST node**: `\" + escape(rule) + \"`\""))
            qb_assert(vscode_contains(code, "new vscode.Hover(new vscode.MarkdownString(best.tooltip), state.offsets.range(best.start, best.end))"))
            qb_assert(vscode_contains(code, "let state = this.states.get(uri);"))
        })

        qb_test("ast cache and debounced diffs", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "registerHoverProvider"))
            qb_assert(vscode_contains(code, "const DEBOUNCE_MS = 250;"))
            qb_assert(vscode_contains(code, "vscode.workspace.onDidChangeTextDocument"))
            qb_assert(vscode_contains(code, "state.offsets.charOf(change.range.start)"))
            qb_assert(vscode_contains(code, "setTimeout(() => {"))
            qb_assert(vscode_contains(code, "this.states.set(uri, state);"))
            qb_assert(vscode_contains(code, "state.dispose();"))
        })

        qb_test("wasm parser and style json", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "url.pathToFileURL(wasm).href"))
            qb_assert(vscode_contains(code, "this.module.parse(text)"))
            qb_assert(vscode_contains(code, "root.nodes()"))
            qb_assert(vscode_contains(code, "root.allErrors()"))
            qb_assert(vscode_contains(code, "this.module.parseCst(text)"))
        })
    })

    qb_describe("Multiple languages", {

        qb_test("files", {
            auto res = vscode::write_extension(multi_language_extension());
            qb_assert(res.code == vscode::res_t::Code::OK)
            qb_assert(res.files.size() == 7)
            qb_assert(res.files[0].path == "package.json")
            qb_assert(res.files[1].path == "extension.js")
            qb_assert(res.files[2].path == "themes/ebnf.json")
            qb_assert(res.files[3].path == "themes/gsf.json")
            qb_assert(res.files[4].path == "themes/lss.json")
            qb_assert(res.files[4].content == "{\"lss\": true}")
            qb_assert(res.files[5].path == "extension.vsixmanifest")
            qb_assert(res.files[6].path == "[Content_Types].xml")
        })

        qb_test("package", {
            auto res = vscode::write_extension(multi_language_extension());
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"displayName\": \"Langmaker\""))
            qb_assert(vscode_contains(pkg, "\"onLanguage:ebnf\""))
            qb_assert(vscode_contains(pkg, "\"onLanguage:gsf\""))
            qb_assert(vscode_contains(pkg, "\"onLanguage:lss\""))
            qb_assert(vscode_contains(pkg, "\"id\": \"ebnf\""))
            qb_assert(vscode_contains(pkg, "\"extensions\": [\".gsf\"]"))
            qb_assert(vscode_contains(pkg, "\"scopeName\": \"source.lss\""))
            qb_assert(vscode_contains(pkg, "\"path\": \"./themes/gsf.json\""))
        })

        qb_test("script configuration", {
            auto res = vscode::write_extension(multi_language_extension());
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "{\"id\": \"ebnf\", \"parser\": false, \"ast\": false"))
            qb_assert(vscode_contains(code, "{\"id\": \"gsf\", \"parser\": true, \"ast\": false"))
            qb_assert(vscode_contains(code, "{\"id\": \"lss\", \"parser\": true, \"ast\": true"))
            qb_assert(vscode_contains(code, "if (config.ast && language.legend.types.length > 0) {"))
        })

        qb_test("manifest", {
            auto res = vscode::write_extension(multi_language_extension());
            const auto& manifest = res.files[5].content;
            qb_assert(vscode_contains(manifest, "Id=\"langmaker\""))
            qb_assert(vscode_contains(manifest, "<Tags>langmaker,ebnf,gsf,lss</Tags>"))
        })

        qb_test("no languages, must fail", {
            auto res = vscode::write_extension(vscode::Extension{ .name = "langmaker" });
            qb_assert(res.code == vscode::res_t::Code::NO_LANGUAGES)
            qb_assert(res.files.size() == 0)
        })
    })
})
