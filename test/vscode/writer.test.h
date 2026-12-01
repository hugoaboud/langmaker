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
            { .name = "ebnf", .extensions = {".ebnf"}, .parser = false, .ast = false, .grammar = "{\"ebnf\": true}" },
            { .name = "gsf", .extensions = {".gsf"}, .ast = false, .grammar = "{\"gsf\": true}" },
            { .name = "lss", .extensions = {".lss"}, .ast = true, .grammar = "{\"lss\": true}" }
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
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.files.size() == 5)
            qb_assert(res.files[0].path == "package.json")
            qb_assert(res.files[1].path == "extension.js")
            qb_assert(res.files[2].path == "syntaxes/mylang.tmLanguage.json")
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

        qb_test("the author is written as the manifest has it", {
            auto res = vscode::write_extension({
                .name = "mylang",
                .display = "Mylang",
                .publisher = "Hugo Aboud",
                .languages = {
                    { .name = "mylang", .extensions = {".mylang"}, .parser = true, .ast = true, .grammar = "{}" }
                }
            });
            qb_assert(res.code == err::Code::OK)
            qb_assert(vscode_contains(res.files[0].content, "\"publisher\": \"Hugo Aboud\""))
            qb_assert(vscode_contains(res.files[3].content, "Publisher=\"Hugo Aboud\""))
        })

        qb_test("grammar contribution", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"scopeName\": \"source.mylang\""))
            qb_assert(vscode_contains(pkg, "\"path\": \"./syntaxes/mylang.tmLanguage.json\""))
        })

        qb_test("no language is styled by a theme", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(!vscode_contains(pkg, "\"themes\""))
            qb_assert(!vscode_contains(pkg, "uiTheme"))

            // the colors are defaults, so the theme of the user keeps its own
            qb_assert(vscode_contains(pkg, "\"editor.semanticTokenColorCustomizations\": {"))
        })

        // a theme can only color a token type it knows: the types of the style
        // sheet are declared, and the highlighting is enabled for the language
        qb_test("semantic token types", {
            auto style = lss::build(
                "#keyword {\n  color: #c678dd\n}\n"
                "@deprecated {\n  strikethrough: true\n}\n"
                "regex {\n  flag: keyword\n}\n"
                "semantics {\n  Flag: [deprecated]\n}\n"
            );
            qb_assert(style.code == err::Code::OK)

            auto res = vscode::write_extension("mylang", *style.schema, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"semanticTokenTypes\": ["))
            qb_assert(vscode_contains(pkg, "\"id\": \"keyword\""))
            qb_assert(vscode_contains(pkg, "\"semanticTokenModifiers\": ["))
            qb_assert(vscode_contains(pkg, "\"id\": \"deprecated\""))
            qb_assert(vscode_contains(pkg, "\"[mylang]\": { \"editor.semanticHighlighting.enabled\": true }"))

            delete style.schema;
        })

        qb_test("semantic token color defaults", {
            auto style = lss::build(
                "#keyword {\n  color: #c678dd\n}\n"
                "@deprecated {\n  strikethrough: true\n}\n"
                "regex {\n  flag: keyword\n}\n"
                "semantics {\n  Flag: [deprecated]\n}\n"
            );
            qb_assert(style.code == err::Code::OK)

            auto res = vscode::write_extension("mylang", *style.schema, "{}");
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"configurationDefaults\": {"))
            // a type of a regex assignment is a textmate scope
            qb_assert(vscode_contains(pkg, "\"editor.tokenColorCustomizations\": {"))
            qb_assert(vscode_contains(pkg, "\"textMateRules\": ["))
            qb_assert(vscode_contains(pkg, "\"scope\": \"keyword\","))
            qb_assert(vscode_contains(pkg, "\"settings\": { \"foreground\": \"#c678dd\" }"))
            // a type or a modifier of a semantics assignment is a token selector
            qb_assert(vscode_contains(pkg, "\"editor.semanticTokenColorCustomizations\": {"))
            qb_assert(vscode_contains(pkg, "\"rules\": {"))
            qb_assert(vscode_contains(pkg, "\"*.deprecated\": {\"strikethrough\": true}"))
            // `keyword` is used by a regex assignment only, so it is not a token
            qb_assert(!vscode_contains(pkg, "\"keyword\": \"#c678dd\""))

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
            qb_assert(res.code == err::Code::OK)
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

        qb_test("semantic tokens from both trees", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            // semantics styles the ast, syntax styles the cst of a language without one
            qb_assert(vscode_contains(code, "const semantics = all.semantics || {};"))
            qb_assert(vscode_contains(code, "start: root.start(),"))
            // a selector walks the props of the ast, by the names the gsf gives them
            qb_assert(vscode_contains(code, "this.collectProps(node.ast, path, 1, props);"))
            qb_assert(vscode_contains(code, "this.collectProps(this.module.propNode(node, i), path, index + 1, out);"))
            // a single term styles the node itself, and `ref<Type>` the refs to it
            qb_assert(vscode_contains(code, "if (path.length === 1) {"))
            qb_assert(vscode_contains(code, "if (node.ref.rule() !== rule) continue;"))
            // the longest selector wins, over cst parents as over ast parents
            qb_assert(vscode_contains(code, "const chain = rule.length > 0 ? path.concat(rule) : path;"))
            // semantic tokens must not overlap, the innermost one wins
            qb_assert(vscode_contains(code, "resolve_overlaps(items)"))
            qb_assert(vscode_contains(code, "|| b.order - a.order"))
        })

        qb_test("a reference goes to the node it resolved to", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "vscode.languages.registerDefinitionProvider("))
            qb_assert(vscode_contains(code, "provideDefinition(document, position)"))
            qb_assert(vscode_contains(code, "language.provideDefinition(document, position)"))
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
            // the tooltip shows the cst and the ast of the hovered node
            qb_assert(vscode_contains(code, "**AST node**: `\" + escape(name) + \"`"))
            qb_assert(vscode_contains(code, "**CST node**: `\" + escape(node.kind) + \"`"))
            qb_assert(vscode_contains(code, "Refers to `\" + escape(ref_of(node)) + \"`"))
            qb_assert(vscode_contains(code, "return prop.length === 0 ? target : target + \"{\" + prop + \":'\" + node.ast.refValue() + \"'}\";"))
            // the cst only speaks when there is no ast
            qb_assert(vscode_contains(code, "else if (node.cst !== undefined && node.cst !== null) {"))
            qb_assert(vscode_contains(code, "CST of `\" + escape(name) + \"`:\\n```\\n"))
            qb_assert(vscode_contains(code, "AST of `\" + escape(name) + \"`:\\n```\\n\" + trim(node.ast.toStr())"))
            // it is built once per node, from the trees kept in memory
            qb_assert(vscode_contains(code, "if (best.tooltip === undefined) best.tooltip = tooltip(state, best);"))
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
            qb_assert(vscode_contains(code, "root.children()"))
            qb_assert(vscode_contains(code, "root.allErrors()"))
            qb_assert(vscode_contains(code, "this.module.parseCst(text)"))
        })
    })

    qb_describe("Multiple languages", {

        qb_test("files", {
            auto res = vscode::write_extension(multi_language_extension());
            qb_assert(res.code == err::Code::OK)
            qb_assert(res.files.size() == 7)
            qb_assert(res.files[0].path == "package.json")
            qb_assert(res.files[1].path == "extension.js")
            qb_assert(res.files[2].path == "syntaxes/ebnf.tmLanguage.json")
            qb_assert(res.files[3].path == "syntaxes/gsf.tmLanguage.json")
            qb_assert(res.files[4].path == "syntaxes/lss.tmLanguage.json")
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
            qb_assert(vscode_contains(pkg, "\"path\": \"./syntaxes/gsf.tmLanguage.json\""))
        })

        qb_test("script configuration", {
            auto res = vscode::write_extension(multi_language_extension());
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "{\"id\": \"ebnf\", \"parser\": false, \"ast\": false"))
            qb_assert(vscode_contains(code, "{\"id\": \"gsf\", \"parser\": true, \"ast\": false"))
            qb_assert(vscode_contains(code, "{\"id\": \"lss\", \"parser\": true, \"ast\": true"))
            qb_assert(vscode_contains(code, "if (language.legend.types.length > 0) {"))
        })

        qb_test("manifest", {
            auto res = vscode::write_extension(multi_language_extension());
            const auto& manifest = res.files[5].content;
            qb_assert(vscode_contains(manifest, "Id=\"langmaker\""))
            qb_assert(vscode_contains(manifest, "<Tags>langmaker,ebnf,gsf,lss</Tags>"))
        })

        qb_test("no languages, must fail", {
            auto res = vscode::write_extension(vscode::Extension{ .name = "langmaker" });
            qb_assert(res.code == err::Code::VSCODE_NO_LANGUAGES)
            qb_assert(res.files.size() == 0)
        })
    })
})
