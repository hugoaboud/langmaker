#pragma once
#include <string>
#include "../lib/test.h"
#include "vscode.h"

static bool vscode_contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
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

    qb_describe("Extension script", {

        qb_test("semantic tokens provider", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "const LANG = \"mylang\";"))
            qb_assert(vscode_contains(code, "registerDocumentSemanticTokensProvider"))
            qb_assert(vscode_contains(code, "new vscode.SemanticTokensLegend(legend.types, legend.modifiers)"))
            qb_assert(vscode_contains(code, "module.exports = { activate, deactivate };"))
        })

        qb_test("output channel", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "channel = vscode.window.createOutputChannel(LANG);"))
            qb_assert(vscode_contains(code, "channel.appendLine("))
            qb_assert(vscode_contains(code, "editor.semanticHighlighting.enabled: "))
            qb_assert(vscode_contains(code, "editor.semanticTokenColorCustomizations defaults: "))
            qb_assert(vscode_contains(code, "semantic token types: "))
            qb_assert(vscode_contains(code, "types without a color: "))
            qb_assert(vscode_contains(code, "ERROR while computing the semantic tokens of"))
            qb_assert(vscode_contains(code, "if (channel !== null) channel.dispose();"))
        })

        qb_test("wasm parser and style json", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "path.join(context.extensionPath, \"wasm\", LANG + \".mjs\")"))
            qb_assert(vscode_contains(code, "path.join(context.extensionPath, \"style\", LANG + \".lss.json\")"))
            qb_assert(vscode_contains(code, "this.parser.parse(text)"))
            qb_assert(vscode_contains(code, "ast.nodes()"))
        })
    })
})
