#pragma once
#include <fstream>
#include <string>
#include "../lib/test.h"
#include "util/command.h"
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

// Runs the `Offsets` class of a generated extension against non-ASCII text: the
// parsers count bytes, the editor counts UTF-16 code units, and a character
// outside the basic plane is two of them.
static const std::string OFFSETS_DRIVER = R"JS(
const fs = require("fs");
const source = fs.readFileSync(process.argv[2], "utf8");
const begin = source.indexOf("class Offsets {");
const end = source.indexOf("\n}", begin) + 2;
if (begin < 0 || end <= begin) {
    console.log("the extension writes no Offsets class");
    process.exit(1);
}

class Position {
    constructor(line, character) { this.line = line; this.character = character; }
}
class Range {
    constructor(start, end) { this.start = start; this.end = end; }
}
const Offsets = new Function("vscode", source.slice(begin, end) + "\nreturn Offsets;")({ Position: Position, Range: Range });

const text = "𝐏𝐓 x\nλ∀a𝐏\n𝐏";
const offsets = new Offsets(text);
const bytes = (s) => Buffer.byteLength(s, "utf8");
let failed = 0;
const eq = (name, got, want) => {
    if (JSON.stringify(got) !== JSON.stringify(want)) {
        console.log("FAIL " + name + ": got " + JSON.stringify(got) + ", want " + JSON.stringify(want));
        failed++;
    }
};

// a token that covers exactly 𝐏 ends two code units in, not inside the pair
eq("end of 𝐏", offsets.toChar(4), 2);
eq("column of the end of 𝐏", offsets.column(4), 2);
eq("byte of the end of 𝐏", offsets.toByte(2), 4);
eq("end of 𝐏𝐓", offsets.toChar(bytes("𝐏𝐓")), 4);

// the characters before a position hold the lines below it
const lambda = bytes("𝐏𝐓 x\n");
eq("line of λ", offsets.line(lambda), 1);
eq("column of λ", offsets.column(lambda), 0);
eq("column of ∀", offsets.column(lambda + bytes("λ")), 1);
eq("column of the 𝐏 after ∀a", offsets.column(lambda + bytes("λ∀a")), 3);
eq("line of the last 𝐏", offsets.line(bytes("𝐏𝐓 x\nλ∀a𝐏\n")), 2);
eq("column of the last 𝐏", offsets.column(bytes("𝐏𝐓 x\nλ∀a𝐏\n")), 0);

// every position an editor can hold is where its character starts
let byte = 0;
for (let i = 0; i < text.length; i++) {
    if (text.charCodeAt(i) >= 0xdc00 && text.charCodeAt(i) <= 0xdfff) continue;
    eq("byte of character " + i, offsets.toByte(offsets.toChar(byte)), byte);
    eq("character of byte " + byte, offsets.toChar(offsets.toByte(i)), i);
    byte += bytes(String.fromCodePoint(text.codePointAt(i)));
}
eq("every byte is accounted for", byte, offsets.bytes);

// and the range of a token never ends inside a character
const token = new Range(offsets.position(0), offsets.position(4));
eq("token start", [token.start.line, token.start.character], [0, 0]);
eq("token end", [token.end.line, token.end.character], [0, 2]);

console.log(failed === 0 ? "ok" : failed + " failed");
process.exit(failed === 0 ? 0 : 1);
)JS";

// Runs the range helpers of a generated extension: what a diagnostic covers, and
// what the editor sets aside as text nothing parsed.
static const std::string RANGES_DRIVER = R"JS(
const fs = require("fs");
const source = fs.readFileSync(process.argv[2], "utf8");

// a top level declaration ends at the first brace of its own, at the line start
function extract(name) {
    const begin = source.indexOf(name);
    const end = source.indexOf("\n}", begin) + 2;
    if (begin < 0 || end <= 1) {
        console.log("the extension writes no " + name);
        process.exit(1);
    }
    return source.slice(begin, end);
}

class Position {
    constructor(line, character) { this.line = line; this.character = character; }
}
class Range {
    constructor(start, end) { this.start = start; this.end = end; }
}
const code = [
    extract("function is_space("),
    extract("class Offsets {"),
    extract("function trimmed("),
    extract("function leaves("),
    extract("function unparsed("),
    extract("function span_of(")
].join("\n") + "\nreturn { Offsets, trimmed, leaves, unparsed, span_of };";
const helpers = new Function("vscode", code)({ Position: Position, Range: Range });

const bytes = (s) => Buffer.byteLength(s, "utf8");
let failed = 0;
const eq = (name, got, want) => {
    if (JSON.stringify(got) !== JSON.stringify(want)) {
        console.log("FAIL " + name + ": got " + JSON.stringify(got) + ", want " + JSON.stringify(want));
        failed++;
    }
};

// a document with a line that did not parse, a reference of its own, and a
// character outside the basic plane
const text = "x : \ny : 𝐏 z\n// hi\n";
const offsets = new helpers.Offsets(text);
const state = { text: text, offsets: offsets };
const at = (needle) => bytes(text.slice(0, text.indexOf(needle)));
const comment = at("//");

// an error about a node covers the text of that node, and nothing after it
eq("the reference only", helpers.span_of(state, { start: at("z"), end: at("z") + 1 }), { start: at("z"), end: at("z") + 1 });
eq("a node that starts on whitespace", helpers.span_of(state, { start: at("y") - 1, end: at("𝐏") + 4 }), { start: at("y"), end: at("𝐏") + 4 });
eq("a node that ends on whitespace", helpers.span_of(state, { start: at("𝐏"), end: at("z") }), { start: at("𝐏"), end: at("𝐏") + 4 });
eq("a node of several lines", helpers.span_of(state, { start: at("y"), end: bytes(text) }), { start: at("y"), end: at("z") + 1 });

// an error about something missing is a position, where the text ends
eq("a missing term", helpers.span_of(state, { start: 4, end: 4 }), { start: 4, end: 4 });
eq("an error with no span at all", helpers.span_of(state, { start: undefined, pos: 4, end: undefined }), { start: 4, end: 4 });
eq("a position past the end", helpers.span_of(state, { start: 1000, end: 1000 }), { start: offsets.bytes, end: offsets.bytes });

// the text a tree does not hold is the text nothing parsed
const nodes = [
    { start: 0, end: 22, depth: 0 },
    { start: 3, end: 5, depth: 1 },
    { start: 3, end: 4, depth: 2 },
    { start: 4, end: 5, depth: 2 },
    { start: 5, end: 22, depth: 1 },
    { start: 5, end: comment, depth: 2 }
];
eq("the nodes that hold no other", helpers.leaves(nodes).map((it) => [it.start, it.end]), [[3, 4], [4, 5], [5, comment]]);
eq("the text nothing read", helpers.unparsed(helpers.leaves(nodes), bytes(text)), [{ start: 0, end: 3 }, { start: comment, end: bytes(text) }]);
eq("nothing read at all", helpers.unparsed([], 5), [{ start: 0, end: 5 }]);
eq("a whole document read", helpers.unparsed([{ start: 0, end: 5 }], 5), []);
eq("a span past the end", helpers.unparsed([{ start: 0, end: 40 }], 12), []);
eq("unordered and overlapping spans", helpers.unparsed([{ start: 6, end: 9 }, { start: 0, end: 4 }, { start: 2, end: 7 }], 12), [{ start: 9, end: 12 }]);

console.log(failed === 0 ? "ok" : failed + " failed");
process.exit(failed === 0 ? 0 : 1);
)JS";

// Runs the tooltip of a generated extension: what an editor shows when a node is
// hovered, built from the node the tree keeps.
static const std::string TOOLTIP_DRIVER = R"JS(
const fs = require("fs");
const source = fs.readFileSync(process.argv[2], "utf8");

// a top level declaration ends at the first brace of its own, at the line start
function extract(name) {
    const begin = source.indexOf(name);
    const end = source.indexOf("\n}", begin) + 2;
    if (begin < 0 || end <= 1) {
        console.log("the extension writes no " + name);
        process.exit(1);
    }
    return source.slice(begin, end);
}

const limit = source.match(/const TOOLTIP_LIMIT = (\d+);/);
if (limit === null) {
    console.log("the extension writes no TOOLTIP_LIMIT");
    process.exit(1);
}

const code = "const TOOLTIP_LIMIT = " + limit[1] + ";\n" + [
    extract("function escape("),
    extract("function ref_of("),
    extract("function trim("),
    extract("function tooltip(")
].join("\n") + "\nreturn { tooltip, limit: TOOLTIP_LIMIT };";
const helpers = new Function(code)();

let failed = 0;
const eq = (name, got, want) => {
    if (got !== want) {
        console.log("FAIL " + name + ": got " + JSON.stringify(got) + ", want " + JSON.stringify(want));
        failed++;
    }
};
const has = (name, haystack, needle) => {
    if (haystack.indexOf(needle) < 0) {
        console.log("FAIL " + name + ": " + JSON.stringify(haystack) + " holds no " + JSON.stringify(needle));
        failed++;
    }
};

// a node of an ast is named by its title, and the text below it is the node
const ast = helpers.tooltip({ kind: "ast", text: "" }, { rule: "Expression", ast: { toStr: () => "Expression{var: x}" } });
eq("the ast tooltip", ast, "**Expression**\n\n```\nExpression{var: x}\n```");

// a node of a cst says which tree it is in the title, and only there
const cst = helpers.tooltip({ kind: "cst", text: "x : y" }, { kind: "RULE", rule: "expression", term: 1, cst: { toStr: () => "expression{...}" } });
eq("the cst tooltip", cst, "**[CST]** `RULE`, rule `expression`, term `1`\n\n```\nexpression{...}\n```");

// a reference says what it points at, between the title and the text
const ref = helpers.tooltip({ kind: "ast", text: "" }, {
    rule: "VariableReference",
    ref: { rule: () => "Variable" },
    ast: { toStr: () => "VariableReference{var: ref<Variable.name>('age')}", refPath: () => "Variable.name", refValue: () => "age" }
});
eq("the reference tooltip", ref, "**VariableReference**\n\nRefers to `Variable{name:'age'}`\n\n```\nVariableReference{var: ref<Variable.name>('age')}\n```");

// the text of a node is cut to one tooltip's worth of it
const long = "x".repeat(helpers.limit + 10);
has("a long node", helpers.tooltip({ kind: "ast", text: "" }, { rule: "Long", ast: { toStr: () => long } }), "```\n" + long.substring(0, helpers.limit) + "...");

console.log(failed === 0 ? "ok" : failed + " failed");
process.exit(failed === 0 ? 0 : 1);
)JS";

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

        // the commands are registered under the id of the extension, and the
        // inspector is offered only for a file of a language it supports
        qb_test("commands", {
            auto res = vscode::write_extension(multi_language_extension());
            const auto& pkg = res.files[0].content;
            qb_assert(vscode_contains(pkg, "\"command\": \"langmaker.inspect\","))
            qb_assert(vscode_contains(pkg, "\"title\": \"Inspect Grammar\","))
            qb_assert(vscode_contains(pkg, "\"command\": \"langmaker.restart\","))
            qb_assert(vscode_contains(pkg, "\"title\": \"Restart Language Support\","))
            qb_assert(vscode_contains(pkg, "\"category\": \"Langmaker\""))
            qb_assert(vscode_contains(pkg, "\"when\": \"editorLangId =~ /^(ebnf|gsf|lss)$/\""))
            qb_assert(vscode_contains(pkg, "\"group\": \"navigation@9\""))
            // the inspector is in the palette and in the editor menu, the restart
            // is anywhere, so it carries no condition
            qb_assert(vscode_contains(pkg, "\"editor/context\": ["))
            qb_assert(vscode_contains(pkg, "\"commandPalette\": ["))
            qb_assert(!vscode_contains(pkg, "\"command\": \"langmaker.restart\",\n          \"when\""))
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
            // the title of a node is its name, and a node of a cst says which tree
            // it is there: the text below it is the node, and needs no caption
            qb_assert(vscode_contains(code, "lines.push(\"**\" + escape(name) + \"**\");"))
            qb_assert(vscode_contains(code, "let title = \"**[CST]** `\" + escape(node.kind) + \"`\";"))
            qb_assert(!vscode_contains(code, "AST node"))
            qb_assert(!vscode_contains(code, "AST of `"))
            qb_assert(!vscode_contains(code, "CST of `"))
            qb_assert(vscode_contains(code, "Refers to `\" + escape(ref_of(node)) + \"`"))
            qb_assert(vscode_contains(code, "return prop.length === 0 ? target : target + \"{\" + prop + \":'\" + node.ast.refValue() + \"'}\";"))
            // the cst only speaks when there is no ast
            qb_assert(vscode_contains(code, "else if (node.cst !== undefined && node.cst !== null) {"))
            qb_assert(vscode_contains(code, "lines.push(\"```\\n\" + trim(node.ast.toStr()) + \"\\n```\");"))
            qb_assert(vscode_contains(code, "lines.push(\"```\\n\" + trim(node.cst.toStr(state.text)) + \"\\n```\");"))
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

        qb_test("commands", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            // the commands are registered under the id of the extension, which is
            // the name `package.json` gives it
            qb_assert(vscode_contains(code, "vscode.commands.registerCommand(EXTENSION.id + \".inspect\", () => inspect())"))
            qb_assert(vscode_contains(code, "vscode.commands.registerCommand(EXTENSION.id + \".restart\", () => restart(context))"))
            // a language is a wasm module and the trees of the documents it parsed,
            // so restarting it loads the modules again and parses what is open
            qb_assert(vscode_contains(code, "function stop() {"))
            qb_assert(vscode_contains(code, "for (const it of registrations) it.dispose();"))
            qb_assert(vscode_contains(code, "await start(context);"))
            qb_assert(vscode_contains(code, "for (const document of vscode.workspace.textDocuments) each(\"open\", document);"))
        })

        qb_test("the inspector opens beside the editor", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "vscode.window.createWebviewPanel(\"langmaker.inspect\", this.title(), vscode.ViewColumn.Beside, {"))
            qb_assert(vscode_contains(code, "enableScripts: true,"))
            qb_assert(vscode_contains(code, "retainContextWhenHidden: true"))
            // one panel at a time, closed by the command that opened it and with the document
            qb_assert(vscode_contains(code, "if (inspector !== null) inspector.close();"))
            qb_assert(vscode_contains(code, "if (inspector !== null && inspector.uri === uri) inspector.close();"))
            // a file of a language the extension does not know has no trees to show
            qb_assert(vscode_contains(code, "if (editor === undefined || language_of(editor.document) === null) {"))
            // the ast is the tree a reader wants first, when the language has one
            qb_assert(vscode_contains(code, "let current = \"ast\";"))
            qb_assert(vscode_contains(code, "current = names.indexOf(previous) >= 0 ? previous : names[0];"))
        })

        qb_test("the inspector follows the document", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            // a new parse is what it shows, so it is posted again after every one
            qb_assert(vscode_contains(code, "refresh_inspector(document);"))
            qb_assert(vscode_contains(code, "postMessage({ type: \"tree\", data: data })"))
            qb_assert(vscode_contains(code, "if (message.type === \"ready\") return this.update(this.document);"))
            // a click on a row goes to the text its node holds
            qb_assert(vscode_contains(code, "if (message.type !== \"reveal\") return;"))
            qb_assert(vscode_contains(code, "api.postMessage({ type: \"reveal\", start: node.start, end: node.end })"))
            qb_assert(vscode_contains(code, "editor.revealRange(state.offsets.range(start, end), vscode.TextEditorRevealType.InCenterIfOutsideViewport);"))
        })

        qb_test("both trees of a document", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            // the cst is the whole of what a language without an ast is parsed into,
            // and an ast language parses it on demand, since only the panel asks
            qb_assert(vscode_contains(code, "owned = this.module.parseCst(state.text);"))
            qb_assert(vscode_contains(code, "if (owned !== null) owned.delete();"))
            qb_assert(vscode_contains(code, "ast = ast_item(state, this.module, state.root, \"\");"))
            qb_assert(vscode_contains(code, "cst: cst,"))
            qb_assert(vscode_contains(code, "function cst_of(node, state) {"))
        })

        // every child of an ast node is held by a prop, so its row says which one
        qb_test("the props name the children", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "function ast_item(state, module, node, prop) {"))
            // a prop that holds a node names it, a prop that holds a text is a leaf
            qb_assert(vscode_contains(code, "if (it.node) labels.push({ name: name, start: it.start, end: it.end });"))
            qb_assert(vscode_contains(code, "else if (it.end > it.start) item.children.push(text_item(state, name, it.start, it.end));"))
            qb_assert(vscode_contains(code, "function text_item(state, prop, start, end) {"))
            // the child keeps the name of the prop it was found in
            qb_assert(vscode_contains(code, "if (labels[j].start !== start || labels[j].end !== end) continue;"))
            qb_assert(vscode_contains(code, "item.children.push(ast_item(state, module, child, name));"))
            // an item of a map or of a list is named by its key or its index
            qb_assert(vscode_contains(code, "const name = prop_name(it.key, it.item);"))
            qb_assert(vscode_contains(code, "function prop_name(key, item) {"))
            qb_assert(vscode_contains(code, "return key + \"[\" + item + \"]\";"))
            // a reference reads by what it names
            qb_assert(vscode_contains(code, "item.sample = node.refValue() + (target === null || target === undefined ? \"\" : \" -> \" + target.rule());"))
        })

        // the row of an ast node carries the prop, and no badge: the rule says what it is
        qb_test("the rows of both trees", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "prop.className = \"prop\";"))
            qb_assert(vscode_contains(code, "if (kind !== \"ast\") {"))
            qb_assert(!vscode_contains(code, ".badge.ast"))
            qb_assert(vscode_contains(code, ".prop::after { content: \":\"; opacity: 0.6; }"))
            // the numbers of the text are those of a cst row: an ast row is read by
            // the names of its props, and a click reveals the text
            qb_assert(vscode_contains(code, "if (kind !== \"ast\" && node.rule.length > 0) {"))
            // the code a row shows is discreet, so that the names lead the eye
            qb_assert(vscode_contains(code, "font-style: italic;"))
            qb_assert(vscode_contains(code, "opacity: 0.8;"))
        })

        qb_test("the panel is a plain webview", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            const auto& code = res.files[1].content;
            qb_assert(vscode_contains(code, "function inspect_html(webview) {"))
            qb_assert(vscode_contains(code, "Content-Security-Policy"))
            qb_assert(vscode_contains(code, "script-src 'nonce-"))
            qb_assert(vscode_contains(code, "const INSPECT_STYLE = String.raw`"))
            qb_assert(vscode_contains(code, "const INSPECT_SCRIPT = String.raw`"))
            // the colors are the ones of the editor the panel is in
            qb_assert(vscode_contains(code, "var(--vscode-editor-background)"))
            qb_assert(vscode_contains(code, "var(--vscode-foreground)"))
            // the markup is written from javascript, so its quotes are escaped there
            qb_assert(vscode_contains(code, "<div class=\\\"tabs\\\" id=\\\"tabs\\\"></div>\""))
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

    qb_describe("Hover", {

        // the title names the node, and a node of a cst is marked as one there
        qb_test("a tooltip names the node it shows", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            qb_assert(res.code == err::Code::OK)

            std::ofstream extension("tmp/extension.js");
            extension << res.files[1].content;
            extension.close();

            std::ofstream driver("tmp/tooltip.js");
            driver << TOOLTIP_DRIVER;
            driver.close();

            if (raymii::Command::exec("node --version").exitstatus != 0) {
                std::cout << "  node is not available, the extension was not run" << std::endl;
            }
            else {
                auto run = raymii::Command::exec("node tmp/tooltip.js tmp/extension.js");
                qb_assert(run.exitstatus == 0)
            }
        })
    })

    qb_describe("Editor offsets", {

        // what the editor is told about a range is what it can show: a character
        // outside the basic plane is two UTF-16 code units, and a range that ends
        // inside one is written as two replacement characters
        qb_test("a position never lands inside a character", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            qb_assert(res.code == err::Code::OK)

            std::ofstream extension("tmp/extension.js");
            extension << res.files[1].content;
            extension.close();

            std::ofstream driver("tmp/offsets.js");
            driver << OFFSETS_DRIVER;
            driver.close();

            if (raymii::Command::exec("node --version").exitstatus != 0) {
                std::cout << "  node is not available, the extension was not run" << std::endl;
            }
            else {
                auto run = raymii::Command::exec("node tmp/offsets.js tmp/extension.js");
                qb_assert(run.exitstatus == 0)
            }
        })

        // what a diagnostic covers is the text of the node it is about, and what
        // nothing read is the text the editor sets aside
        qb_test("a diagnostic covers the text it is about", {
            auto res = vscode::write_extension("mylang", lss::Schema{}, "{}");
            qb_assert(res.code == err::Code::OK)

            std::ofstream extension("tmp/extension.js");
            extension << res.files[1].content;
            extension.close();

            std::ofstream driver("tmp/ranges.js");
            driver << RANGES_DRIVER;
            driver.close();

            if (raymii::Command::exec("node --version").exitstatus != 0) {
                std::cout << "  node is not available, the extension was not run" << std::endl;
            }
            else {
                // the script the extension ships has to be a script an editor loads
                auto checked = raymii::Command::exec("node --check tmp/extension.js");
                qb_assert(checked.exitstatus == 0)

                auto run = raymii::Command::exec("node tmp/ranges.js tmp/extension.js");
                qb_assert(run.exitstatus == 0)
            }
        })
    })
})
