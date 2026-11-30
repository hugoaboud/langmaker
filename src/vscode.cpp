#include <cctype>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "util/string.h"
#include "vscode.h"

/*
    Names
*/

const std::string vscode::extension_id(const std::string& langname) {
    std::string id;
    for (const auto it : langname) {
        const unsigned char ch = (unsigned char) it;
        if (std::islower(ch) || std::isdigit(ch)) id += (char) ch;
        else if (std::isupper(ch)) id += (char) std::tolower(ch);
        else id += '-';
    }
    if (id.size() == 0) return "";
    if (!std::islower((unsigned char) id.front()) && !std::isdigit((unsigned char) id.front())) id = "lang-" + id;
    return id;
}

/*
    Extension
*/

const std::string VERSION = "0.0.1";
const std::string ENGINE = "^1.75.0";

const std::string write_package(const std::string& langname, const lss::Schema& style) {
    const std::string id = vscode::extension_id(langname);

    std::ostringstream ss;
    ss << "{" << std::endl;
    ss << "  \"name\": \"" << id << "\"," << std::endl;
    ss << "  \"displayName\": \"" << capitalize(langname) << "\"," << std::endl;
    ss << "  \"description\": \"" << capitalize(langname) << " language support\"," << std::endl;
    ss << "  \"version\": \"" << VERSION << "\"," << std::endl;
    ss << "  \"publisher\": \"" << id << "\"," << std::endl;
    ss << "  \"engines\": {" << std::endl;
    ss << "    \"vscode\": \"" << ENGINE << "\"" << std::endl;
    ss << "  }," << std::endl;
    ss << "  \"categories\": [" << std::endl;
    ss << "    \"Programming Languages\"" << std::endl;
    ss << "  ]," << std::endl;
    ss << "  \"main\": \"./extension.js\"," << std::endl;
    ss << "  \"activationEvents\": [" << std::endl;
    ss << "    \"onLanguage:" << langname << "\"" << std::endl;
    ss << "  ]," << std::endl;
    ss << "  \"contributes\": {" << std::endl;
    ss << "    \"languages\": [" << std::endl;
    ss << "      {" << std::endl;
    ss << "        \"id\": \"" << langname << "\"," << std::endl;
    ss << "        \"aliases\": [\"" << langname << "\", \"" << capitalize(langname) << "\"]," << std::endl;
    ss << "        \"extensions\": [\"." << langname << "\"]" << std::endl;
    ss << "      }" << std::endl;
    ss << "    ]," << std::endl;
    ss << "    \"grammars\": [" << std::endl;
    ss << "      {" << std::endl;
    ss << "        \"language\": \"" << langname << "\"," << std::endl;
    ss << "        \"scopeName\": \"source." << langname << "\"," << std::endl;
    ss << "        \"path\": \"./syntaxes/" << langname << ".tmLanguage.json\"" << std::endl;
    ss << "      }" << std::endl;
    ss << "    ]," << std::endl;
    ss << "    \"themes\": [" << std::endl;
    ss << "      {" << std::endl;
    ss << "        \"label\": \"" << capitalize(langname) << "\"," << std::endl;
    ss << "        \"uiTheme\": \"vs-dark\"," << std::endl;
    ss << "        \"path\": \"./themes/" << langname << ".json\"" << std::endl;
    ss << "      }" << std::endl;
    ss << "    ]," << std::endl;
    ss << "    \"configurationDefaults\": {" << std::endl;
    ss << "      \"editor.semanticTokenColorCustomizations\": {" << std::endl;
    ss << "        \"rules\": {";
    const auto rules = lss::semantic_colors(style);
    for (size_t i = 0; i < rules.size(); i++) {
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "          \"" << json_escape(rules[i].selector) << "\": " << rules[i].value;
    }
    if (rules.size() > 0) ss << std::endl << "        ";
    ss << "}" << std::endl;
    ss << "      }" << std::endl;
    ss << "    }" << std::endl;
    ss << "  }" << std::endl;
    ss << "}";
    return ss.str();
}

const std::string write_manifest(const std::string& langname) {
    const std::string id = vscode::extension_id(langname);

    std::ostringstream ss;
    ss << "<?xml version=\"1.0\" encoding=\"utf-8\"?>" << std::endl;
    ss << "<PackageManifest Version=\"2.0.0\" xmlns=\"http://schemas.microsoft.com/developer/vsx-schema/2011\">" << std::endl;
    ss << "  <Metadata>" << std::endl;
    ss << "    <Identity Language=\"en-US\" Id=\"" << id << "\" Version=\"" << VERSION << "\" Publisher=\"" << id << "\" />" << std::endl;
    ss << "    <DisplayName>" << capitalize(langname) << "</DisplayName>" << std::endl;
    ss << "    <Description xml:space=\"preserve\">" << capitalize(langname) << " language support</Description>" << std::endl;
    ss << "    <Tags>langmaker," << langname << "</Tags>" << std::endl;
    ss << "    <GalleryFlags>Public</GalleryFlags>" << std::endl;
    ss << "    <Properties>" << std::endl;
    ss << "      <Property Id=\"Microsoft.VisualStudio.Code.Engine\" Value=\"" << ENGINE << "\" />" << std::endl;
    ss << "      <Property Id=\"Microsoft.VisualStudio.Code.ExtensionDependencies\" Value=\"\" />" << std::endl;
    ss << "      <Property Id=\"Microsoft.VisualStudio.Code.ExtensionPack\" Value=\"\" />" << std::endl;
    ss << "      <Property Id=\"Microsoft.VisualStudio.Code.ExtensionKind\" Value=\"workspace\" />" << std::endl;
    ss << "      <Property Id=\"Microsoft.VisualStudio.Code.ExecutesCode\" Value=\"true\" />" << std::endl;
    ss << "    </Properties>" << std::endl;
    ss << "  </Metadata>" << std::endl;
    ss << "  <Installation>" << std::endl;
    ss << "    <InstallationTarget Id=\"Microsoft.VisualStudio.Code\"/>" << std::endl;
    ss << "  </Installation>" << std::endl;
    ss << "  <Dependencies/>" << std::endl;
    ss << "  <Assets>" << std::endl;
    ss << "    <Asset Type=\"Microsoft.VisualStudio.Code.Manifest\" Path=\"extension/package.json\" Addressable=\"true\" />" << std::endl;
    ss << "  </Assets>" << std::endl;
    ss << "</PackageManifest>";
    return ss.str();
}

const std::string write_content_types() {
    std::ostringstream ss;
    ss << "<?xml version=\"1.0\" encoding=\"utf-8\"?>" << std::endl;
    ss << "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">" << std::endl;
    ss << "  <Default Extension=\".js\" ContentType=\"application/javascript\"/>" << std::endl;
    ss << "  <Default Extension=\".mjs\" ContentType=\"application/javascript\"/>" << std::endl;
    ss << "  <Default Extension=\".json\" ContentType=\"application/json\"/>" << std::endl;
    ss << "  <Default Extension=\".wasm\" ContentType=\"application/wasm\"/>" << std::endl;
    ss << "  <Default Extension=\".vsixmanifest\" ContentType=\"text/xml\"/>" << std::endl;
    ss << "</Types>";
    return ss.str();
}

const std::string write_extension_js(const std::string& langname) {
    std::string code = R"JS(const fs = require("fs");
const path = require("path");
const url = require("url");
const vscode = require("vscode");

const LANG = "__LANG__";

// CST ranges are byte offsets, editor positions are UTF-16 code units
class Offsets {
    constructor(text) {
        this.lines = [0];
        this.extra = [];
        let bytes = 0;
        for (let i = 0; i < text.length; i++) {
            const code = text.codePointAt(i);
            const size = code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
            if (size > 1) this.extra.push([bytes, size - 1]);
            bytes += size;
            if (code === 0x0a) this.lines.push(bytes);
            if (code > 0xffff) i++;
        }
        this.bytes = bytes;
    }

    char(byte) {
        let extra = 0;
        for (const it of this.extra) {
            if (it[0] >= byte) break;
            extra += it[1];
        }
        return byte - extra;
    }

    line(byte) {
        let line = 0;
        while (line + 1 < this.lines.length && this.lines[line + 1] <= byte) line++;
        return line;
    }

    column(byte) {
        return this.char(byte) - this.char(this.lines[this.line(byte)]);
    }

    lineEnd(byte) {
        const line = this.line(byte);
        if (line + 1 >= this.lines.length) return this.bytes;
        return Math.max(this.lines[line], this.lines[line + 1] - 1);
    }
}

class Provider {
    constructor(parser, legend, assignments) {
        this.parser = parser;
        this.legend = legend;
        this.assignments = assignments;
    }

    provideDocumentSemanticTokens(document) {
        try {
            return this.compute(document);
        }
        catch (error) {
            log("ERROR while computing the semantic tokens of '" + document.uri.toString() + "': " + error);
            if (error !== null && error !== undefined && error.stack !== undefined) log(error.stack);
            return new vscode.SemanticTokens(new Uint32Array(0));
        }
    }

    compute(document) {
        const started = Date.now();
        const text = document.getText();
        const offsets = new Offsets(text);

        const ast = this.parser.parse(text);
        const nodes = ast.nodes();
        const nodes_count = nodes.size();
        const items = new Map();
        for (let i = 0; i < nodes.size(); i++) {
            const node = nodes.get(i);
            const assignment = this.assignments[node.rule()];
            if (assignment === undefined) continue;
            const cst = node.cst();
            if (cst === null || cst.end <= cst.start) continue;

            const item = {
                start: cst.start,
                end: Math.min(cst.end, offsets.lineEnd(cst.start)),
                type: this.legend.types.indexOf(assignment.type),
                modifiers: assignment.modifiers.reduce((mask, name) => {
                    const index = this.legend.modifiers.indexOf(name);
                    return index < 0 ? mask : mask | (1 << index);
                }, 0)
            };
            if (item.end <= item.start) continue;

            // nodes can share a cst range: keep one type and merge the modifiers
            const key = item.start + ":" + item.end;
            const previous = items.get(key);
            if (previous === undefined) {
                items.set(key, item);
                continue;
            }
            previous.type = previous.type < 0 ? item.type : previous.type;
            previous.modifiers |= item.modifiers;
        }
        const errors = ast.hasErrors() ? ast.allErrors().size() : 0;
        nodes.delete();
        ast.delete();

        const sorted = Array.from(items.values()).sort((a, b) => a.start - b.start);

        const data = [];
        let line = 0;
        let char = 0;
        for (const item of sorted) {
            const current = offsets.line(item.start);
            const column = offsets.column(item.start);
            const length = offsets.char(item.end) - offsets.char(item.start);
            if (length <= 0) continue;
            data.push(current - line, current === line ? column - char : column, length, Math.max(item.type, 0), item.modifiers);
            line = current;
            char = column;
        }
        log("parsed '" + document.uri.toString() + "': " + text.length + " chars, " + nodes_count + " nodes, " + errors + " errors, " + sorted.length + " tokens, " + (Date.now() - started) + " ms");
        if (errors > 0) log(" - the document has errors, the highlighting is partial (see the AST errors above)");
        return new vscode.SemanticTokens(new Uint32Array(data));
    }
}

let channel = null;

function log(message) {
    if (channel === null) return;
    channel.appendLine("[" + new Date().toISOString().substr(11, 8) + "] " + message);
}

function read_json(file) {
    return JSON.parse(fs.readFileSync(file, "utf8"));
}

async function load_parser(context) {
    const file = path.join(context.extensionPath, "wasm", LANG + ".mjs");
    if (!fs.existsSync(file)) return null;
    const mod = await import(url.pathToFileURL(file).href);
    return await mod.default();
}

async function activate(context) {
    channel = vscode.window.createOutputChannel(LANG);
    context.subscriptions.push(channel);
    log(LANG + " activating");
    log("extension path: " + context.extensionPath);

    const editor = vscode.workspace.getConfiguration("editor");
    log("editor.semanticHighlighting.enabled: " + JSON.stringify(editor.get("semanticHighlighting.enabled")));
    const customizations = editor.inspect("semanticTokenColorCustomizations");
    if (customizations === undefined || customizations === null) {
        log("editor.semanticTokenColorCustomizations: none");
    }
    else {
        log("editor.semanticTokenColorCustomizations defaults: " + JSON.stringify(customizations.defaultValue));
        log("editor.semanticTokenColorCustomizations values: " + JSON.stringify(customizations.globalValue));
    }

    const style = path.join(context.extensionPath, "style", LANG + ".lss.json");
    if (!fs.existsSync(style)) {
        log("ERROR: '" + style + "' not found, run 'sh build.sh 5' to build the extension");
        vscode.window.showWarningMessage(LANG + ": '" + style + "' not found, run 'sh build.sh 5' to build the extension.");
        return;
    }
    log("style: " + style);

    const lss = read_json(style);
    const legend = {
        types: Object.keys(lss.types),
        modifiers: Object.keys(lss.modifiers)
    };
    log("semantic token types: " + legend.types.join(", "));
    log("semantic token modifiers: " + (legend.modifiers.length === 0 ? "(none)" : legend.modifiers.join(", ")));
    log("syntax assignments: " + Object.keys(lss.assignments.syntax).length + ", semantics assignments: " + Object.keys(lss.assignments.semantics).length);

    const useless = legend.types.filter((name) => {
        const color = lss.types[name].color;
        return color === undefined || color === null;
    });
    if (useless.length > 0) log("types without a color: " + useless.join(", ") + " (the editor theme decides their color)");

    if (legend.types.length === 0) {
        log("ERROR: the style sheet declares no types, semantic highlighting is disabled");
        return;
    }

    const parser = await load_parser(context);
    if (parser === null) {
        log("ERROR: the wasm parser was not found, run 'sh build.sh 5' to build the extension");
        vscode.window.showWarningMessage(LANG + ": the wasm parser was not found, run 'sh build.sh 5' to build the extension.");
        return;
    }
    log("wasm parser: " + path.join(context.extensionPath, "wasm", LANG + ".mjs"));

    context.subscriptions.push(
        vscode.languages.registerDocumentSemanticTokensProvider(
            { language: LANG },
            new Provider(parser, legend, lss.assignments.semantics),
            new vscode.SemanticTokensLegend(legend.types, legend.modifiers)
        )
    );
    log("ready");
}

function deactivate() {
    if (channel !== null) channel.dispose();
    channel = null;
}

module.exports = { activate, deactivate };
)JS";

    auto&& pos = code.find("__LANG__");
    while (pos != std::string::npos) {
        code.replace(pos, 8, langname);
        pos = code.find("__LANG__", pos + langname.size());
    }
    return code;
}

/*
    Write
*/

vscode::res_t vscode::write_extension(const std::string& langname, const lss::Schema& style, const std::string& theme) {
    if (vscode::extension_id(langname).size() == 0) {
        return {
            .code = vscode::res_t::Code::INVALID_LANGNAME,
            .files = {}
        };
    }

    std::ostringstream theme_path;
    theme_path << "themes" << '/' << langname << ".json";

    return {
        .code = vscode::res_t::Code::OK,
        .files = {
            { .path = "package.json", .content = write_package(langname, style) },
            { .path = "extension.js", .content = write_extension_js(langname) },
            { .path = theme_path.str(), .content = theme },
            { .path = "extension.vsixmanifest", .content = write_manifest(langname) },
            { .path = "[Content_Types].xml", .content = write_content_types() }
        }
    };
}
