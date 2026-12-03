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

const std::string DEFAULT_VERSION = "0.0.1";
const std::string ENGINE = "^1.75.0";

static const std::string display_of(const vscode::Language& language) {
    return language.display.size() > 0 ? language.display : capitalize(language.name);
}

static bool push_unique(std::vector<std::string>& out, const std::string& value) {
    for (const auto& it : out) {
        if (it == value) return false;
    }
    out.push_back(value);
    return true;
}

// Types and modifiers of the style sheets are custom semantic token kinds: a
// theme can only color a kind it knows about.
static const std::string write_semantic_token_kind(const std::string& key, const std::string& noun, const std::vector<std::string>& names, const std::string& display) {
    std::ostringstream ss;
    ss << "    \"" << key << "\": [";
    for (size_t i = 0; i < names.size(); i++) {
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "      {" << std::endl;
        ss << "        \"id\": \"" << json_escape(names[i]) << "\"," << std::endl;
        ss << "        \"description\": \"" << json_escape(names[i]) << ' ' << noun << " of the " << json_escape(display) << " style sheets\"" << std::endl;
        ss << "      }";
    }
    if (names.size() > 0) ss << std::endl << "    ";
    ss << "]," << std::endl;
    return ss.str();
}

static const std::string write_package(const vscode::Extension& extension) {
    const std::string id = vscode::extension_id(extension.name);
    const std::string display = extension.display.size() > 0 ? extension.display : capitalize(extension.name);
    const std::string version = extension.version.size() > 0 ? extension.version : DEFAULT_VERSION;
    // the author is written as the manifest has it, not as an id
    const std::string publisher = extension.publisher.size() > 0 ? extension.publisher : id;

    std::ostringstream ss;
    ss << "{" << std::endl;
    ss << "  \"name\": \"" << id << "\"," << std::endl;
    ss << "  \"icon\": \"docs/logo.png\"," << std::endl;
    ss << "  \"displayName\": \"" << json_escape(display) << "\"," << std::endl;
    ss << "  \"description\": \"" << json_escape(display) << " language support\"," << std::endl;
    ss << "  \"version\": \"" << version << "\"," << std::endl;
    ss << "  \"publisher\": \"" << publisher << "\"," << std::endl;
    ss << "  \"engines\": {" << std::endl;
    ss << "    \"vscode\": \"" << ENGINE << "\"" << std::endl;
    ss << "  }," << std::endl;
    ss << "  \"categories\": [" << std::endl;
    ss << "    \"Programming Languages\"" << std::endl;
    ss << "  ]," << std::endl;
    ss << "  \"main\": \"./extension.js\"," << std::endl;
    ss << "  \"activationEvents\": [";
    for (size_t i = 0; i < extension.languages.size(); i++) {
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "    \"onLanguage:" << extension.languages[i].name << "\"";
    }
    if (extension.languages.size() > 0) ss << std::endl << "  ";
    ss << "]," << std::endl;
    ss << "  \"contributes\": {" << std::endl;

    ss << "    \"languages\": [";
    for (size_t i = 0; i < extension.languages.size(); i++) {
        const auto& language = extension.languages[i];
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "      {" << std::endl;
        ss << "        \"id\": \"" << language.name << "\"," << std::endl;
        ss << "        \"aliases\": [\"" << language.name << "\", \"" << json_escape(display_of(language)) << "\"]," << std::endl;
        ss << "        \"extensions\": [";
        for (size_t j = 0; j < language.extensions.size(); j++) {
            ss << (j > 0 ? ", " : "") << '"' << json_escape(language.extensions[j]) << '"';
        }
        ss << "]" << std::endl;
        ss << "      }";
    }
    if (extension.languages.size() > 0) ss << std::endl << "    ";
    ss << "]," << std::endl;

    // The commands of the extension: one opens the inspector on the active file,
    // the other starts the languages over. Both are in the palette; the inspector
    // is offered only for a file of a language the extension supports.
    std::string supported;
    for (const auto& language : extension.languages) {
        if (supported.size() > 0) supported += "|";
        supported += language.name;
    }
    const std::string inspect_when = "editorLangId =~ /^(" + supported + ")$/";

    ss << "    \"commands\": [" << std::endl;
    ss << "      {" << std::endl;
    ss << "        \"command\": \"" << id << ".inspect\"," << std::endl;
    ss << "        \"title\": \"Inspect Grammar\"," << std::endl;
    ss << "        \"category\": \"" << json_escape(display) << "\"" << std::endl;
    ss << "      }," << std::endl;
    ss << "      {" << std::endl;
    ss << "        \"command\": \"" << id << ".restart\"," << std::endl;
    ss << "        \"title\": \"Restart Language Support\"," << std::endl;
    ss << "        \"category\": \"" << json_escape(display) << "\"" << std::endl;
    ss << "      }" << std::endl;
    ss << "    ]," << std::endl;

    ss << "    \"menus\": {" << std::endl;
    ss << "      \"editor/context\": [" << std::endl;
    ss << "        {" << std::endl;
    ss << "          \"command\": \"" << id << ".inspect\"," << std::endl;
    ss << "          \"when\": \"" << inspect_when << "\"," << std::endl;
    ss << "          \"group\": \"navigation@9\"" << std::endl;
    ss << "        }" << std::endl;
    ss << "      ]," << std::endl;
    ss << "      \"commandPalette\": [" << std::endl;
    ss << "        {" << std::endl;
    ss << "          \"command\": \"" << id << ".inspect\"," << std::endl;
    ss << "          \"when\": \"" << inspect_when << "\"" << std::endl;
    ss << "        }" << std::endl;
    ss << "      ]" << std::endl;
    ss << "    }," << std::endl;

    ss << "    \"grammars\": [";
    bool first_grammar = true;
    for (const auto& language : extension.languages) {
        if (language.grammar.size() == 0) continue;
        ss << (first_grammar ? "" : ",") << std::endl;
        first_grammar = false;
        ss << "      {" << std::endl;
        ss << "        \"language\": \"" << language.name << "\"," << std::endl;
        ss << "        \"scopeName\": \"source." << language.name << "\"," << std::endl;
        ss << "        \"path\": \"./syntaxes/" << language.name << ".tmLanguage.json\"" << std::endl;
        ss << "      }";
    }
    if (!first_grammar) ss << std::endl << "    ";
    ss << "]," << std::endl;

    // The types and modifiers of the style sheets are declared, so the active
    // theme can color them and the editor reports them in the inspector
    std::vector<std::string> token_types;
    std::vector<std::string> token_modifiers;
    for (const auto& language : extension.languages) {
        for (const auto& type : language.style.types) push_unique(token_types, type.name);
        for (const auto& modifier : language.style.modifiers) push_unique(token_modifiers, modifier.name);
    }
    ss << write_semantic_token_kind("semanticTokenTypes", "token", token_types, display);
    ss << write_semantic_token_kind("semanticTokenModifiers", "modifier", token_modifiers, display);

    // No theme is exported: the colors are defaults of the semantic token colors,
    // so a theme that defines a type or a modifier keeps its own colors
    ss << "    \"configurationDefaults\": {" << std::endl;
    for (const auto& language : extension.languages) {
        if (!language.parser || language.style.types.size() == 0) continue;
        ss << "      \"[" << json_escape(language.name) << "]\": { \"editor.semanticHighlighting.enabled\": true }," << std::endl;
    }
    // The types of the `regex` assignments are colored by the TextMate grammar,
    // so their colors are TextMate rules; the types and modifiers of the
    // `semantics` assignments are colored by the parser, so theirs are rules of
    // the semantic tokens
    ss << "      \"editor.tokenColorCustomizations\": {" << std::endl;
    ss << "        \"textMateRules\": [";
    std::vector<std::string> scopes;
    bool first_scope = true;
    for (const auto& language : extension.languages) {
        for (const auto& rule : lss::semantic_colors(language.style, lss::Assignment::Scope::REGEX)) {
            if (!push_unique(scopes, rule.selector)) continue;
            ss << (first_scope ? "" : ",") << std::endl;
            first_scope = false;
            ss << "          {" << std::endl;
            ss << "            \"scope\": \"" << json_escape(rule.selector) << "\"," << std::endl;
            ss << "            \"settings\": " << rule.value << std::endl;
            ss << "          }";
        }
    }
    if (!first_scope) ss << std::endl << "        ";
    ss << "]" << std::endl;
    ss << "      }," << std::endl;

    ss << "      \"editor.semanticTokenColorCustomizations\": {" << std::endl;
    ss << "        \"rules\": {";
    std::vector<std::string> selectors;
    bool first = true;
    for (const auto& language : extension.languages) {
        for (const auto& rule : lss::semantic_colors(language.style, lss::Assignment::Scope::SEMANTICS)) {
            if (!push_unique(selectors, rule.selector)) continue;
            ss << (first ? "" : ",") << std::endl;
            first = false;
            ss << "          \"" << json_escape(rule.selector) << "\": " << rule.value;
        }
    }
    if (!first) ss << std::endl << "        ";
    ss << "}" << std::endl;
    ss << "      }" << std::endl;
    ss << "    }" << std::endl;
    ss << "  }" << std::endl;
    ss << "}";
    return ss.str();
}

static const std::string write_manifest(const vscode::Extension& extension) {
    const std::string id = vscode::extension_id(extension.name);
    const std::string display = extension.display.size() > 0 ? extension.display : capitalize(extension.name);
    const std::string version = extension.version.size() > 0 ? extension.version : DEFAULT_VERSION;
    // the author is written as the manifest has it, not as an id
    const std::string publisher = extension.publisher.size() > 0 ? extension.publisher : id;

    std::ostringstream ss;
    ss << "<?xml version=\"1.0\" encoding=\"utf-8\"?>" << std::endl;
    ss << "<PackageManifest Version=\"2.0.0\" xmlns=\"http://schemas.microsoft.com/developer/vsx-schema/2011\">" << std::endl;
    ss << "  <Metadata>" << std::endl;
    ss << "    <Identity Language=\"en-US\" Id=\"" << id << "\" Version=\"" << version << "\" Publisher=\"" << publisher << "\" />" << std::endl;
    ss << "    <DisplayName>" << display << "</DisplayName>" << std::endl;
    ss << "    <Description xml:space=\"preserve\">" << display << " language support</Description>" << std::endl;
    ss << "    <Tags>langmaker";
    for (const auto& language : extension.languages) ss << "," << language.name;
    ss << "</Tags>" << std::endl;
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

static const std::string write_content_types() {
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

static const std::string write_config(const vscode::Extension& extension) {
    std::ostringstream ss;
    ss << "{";
    ss << "\"name\": \"" << json_escape(extension.name) << "\",";
    // the id the commands are registered under, the same one `package.json` has
    ss << "\"id\": \"" << vscode::extension_id(extension.name) << "\",";
    ss << "\"languages\": [";
    for (size_t i = 0; i < extension.languages.size(); i++) {
        const auto& language = extension.languages[i];
        ss << (i > 0 ? "," : "");
        ss << "{\"id\": \"" << language.name << "\"";
        ss << ", \"parser\": " << (language.parser ? "true" : "false");
        ss << ", \"ast\": " << (language.ast ? "true" : "false");
        ss << ", \"style\": \"style/" << language.name << ".lss.json\"";
        ss << ", \"wasm\": \"wasm/" << language.name << ".mjs\"";
        ss << "}";
    }
    ss << "]}";
    return ss.str();
}

static const std::string write_extension_js(const vscode::Extension& extension) {
    std::string code = R"JS(const fs = require("fs");
const path = require("path");
const url = require("url");
const vscode = require("vscode");

const EXTENSION = __EXTENSION__;

// a document is re-parsed this long after its last change, in milliseconds
const DEBOUNCE_MS = 250;

const CST_KINDS = ["GRAMMAR", "LITERAL", "GROUP", "RULE"];


let channel = null;
const languages = [];

// Text the parser could not read is dimmed, so what the tree holds reads as the
// document, and what it does not is set aside until it is written better.
let dim = null;

function decorate(editor) {
    if (dim === null) return;
    for (const language of languages) {
        if (editor.document.languageId !== language.config.id) continue;
        editor.setDecorations(dim, language.dimmed(editor.document));
        return;
    }
    editor.setDecorations(dim, []);
}

function decorate_all() {
    for (const editor of vscode.window.visibleTextEditors) decorate(editor);
}

// wasm enums arrive as numbers or as objects with a numeric `value`
function name_of(value, names) {
    if (value === null || value === undefined) return "";
    const index = typeof value === "number" ? value : value.value;
    return typeof index === "number" && names[index] !== undefined ? names[index] : "";
}

function log(message) {
    if (channel === null) return;
    channel.appendLine("[" + new Date().toISOString().substr(11, 8) + "] " + message);
}

function warn(message) {
    log("ERROR: " + message);
    vscode.window.showWarningMessage(EXTENSION.name + ": " + message);
}

function read_json(file) {
    return JSON.parse(fs.readFileSync(file, "utf8"));
}

// Whether a character of the text is space, which no range of a node begins or ends on
function is_space(code) {
    return code === 0x20 || code === 0x09 || code === 0x0a || code === 0x0d;
}

// CST and AST ranges are byte offsets, editor positions are UTF-16 code units
class Offsets {
    constructor(text) {
        this.chars = text.length;
        this.byteLines = [0];
        this.charLines = [0];
        this.extra = [];
        let bytes = 0;
        for (let i = 0; i < text.length; i++) {
            const code = text.codePointAt(i);
            const size = code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
            // an editor counts a character outside the basic plane as the two code
            // units it is written as, and every other one as a single unit
            const units = code < 0x10000 ? 1 : 2;
            if (size > units) this.extra.push([bytes, size - units, i]);
            bytes += size;
            if (code === 0x0a) {
                this.byteLines.push(bytes);
                this.charLines.push(i + 1);
            }
            if (code > 0xffff) i++;
        }
        this.bytes = bytes;
    }

    toChar(byte) {
        let extra = 0;
        for (const it of this.extra) {
            if (it[0] >= byte) break;
            extra += it[1];
        }
        return byte - extra;
    }

    toByte(char) {
        let extra = 0;
        for (const it of this.extra) {
            if (it[2] >= char) break;
            extra += it[1];
        }
        return char + extra;
    }

    line(byte) {
        let low = 0;
        let high = this.byteLines.length - 1;
        while (low < high) {
            const mid = Math.ceil((low + high) / 2);
            if (this.byteLines[mid] <= byte) low = mid;
            else high = mid - 1;
        }
        return low;
    }

    column(byte) {
        const line = this.line(byte);
        return this.toChar(byte) - this.toChar(this.byteLines[line]);
    }

    lineEnd(byte) {
        const line = this.line(byte);
        if (line + 1 >= this.byteLines.length) return this.bytes;
        return Math.max(this.byteLines[line], this.byteLines[line + 1] - 1);
    }

    position(byte) {
        return new vscode.Position(this.line(byte), this.column(byte));
    }

    range(start, end) {
        return new vscode.Range(this.position(start), this.position(end));
    }

    charOf(position) {
        const line = Math.min(position.line, this.charLines.length - 1);
        return Math.min(this.charLines[line] + position.character, this.chars);
    }

    byteOf(position) {
        return this.toByte(this.charOf(position));
    }

    // an error of a tree knows the line and the column it happened at
    byteAt(line, column) {
        if (line <= 0) return 0;
        if (line > this.charLines.length) return this.bytes;
        return this.toByte(Math.min(this.charLines[line - 1] + column - 1, this.chars));
    }
}

// The text of a range, without the whitespace it begins or ends on: a node often
// starts with the whitespace that precedes it, and a range that ends on whitespace
// looks like it never ends
function trimmed(text, offsets, start, end) {
    let from = offsets.toChar(Math.max(0, Math.min(start, offsets.bytes)));
    let to = offsets.toChar(Math.max(0, Math.min(end, offsets.bytes)));
    while (from < to && is_space(text.charCodeAt(from))) from++;
    while (to > from && is_space(text.charCodeAt(to - 1))) to--;
    return { start: offsets.toByte(from), end: offsets.toByte(to) };
}

// The nodes of a tree that hold no other: what a tree read is the text of these,
// and the nodes above them hold no text of their own.
function leaves(nodes) {
    const out = [];
    for (let i = 0; i < nodes.length; i++) {
        const next = nodes[i + 1];
        if (next !== undefined && next.depth > nodes[i].depth) continue;
        out.push(nodes[i]);
    }
    return out;
}

// The text no span holds: what the parser skipped, or never got to. A tree that
// covers a document leaves nothing here.
function unparsed(spans, bytes) {
    const sorted = spans
        .filter((it) => it.end > it.start)
        .map((it) => ({ start: Math.min(it.start, bytes), end: Math.min(it.end, bytes) }))
        .sort((a, b) => a.start - b.start);

    const out = [];
    let at = 0;
    for (const it of sorted) {
        if (it.start > at) out.push({ start: at, end: it.start });
        if (it.end > at) at = it.end;
    }
    if (at < bytes) out.push({ start: at, end: bytes });
    return out.filter((it) => it.end > it.start);
}

/*
    The text an error is about: the node it happened in, and only that text. An
    error about something missing has no text of its own, so it is placed where
    that something was expected, at the blank space the text ends on.
*/
function span_of(state, error) {
    const offsets = state.offsets;
    const start = error.start === undefined || error.start === null ? error.pos : error.start;
    const end = error.end === undefined || error.end === null ? start : error.end;
    if (end > start) {
        const span = trimmed(state.text, offsets, start, end);
        // a node of several lines is marked on the line it starts at, so a prop that
        // did not resolve in a whole document does not mark the whole document
        return { start: span.start, end: Math.max(Math.min(span.end, offsets.lineEnd(span.start)), span.start) };
    }
    const at = start >= 0 ? start : offsets.byteAt(error.line, error.column);
    const pos = Math.max(0, Math.min(at, offsets.bytes));
    return { start: pos, end: pos };
}

class State {
    constructor(version, text, offsets, kind, root, nodes, errors) {
        this.version = version;
        this.text = text;
        this.offsets = offsets;
        this.kind = kind;
        this.root = root;
        // ast nodes when the language has an ast, cst nodes otherwise
        this.nodes = nodes;
        // the cst tree, which styles the nodes the ast does not
        this.cstNodes = [];
        this.errors = errors;
        // the ranges nothing read, once the editor asks for them
        this.dimmed = null;
    }

    dispose() {
        if (this.root !== null && this.root !== undefined) this.root.delete();
        this.root = null;
        this.nodes = [];
        this.cstNodes = [];
    }
}

class Language {
    constructor(config) {
        this.config = config;
        this.module = null;
        this.style = null;
        this.legend = { types: [], modifiers: [] };
        this.states = new Map();
        this.timers = new Map();
        this.diagnostics = vscode.languages.createDiagnosticCollection(config.id);
        this.changed = new vscode.EventEmitter();
    }

    async load(context) {
        const style = path.join(context.extensionPath, this.config.style);
        if (!fs.existsSync(style)) return warn("'" + style + "' not found, build the extension first");

        this.style = read_json(style);
        this.legend = {
            types: Object.keys(this.style.types),
            modifiers: Object.keys(this.style.modifiers)
        };

        // languages styled by regex have no parser: no wasm module to load
        if (!this.config.parser) {
            log(this.config.id + ": regex styling only");
            return true;
        }

        const wasm = path.join(context.extensionPath, this.config.wasm);
        if (!fs.existsSync(wasm)) return warn("'" + wasm + "' not found, build the extension first");

        try {
            const module = await import(url.pathToFileURL(wasm).href);
            this.module = await module.default();
        }
        catch (error) {
            return warn("cannot load '" + wasm + "': " + error);
        }

        log(this.config.id + ": " + this.legend.types.length + " token types, " + this.legend.modifiers.length + " modifiers, wasm '" + wasm + "'");
        return true;
    }

    // > parsing

    parse(text, version) {
        const offsets = new Offsets(text);
        const nodes = [];
        const errors = [];
        let root = null;
        let kind = "cst";

        try {
            if (this.config.ast) {
                kind = "ast";
                root = this.module.parse(text);
                this.collectAstNodes(root, [], nodes, errors);
            }
            else {
                root = this.module.parseCst(text);
                this.collectCstNodes(root, 0, [], nodes, errors);
            }
        }
        catch (error) {
            log("ERROR while parsing with '" + this.config.id + "': " + error);
            if (error !== null && error !== undefined && error.stack !== undefined) log(error.stack);
            if (root !== null) root.delete();
            return new State(version, text, offsets, kind, null, [], []);
        }

        const state = new State(version, text, offsets, kind, root, nodes, errors);
        // the ast keeps no cst: a language is colored by its ast and its patterns
        if (kind === "cst") state.cstNodes = nodes;
        return state;
    }

    // A node is styled by the longest selector it matches, so the record carries
    // the rules of its parents: `Declaration.name` only matches a `name` that is
    // inside a `Declaration`.
    collectAstNodes(root, path, nodes, errors) {
        const rule = root.rule();
        const chain = path.concat(rule);

        nodes.push({
            rule: rule,
            kind: "AST",
            start: root.start(),
            end: root.end(),
            path: chain,
            ast: root,
            ref: root.isRef() ? root.refTarget() : null
        });

        const children = root.children();
        try {
            for (let i = 0; i < children.size(); i++) this.collectAstNodes(children.get(i), chain, nodes, errors);
        }
        finally {
            children.delete();
        }

        const list = root.allErrors();
        try {
            for (let i = 0; i < list.size(); i++) {
                const error = list.get(i);
                errors.push({ kind: "ast", pos: -1, line: error.line, column: error.column, start: error.start, end: error.end, code: error.code, message: error.message });
            }
        }
        finally {
            list.delete();
        }
    }

    // errors are not copied to parents, so cst errors are read where they are
    collectCstErrors(node, errors) {
        const list = node.errors();
        try {
            for (let i = 0; i < list.size(); i++) {
                const error = list.get(i);
                errors.push({ kind: "cst", pos: error.pos, line: 0, column: 0, code: error.code, message: error.message });
            }
        }
        finally {
            list.delete();
        }

        const children = node.children();
        try {
            for (let i = 0; i < children.size(); i++) this.collectCstErrors(children.get(i), errors);
        }
        finally {
            children.delete();
        }
    }

    // group nodes carry the rule of their parent, they are not part of a selector
    collectCstNodes(node, depth, path, nodes, errors) {
        const rule = node.rule;
        const chain = rule.length > 0 ? path.concat(rule) : path;

        nodes.push({
            rule: rule,
            kind: name_of(node.kind, CST_KINDS) || "CST",
            term: node.term,
            start: node.start,
            end: node.end,
            depth: depth,
            path: chain,
            cst: node
        });

        const children = node.children();
        try {
            for (let i = 0; i < children.size(); i++) this.collectCstNodes(children.get(i), depth + 1, chain, nodes, errors);
        }
        finally {
            children.delete();
        }

        const list = node.errors();
        try {
            for (let i = 0; i < list.size(); i++) {
                const error = list.get(i);
                errors.push({ kind: "cst", pos: error.pos, start: error.start, end: error.end, code: error.code, message: error.message });
            }
        }
        finally {
            list.delete();
        }
    }

    // > documents

    stateFor(document) {
        if (!this.config.parser) return null;
        const uri = document.uri.toString();
        let state = this.states.get(uri);
        if (state === undefined) {
            this.open(document);
            state = this.states.get(uri);
        }
        return state === undefined ? null : state;
    }

    open(document) {
        if (document.languageId !== this.config.id) return;
        if (!this.config.parser) return;

        const uri = document.uri.toString();
        const started = Date.now();
        const previous = this.states.get(uri);
        if (previous !== undefined) previous.dispose();

        const state = this.parse(document.getText(), document.version);
        this.states.set(uri, state);
        this.publish(document.uri, state);
        decorate_all();
        log(this.config.id + ": parsed '" + uri + "', " + state.nodes.length + " nodes, " + state.errors.length + " errors, " + (Date.now() - started) + " ms");
        refresh_inspector(document);
    }

    change(document, changes) {
        if (document.languageId !== this.config.id) return;
        if (!this.config.parser) return;

        const uri = document.uri.toString();
        const state = this.states.get(uri);
        if (state === undefined) return this.open(document);

        // apply the diff that the editor sent instead of re-reading the document
        let text = state.text;
        if (changes === undefined || changes.length === 0) {
            text = document.getText();
        }
        else {
            for (let i = changes.length - 1; i >= 0; i--) {
                const change = changes[i];
                const start = state.offsets.charOf(change.range.start);
                const end = change.range.end === undefined ? start : state.offsets.charOf(change.range.end);
                text = text.slice(0, start) + change.text + text.slice(end);
            }
        }

        state.text = text;
        state.version = document.version;
        state.offsets = new Offsets(text);
        // the ranges the editor was given were of the text before the change
        state.dimmed = null;
        this.schedule(document);
    }

    schedule(document) {
        const uri = document.uri.toString();
        const timer = this.timers.get(uri);
        if (timer !== undefined) clearTimeout(timer);
        this.timers.set(uri, setTimeout(() => {
            this.timers.delete(uri);
            this.reparse(document);
        }, DEBOUNCE_MS));
    }

    reparse(document) {
        const uri = document.uri.toString();
        const state = this.states.get(uri);
        if (state === undefined) return;

        const started = Date.now();
        const parsed = this.parse(state.text, state.version);
        state.dispose();
        this.states.set(uri, parsed);
        this.publish(document.uri, parsed);
        decorate_all();
        this.changed.fire();
        refresh_inspector(document);
        log(this.config.id + ": re-parsed '" + uri + "', " + parsed.nodes.length + " nodes, " + parsed.errors.length + " errors, " + (Date.now() - started) + " ms");
    }

    /*
        The ranges of a document no node of its cst holds: the text the parser
        skipped, or never got to. Nothing is dimmed in a document that parsed, so
        the cst of a language with an ast is read once more only when it did not:
        a comment is read by the cst and named by no node of the ast.
    */
    dimmed(document) {
        const state = this.stateFor(document);
        if (state === null) return [];
        if (state.dimmed !== null) return state.dimmed;

        // a document that parsed has nothing to set aside
        state.dimmed = state.errors.length === 0
            ? []
            : unparsed(leaves(this.cst_nodes(document, state)), state.offsets.bytes).map((it) => state.offsets.range(it.start, it.end));
        return state.dimmed;
    }

    /*
        The nodes of the cst of a document. A language with an ast names what a
        document is, and the text a node does not name - a comment, the space
        between two nodes - is read by the cst alone, so the cst is read once more
        for it, and only while the document holds an error.
    */
    cst_nodes(document, state) {
        if (state.kind === "cst") return state.nodes;

        let owned = null;
        try {
            owned = this.module.parseCst(state.text);
            const nodes = [];
            this.collectCstNodes(owned, 0, [], nodes, []);
            return nodes.map((it) => ({ start: it.start, end: it.end, depth: it.depth }));
        }
        catch (error) {
            log("ERROR while reading the cst of '" + document.uri.toString() + "': " + error);
            return [];
        }
        finally {
            if (owned !== null) owned.delete();
        }
    }

    close(document) {
        if (document.languageId !== this.config.id) return;
        if (!this.config.parser) return;

        const uri = document.uri.toString();
        const timer = this.timers.get(uri);
        if (timer !== undefined) clearTimeout(timer);
        this.timers.delete(uri);

        const state = this.states.get(uri);
        if (state !== undefined) state.dispose();
        this.states.delete(uri);
        this.diagnostics.delete(document.uri);
        decorate_all();

        if (inspector !== null && inspector.uri === uri) inspector.close();
    }

    // Stops the language: no document is kept and nothing is reported, so starting
    // it again reads the module and the style sheet once more.
    dispose() {
        for (const timer of this.timers.values()) clearTimeout(timer);
        this.timers.clear();
        for (const state of this.states.values()) state.dispose();
        this.states.clear();
        this.changed.dispose();
        this.diagnostics.dispose();
    }

    // > diagnostics

    publish(uri, state) {
        const list = [];
        const seen = new Set();
        for (const error of state.errors) {
            const key = error.code + ":" + error.line + ":" + error.column + ":" + error.pos + ":" + error.message;
            if (seen.has(key)) continue;
            seen.add(key);

            const span = span_of(state, error);
            const severity = error.kind === "semantics" ? vscode.DiagnosticSeverity.Warning : vscode.DiagnosticSeverity.Error;
            const item = new vscode.Diagnostic(state.offsets.range(span.start, span.end), error.message, severity);
            item.source = this.config.id;
            list.push(item);
        }
        this.diagnostics.set(uri, list);
        if (list.length > 0) log(this.config.id + ": " + list.length + " diagnostics for '" + uri.toString() + "'");
    }

    // > semantic tokens

    /*
        A node often starts with the whitespace that precedes it, and can span
        several lines: the token covers one line, from the first character the
        node really holds. That is what an editor can show for a semantic token.
    */
    token_of(state, node, assignment) {
        if (node.start === undefined || node.end === undefined || node.end <= node.start) return null;
        const type = this.legend.types.indexOf(assignment.type);
        // a modifier-only assignment has no token type to attach to
        if (type < 0) return null;

        let from = state.offsets.toChar(node.start);
        const last = state.offsets.toChar(node.end);
        while (from < last) {
            const code = state.text.charCodeAt(from);
            if (code !== 0x20 && code !== 0x09 && code !== 0x0a && code !== 0x0d) break;
            from++;
        }
        if (from >= last) return null;

        const begin = state.offsets.toByte(from);
        const end = Math.min(node.end, state.offsets.lineEnd(begin));
        if (end <= begin) return null;
        const modifiers = assignment.modifiers.reduce((mask, name) => {
            const index = this.legend.modifiers.indexOf(name);
            return index < 0 ? mask : mask | (1 << index);
        }, 0);
        return { start: begin, end: end, type: type, modifiers: modifiers };
    }

    /*
        A `semantics` selector starts at a rule and walks the props below it:
        `Type.name` styles the `name` prop of every `Type`, a single term styles
        the whole node, and `ref<Type>` the references that resolved to a `Type`.
        Nothing else is styled by the ast — the parts of a document the ast does
        not name are colored by the textmate patterns of the `regex` assignments.
    */
    tokens(document) {
        const state = this.stateFor(document);
        if (state === null || state.kind !== "ast") return [];

        const all = this.style !== null && this.style.assignments !== undefined ? this.style.assignments : {};
        const semantics = all.semantics || {};

        const items = [];
        for (const selector of Object.keys(semantics)) {
            const assignment = semantics[selector];
            const styled = this.styled_nodes(state, selector);
            for (const node of styled) {
                const item = this.token_of(state, node, assignment);
                if (item === null) continue;
                item.order = items.length;
                items.push(item);
            }
        }

        const resolved = this.resolve_overlaps(items);
        const data = [];
        let line = 0;
        let char = 0;
        for (const item of resolved) {
            const current = state.offsets.line(item.start);
            const column = state.offsets.column(item.start);
            const length = state.offsets.toChar(item.end) - state.offsets.toChar(item.start);
            if (length <= 0) continue;
            data.push(current - line, current === line ? column - char : column, length, item.type, item.modifiers);
            line = current;
            char = column;
        }
        return data;
    }

    // The spans a selector styles: the nodes it names itself, the props it walks
    // to, or the references that resolved to the node it names.
    styled_nodes(state, selector) {
        // `ref<Type>` styles the references that resolved to a `Type`
        if (selector.length > 5 && selector.startsWith("ref<") && selector.endsWith(">")) {
            const rule = selector.substring(4, selector.length - 1).trim();
            const refs = [];
            for (const node of state.nodes) {
                if (node.ref === null || node.ref === undefined) continue;
                if (node.ref.rule() !== rule) continue;
                refs.push(node);
            }
            return refs;
        }

        const path = selector.split(".");
        const out = [];
        if (path.length === 1) {
            // a single term names the node itself
            for (const node of state.nodes) {
                if (node.rule !== path[0]) continue;
                out.push(node);
            }
            return out;
        }

        const props = [];
        for (const node of state.nodes) {
            if (node.rule !== path[0]) continue;
            this.collectProps(node.ast, path, 1, props);
        }
        return props;
    }

    // The props a selector walks, from the node it starts at to the styled one.
    collectProps(node, path, index, out) {
        if (node === null || node === undefined) return;
        const props = node.props();
        try {
            for (let i = 0; i < props.size(); i++) {
                const prop = props.get(i);
                if (prop.key !== path[index]) continue;
                if (index + 1 === path.length) {
                    out.push(prop);
                    continue;
                }
                if (!prop.node) continue;
                this.collectProps(this.module.propNode(node, i), path, index + 1, out);
            }
        }
        finally {
            props.delete();
        }
    }

    /*
        Semantic tokens must not overlap. The smallest token wins, so `name` inside
        a `Type` keeps its own color, and the larger token keeps the parts around
        it. Two nodes of the same range are the same text, and the deepest one is
        the most specific: it was collected last.
    */
    resolve_overlaps(items) {
        items.sort((a, b) => (a.end - a.start) - (b.end - b.start) || a.start - b.start || b.order - a.order);

        const kept = [];
        for (const item of items) {
            let pieces = [item];

            // only the kept tokens that reach into this one can cut it
            let low = 0;
            let high = kept.length;
            while (low < high) {
                const mid = (low + high) >> 1;
                if (kept[mid].end <= item.start) low = mid + 1;
                else high = mid;
            }

            for (let i = low; i < kept.length && kept[i].start < item.end; i++) {
                const other = kept[i];
                const next = [];
                for (const piece of pieces) {
                    if (piece.end <= other.start || piece.start >= other.end) {
                        next.push(piece);
                        continue;
                    }
                    if (piece.start < other.start) next.push({ start: piece.start, end: other.start, type: piece.type, modifiers: piece.modifiers });
                    if (piece.end > other.end) next.push({ start: other.end, end: piece.end, type: piece.type, modifiers: piece.modifiers });
                }
                pieces = next;
                if (pieces.length === 0) break;
            }

            // the kept list stays sorted by start, which the search above needs
            for (const piece of pieces) {
                while (low < kept.length && kept[low].start < piece.start) low++;
                kept.splice(low, 0, piece);
                low++;
            }
        }

        return kept.sort((a, b) => a.start - b.start || a.end - b.end);
    }

    provideSemanticTokens(document) {
        if (!this.config.parser) return undefined;
        try {
            return new vscode.SemanticTokens(new Uint32Array(this.tokens(document)));
        }
        catch (error) {
            log("ERROR while computing the semantic tokens of '" + document.uri.toString() + "': " + error);
            return new vscode.SemanticTokens(new Uint32Array(0));
        }
    }

    // > hover

    // The node the document was parsed into, and where the cursor is in it.
    state_at(document, position) {
        const uri = document.uri.toString();
        let state = this.states.get(uri);
        if (state === undefined) {
            // the document was not parsed yet: parse it once, then answer
            // every request from the tree kept in memory
            this.open(document);
            state = this.states.get(uri);
            if (state === undefined || state.root === null) return null;
        }

        const byte = state.offsets.byteOf(position);
        let best = null;
        for (const node of state.nodes) {
            if (node.start < 0 || byte < node.start || byte >= node.end) continue;
            if (best === null || (node.end - node.start) <= (best.end - best.start)) best = node;
        }
        if (best === null || best.start >= best.end) return null;
        return { state: state, node: best };
    }

    /*
        A reference points at the node it resolved to, so following it is a
        matter of asking the tree: the declaration is where that node starts.
    */
    provideDefinition(document, position) {
        if (!this.config.ast) return undefined;
        try {
            const at = this.state_at(document, position);
            if (at === null || at.node.ref === null || at.node.ref === undefined) return undefined;
            const start = at.node.ref.start();
            const end = at.node.ref.end();
            return new vscode.Location(document.uri, at.state.offsets.range(start, end));
        }
        catch (error) {
            log("ERROR while resolving the definition of '" + document.uri.toString() + "': " + error);
            return undefined;
        }
    }

    provideHover(document, position) {
        if (!this.config.parser) return undefined;
        try {
            const at = this.state_at(document, position);
            if (at === null) return undefined;

            const state = at.state;
            const best = at.node;
            if (best.tooltip === undefined) best.tooltip = tooltip(state, best);
            return new vscode.Hover(new vscode.MarkdownString(best.tooltip), state.offsets.range(best.start, best.end));
        }
        catch (error) {
            log("ERROR while computing the hover of '" + document.uri.toString() + "': " + error);
            return undefined;
        }
    }

    // > inspection

    /*
        Both trees of a document, as the inspector shows them: the cst always, since
        it is the whole of what a language without an ast is parsed into, and the
        ast when the language declares one. Only the inspector asks for the cst of a
        language that has an ast, so it is parsed here and freed once it is read.
    */
    inspect_data(document) {
        const state = this.stateFor(document);
        if (state === null || state.root === null) return null;

        const errors = [];
        for (const it of state.errors) {
            errors.push({
                code: it.code,
                message: it.message,
                pos: it.start !== undefined ? it.start : it.pos
            });
        }

        let cst = null;
        let ast = null;
        let owned = null;
        try {
            if (this.config.ast) {
                owned = this.module.parseCst(state.text);
                ast = ast_item(state, this.module, state.root, "");
            }
            cst = cst_of(owned === null ? state.root : owned, state);
        }
        catch (error) {
            log("ERROR while reading the trees of '" + document.uri.toString() + "': " + error);
        }
        finally {
            if (owned !== null) owned.delete();
        }

        return {
            file: path.basename(document.uri.fsPath),
            path: document.uri.fsPath,
            language: this.config.id,
            version: state.version,
            kind: state.kind,
            bytes: state.offsets.bytes,
            ast: ast,
            cst: cst,
            errors: errors
        };
    }
}

// > inspector

const SAMPLE_LIMIT = 160;

// The text a node holds, cut to one line, so a row of the tree stays a row
function sample_of(state, start, end) {
    if (start === undefined || end === undefined || end <= start) return "";
    const from = state.offsets.toChar(start);
    const to = state.offsets.toChar(end);
    const value = state.text.substring(from, Math.min(to, from + SAMPLE_LIMIT)).replace(/\s+/g, " ").trim();
    return to - from > SAMPLE_LIMIT ? value + "..." : value;
}

// The cst as the inspector shows it: a group node carries the rule of its parent,
// and the errors of a node are its own
function cst_of(node, state) {
    const item = {
        kind: name_of(node.kind, CST_KINDS) || "CST",
        rule: node.rule,
        term: node.term,
        start: node.start,
        end: node.end,
        sample: sample_of(state, node.start, node.end),
        errors: [],
        children: []
    };

    const list = node.errors();
    const children = node.children();
    try {
        for (let i = 0; i < list.size(); i++) {
            const error = list.get(i);
            item.errors.push({ code: error.code, message: error.message });
        }
        for (let i = 0; i < children.size(); i++) item.children.push(cst_of(children.get(i), state));
    }
    finally {
        list.delete();
        children.delete();
    }
    return item;
}

/*
    The ast of a document as a tree. Every child of a node is held by a prop of it,
    so a row carries the name the gsf gives it: `name`, `body`, `type`... A prop that
    holds a text is a leaf of its own, and a node no prop names keeps its own name.
*/
function ast_item(state, module, node, prop) {
    const item = {
        kind: node.rule(),
        rule: node.rule(),
        prop: prop,
        start: node.start(),
        end: node.end(),
        sample: sample_of(state, node.start(), node.end()),
        errors: [],
        children: []
    };

    // a reference is read by what it names, not by the text it was written with
    if (node.isRef()) {
        const target = node.refTarget();
        item.sample = node.refValue() + (target === null || target === undefined ? "" : " -> " + target.rule());
    }

    const errors = node.errors();
    try {
        for (let i = 0; i < errors.size(); i++) {
            const error = errors.get(i);
            item.errors.push({ code: error.code, message: error.message });
        }
    }
    finally {
        errors.delete();
    }

    const props = node.props();
    const labels = [];
    try {
        for (let i = 0; i < props.size(); i++) {
            const it = props.get(i);
            // a prop that holds many is one entry per item of the map or the list,
            // so each item is named by its key or its index
            const name = prop_name(it.key, it.item);
            if (it.node) labels.push({ name: name, start: it.start, end: it.end });
            else if (it.end > it.start) item.children.push(text_item(state, name, it.start, it.end));
        }
    }
    finally {
        props.delete();
    }

    const children = node.children();
    try {
        for (let i = 0; i < children.size(); i++) {
            const child = children.get(i);
            const start = child.start();
            const end = child.end();

            // the child takes the name of the prop that holds it, when one does
            let name = "";
            for (let j = 0; j < labels.length; j++) {
                if (labels[j].start !== start || labels[j].end !== end) continue;
                name = labels[j].name;
                labels.splice(j, 1);
                break;
            }
            item.children.push(ast_item(state, module, child, name));
        }
    }
    finally {
        children.delete();
    }

    return item;
}

// The name of one item of a prop that holds many: the key of a map entry, or the
// index of a list item, named the way a property of an object is
function prop_name(key, item) {
    if (item === undefined || item === null || item.length === 0) return key;
    return key + "[" + item + "]";
}

// A prop that holds a text, e.g. the `name` of a declaration
function text_item(state, prop, start, end) {
    return {
        kind: "text",
        rule: "",
        prop: prop,
        start: start,
        end: end,
        sample: sample_of(state, start, end),
        errors: [],
        children: []
    };
}

function language_of(document) {
    if (document === undefined || document === null) return null;
    for (const language of languages) {
        if (language.config.id === document.languageId) return language;
    }
    return null;
}

// The panel that shows the trees of one document, kept beside the editor
class Inspector {
    constructor(document) {
        this.uri = document.uri.toString();
        this.document = document;
        this.panel = null;
        this.disposables = [];
        this.closed = false;
    }

    open() {
        this.panel = vscode.window.createWebviewPanel("langmaker.inspect", this.title(), vscode.ViewColumn.Beside, {
            enableScripts: true,
            retainContextWhenHidden: true
        });

        this.disposables.push(this.panel.onDidDispose(() => this.close()));
        this.disposables.push(this.panel.webview.onDidReceiveMessage((message) => this.message(message)));
        this.disposables.push(this.panel.onDidChangeViewState(() => {
            if (this.panel !== null && this.panel.visible) this.update(this.document);
        }));

        this.panel.webview.html = inspect_html(this.panel.webview);
        this.update(this.document);
        log("inspector opened for '" + this.uri + "'");
    }

    title() {
        return "Inspect: " + path.basename(this.document.uri.fsPath);
    }

    // A new parse of the document is what the panel shows, so the trees are sent again
    update(document) {
        if (document !== undefined) this.document = document;
        if (this.panel === null) return;

        const language = language_of(this.document);
        let data = null;
        try {
            data = language === null ? null : language.inspect_data(this.document);
        }
        catch (error) {
            log("ERROR while inspecting '" + this.uri + "': " + error);
        }
        this.panel.webview.postMessage({ type: "tree", data: data }).then(undefined, () => {});
    }

    // A click on a row goes to the text its node holds
    message(message) {
        if (message === undefined || message === null) return;
        if (message.type === "ready") return this.update(this.document);
        if (message.type !== "reveal") return;
        if (typeof message.start !== "number" || typeof message.end !== "number") return;

        const language = language_of(this.document);
        if (language === null) return;
        const state = language.stateFor(this.document);
        if (state === null) return;

        const bytes = state.offsets.bytes;
        const start = Math.max(0, Math.min(message.start, bytes));
        const end = Math.max(start, Math.min(message.end, bytes));
        vscode.window.showTextDocument(this.document, { viewColumn: vscode.ViewColumn.One, preserveFocus: true }).then((editor) => {
            editor.selection = new vscode.Selection(state.offsets.position(start), state.offsets.position(end));
            editor.revealRange(state.offsets.range(start, end), vscode.TextEditorRevealType.InCenterIfOutsideViewport);
        }, () => {});
    }

    // Closing the panel disposes the listeners of the panel, so closing twice is
    // what the first close already did
    close() {
        if (this.closed) return;
        this.closed = true;

        for (const it of this.disposables) it.dispose();
        this.disposables.length = 0;

        const panel = this.panel;
        this.panel = null;
        if (inspector === this) inspector = null;
        if (panel !== null) panel.dispose();
        log("inspector closed for '" + this.uri + "'");
    }
}

let inspector = null;

function inspect() {
    const editor = vscode.window.activeTextEditor;
    if (editor === undefined || language_of(editor.document) === null) {
        return warn("open a file of this language first");
    }
    if (inspector !== null) inspector.close();
    inspector = new Inspector(editor.document);
    inspector.open();
}

function refresh_inspector(document) {
    if (inspector === null) return;
    if (inspector.uri !== document.uri.toString()) return;
    inspector.update(document);
}

function random_nonce() {
    const chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    let out = "";
    for (let i = 0; i < 32; i++) out += chars.charAt(Math.floor(Math.random() * chars.length));
    return out;
}

const INSPECT_STYLE = String.raw`
:root { color-scheme: light dark; }
* { box-sizing: border-box; }
body {
    margin: 0;
    padding: 0 0 32px;
    font-family: var(--vscode-font-family, sans-serif);
    font-size: var(--vscode-font-size, 13px);
    line-height: 1.45;
    color: var(--vscode-foreground);
    background: var(--vscode-editor-background);
}
header {
    position: sticky;
    top: 0;
    z-index: 1;
    display: flex;
    align-items: center;
    gap: 16px;
    padding: 10px 16px;
    background: var(--vscode-editor-background);
    border-bottom: 1px solid var(--vscode-panel-border, rgba(128, 128, 128, 0.35));
}
.heading { display: flex; flex-direction: column; gap: 2px; min-width: 0; }
.file { font-weight: 600; letter-spacing: 0.01em; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
.meta { color: var(--vscode-descriptionForeground); font-size: 11px; }
#filter {
    margin-left: auto;
    width: 220px;
    padding: 4px 8px;
    font-family: inherit;
    font-size: 12px;
    color: var(--vscode-input-foreground);
    background: var(--vscode-input-background);
    border: 1px solid var(--vscode-input-border, transparent);
    border-radius: 4px;
    outline: none;
}
#filter:focus { border-color: var(--vscode-focusBorder); }
.tabs { display: flex; gap: 6px; padding: 10px 16px 0; }
.tab {
    padding: 4px 12px;
    font: inherit;
    font-size: 11px;
    font-weight: 600;
    letter-spacing: 0.06em;
    color: var(--vscode-foreground);
    background: transparent;
    border: 1px solid transparent;
    border-bottom: 2px solid transparent;
    border-radius: 4px 4px 0 0;
    cursor: pointer;
    opacity: 0.7;
}
.tab:hover { background: var(--vscode-toolbar-hoverBackground, rgba(128, 128, 128, 0.15)); opacity: 1; }
.tab.active { color: var(--vscode-textLink-foreground); border-bottom-color: var(--vscode-textLink-foreground); opacity: 1; }
main { padding: 8px 16px 0; }
.empty { color: var(--vscode-descriptionForeground); }
ul { margin: 0; padding-left: 14px; list-style: none; border-left: 1px solid var(--vscode-tree-indentGuidesStroke, rgba(128, 128, 128, 0.25)); }
li > ul { margin-left: 6px; }
li.collapsed > ul { display: none; }
.row { display: flex; align-items: center; gap: 8px; padding: 1px 6px; border-radius: 4px; cursor: pointer; white-space: nowrap; }
.row:hover { background: var(--vscode-list-hoverBackground, rgba(128, 128, 128, 0.12)); }
.caret {
    flex: none;
    width: 0;
    height: 0;
    margin-right: 2px;
    border-top: 4px solid transparent;
    border-bottom: 4px solid transparent;
    border-left: 5px solid var(--vscode-descriptionForeground);
    transform: rotate(90deg);
    transition: transform 90ms ease-in-out;
}
li.collapsed > .row .caret { transform: rotate(0deg); }
.caret.leaf { visibility: hidden; }
.badge {
    flex: none;
    padding: 0 6px;
    font-size: 10px;
    font-weight: 600;
    letter-spacing: 0.04em;
    text-transform: uppercase;
    border: 1px solid currentColor;
    border-radius: 9px;
    opacity: 0.85;
}
.prop {
    flex: none;
    font-family: var(--vscode-editor-font-family, monospace);
    font-size: 11px;
    color: var(--vscode-symbolIcon-propertyForeground, var(--vscode-charts-orange, #d18616));
    opacity: 0.9;
}
.prop::after { content: ":"; opacity: 0.6; }
.badge.rule { color: var(--vscode-charts-purple, #b180d7); }
.badge.literal { color: var(--vscode-charts-green, #89d185); }
.badge.group { color: var(--vscode-charts-blue, #4ea1df); }
.badge.terminal { color: var(--vscode-charts-orange, #d18616); }
.name { font-family: var(--vscode-editor-font-family, monospace); }
.span { color: var(--vscode-descriptionForeground); font-size: 11px; font-family: var(--vscode-editor-font-family, monospace); }
.sample {
    max-width: 62ch;
    padding: 0 4px;
    overflow: hidden;
    text-overflow: ellipsis;
    font-family: var(--vscode-editor-font-family, monospace);
    font-size: 11px;
    font-style: italic;
    color: var(--vscode-descriptionForeground, inherit);
    background: var(--vscode-textCodeBlock-background, rgba(128, 128, 128, 0.1));
    border-radius: 3px;
    opacity: 0.8;
}
.error {
    display: block;
    margin: 2px 0 2px 18px;
    padding: 2px 8px;
    font-size: 11px;
    color: var(--vscode-errorForeground, #f14c4c);
    background: var(--vscode-inputValidation-errorBackground, rgba(241, 76, 76, 0.1));
    border-left: 2px solid var(--vscode-errorForeground, #f14c4c);
    border-radius: 0 3px 3px 0;
}
.hidden { display: none !important; }
`;

const INSPECT_SCRIPT = String.raw`
const api = acquireVsCodeApi();

const file = document.getElementById("file");
const meta = document.getElementById("meta");
const tabs = document.getElementById("tabs");
const tree = document.getElementById("tree");
const filter = document.getElementById("filter");

let data = null;
let current = "ast";

window.addEventListener("message", (event) => {
    const message = event.data;
    if (message === null || message === undefined) return;
    if (message.type !== "tree") return;
    // a new parse keeps the tab the reader was on, when that tree still exists;
    // the first tree of the language is the one a reader wants to see
    const previous = current;
    data = message.data;
    const names = tab_names();
    current = names.indexOf(previous) >= 0 ? previous : names[0];
    render();
});

filter.addEventListener("input", () => apply_filter());

api.postMessage({ type: "ready" });

function tab_names() {
    const names = [];
    if (data !== null && data !== undefined && data.ast !== null && data.ast !== undefined) names.push("ast");
    names.push("cst");
    return names;
}

function render() {
    tabs.innerHTML = "";
    tree.innerHTML = "";

    if (data === null || data === undefined) {
        file.textContent = "Inspect Grammar";
        meta.textContent = "nothing parsed from this document yet";
        return;
    }

    file.textContent = data.file;
    const parts = [data.language, "version " + data.version, data.bytes + " bytes"];
    parts.push(count(data.cst) + " cst nodes");
    if (data.ast !== null && data.ast !== undefined) parts.push(count(data.ast) + " ast nodes");
    parts.push(data.errors.length + (data.errors.length === 1 ? " error" : " errors"));
    meta.textContent = parts.join("  ·  ");

    for (const name of tab_names()) {
        const tab = document.createElement("button");
        tab.className = "tab" + (name === current ? " active" : "");
        tab.textContent = name;
        tab.addEventListener("click", () => {
            current = name;
            render();
        });
        tabs.appendChild(tab);
    }

    const root = current === "ast" ? data.ast : data.cst;
    if (root === null || root === undefined) {
        const empty = document.createElement("p");
        empty.className = "empty";
        empty.textContent = "this language has no " + current + " tree";
        tree.appendChild(empty);
        return;
    }

    const list = document.createElement("ul");
    list.appendChild(item_of(root, current));
    tree.appendChild(list);
    apply_filter();
}

function item_of(node, kind) {
    const li = document.createElement("li");
    const row = document.createElement("div");
    row.className = "row";
    row.dataset.text = (node.prop + " " + node.rule + " " + node.kind + " " + node.sample).toLowerCase();

    const caret = document.createElement("span");
    caret.className = "caret" + (node.children.length === 0 ? " leaf" : "");
    row.appendChild(caret);

    // a node of the ast is what its prop says it is, so the name of the prop comes
    // first; a node of the cst has only the kind it was read as
    if (node.prop !== undefined && node.prop.length > 0) {
        const prop = document.createElement("span");
        prop.className = "prop";
        prop.textContent = node.prop;
        row.appendChild(prop);
    }

    if (kind !== "ast") {
        const badge = document.createElement("span");
        badge.className = "badge " + badge_class(node);
        badge.textContent = node.kind;
        row.appendChild(badge);
    }

    if (node.rule.length > 0) {
        const name = document.createElement("span");
        name.className = "name";
        name.textContent = node.rule;
        row.appendChild(name);
    }

    // the position of a node is what a row of the cst is about; the ast is read by
    // the names of its props, and reveals the text when a row is clicked
    if (kind !== "ast" && node.rule.length > 0) {
        const span = document.createElement("span");
        span.className = "span";
        span.textContent = node.start + ":" + node.end;
        row.appendChild(span);
    }

    if (node.sample.length > 0) {
        const sample = document.createElement("span");
        sample.className = "sample";
        sample.textContent = node.sample;
        row.appendChild(sample);
    }

    row.addEventListener("click", () => api.postMessage({ type: "reveal", start: node.start, end: node.end }));
    caret.addEventListener("click", (event) => {
        event.stopPropagation();
        if (node.children.length === 0) return;
        li.classList.toggle("collapsed");
    });
    li.appendChild(row);

    for (const error of node.errors) {
        const line = document.createElement("span");
        line.className = "error";
        line.textContent = error.code + ": " + error.message;
        li.appendChild(line);
    }

    if (node.children.length > 0) {
        const list = document.createElement("ul");
        for (const child of node.children) list.appendChild(item_of(child, kind));
        li.appendChild(list);
    }
    return li;
}

// The kind a cst node was read as: a literal, a group or a rule
function badge_class(node) {
    if (node.kind === "LITERAL") return "literal";
    if (node.kind === "GROUP") return "group";
    if (node.kind === "RULE") return "rule";
    return "terminal";
}

function count(node) {
    if (node === null || node === undefined) return 0;
    let total = 1;
    for (const child of node.children) total += count(child);
    return total;
}

// A filter hides what does not match, and keeps the parents of what does
function apply_filter() {
    const needle = filter.value.trim().toLowerCase();
    const list = tree.querySelector("ul");
    if (list === null) return;
    for (const li of list.children) filter_of(li, needle);
}

function filter_of(li, needle) {
    const row = li.firstElementChild;
    let keep = needle.length === 0 || row.dataset.text.indexOf(needle) >= 0;

    const list = li.querySelector("ul");
    if (list !== null) {
        for (const child of list.children) {
            if (filter_of(child, needle)) keep = true;
        }
    }

    li.classList.toggle("hidden", !keep);
    return keep;
}
`;

function inspect_html(webview) {
    const nonce = random_nonce();
    const lines = [
        "<!DOCTYPE html>",
        "<html lang=\"en\">",
        "<head>",
        "<meta charset=\"utf-8\">",
        "<meta http-equiv=\"Content-Security-Policy\" content=\"default-src 'none'; style-src " + webview.cspSource + " 'unsafe-inline'; script-src 'nonce-" + nonce + "';\">",
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">",
        "<title>Inspect Grammar</title>",
        "<style>",
        INSPECT_STYLE,
        "</style>",
        "</head>",
        "<body>",
        "<header>",
        "<div class=\"heading\">",
        "<span class=\"file\" id=\"file\">Inspect Grammar</span>",
        "<span class=\"meta\" id=\"meta\"></span>",
        "</div>",
        "<input id=\"filter\" type=\"search\" placeholder=\"Filter rules, kinds and text\" spellcheck=\"false\" autocomplete=\"off\">",
        "</header>",
        "<div class=\"tabs\" id=\"tabs\"></div>",
        "<main id=\"tree\"><p class=\"empty\">Run Inspect Grammar on a file of a supported language to see its trees.</p></main>",
        "<script nonce=\"" + nonce + "\">",
        INSPECT_SCRIPT,
        "</script>",
        "</body>",
        "</html>"
    ];
    return lines.join("\n");
}

const TOOLTIP_LIMIT = 1200;

function trim(text) {
    const value = String(text).replace(/\u001b\[[0-9;]*m/g, "");
    return value.length > TOOLTIP_LIMIT ? value.substring(0, TOOLTIP_LIMIT) + "..." : value;
}

// A node is described by the two trees it belongs to: the cst it was read from and
// the ast node built from it. Both are kept in memory, and the text is built once
// per node, on its first hover. The whole of the text below the name is that node,
// so it needs no caption: a node of a cst says which tree it is in the title.
function tooltip(state, node) {
    const lines = [];
    const name = node.rule !== undefined && node.rule.length > 0 ? node.rule : node.kind;

    if (state.kind === "ast") {
        lines.push("**" + escape(name) + "**");
    }
    else {
        let title = "**[CST]** `" + escape(node.kind) + "`";
        if (node.rule !== undefined && node.rule.length > 0) title += ", rule `" + escape(node.rule) + "`";
        if (node.term !== undefined) title += ", term `" + node.term + "`";
        lines.push(title);
    }

    if (node.ref !== undefined && node.ref !== null) {
        lines.push("Refers to `" + escape(ref_of(node)) + "`");
    }
    // the ast says what a node is; the cst only speaks when there is no ast
    if (node.ast !== undefined && node.ast !== null) {
        lines.push("```\n" + trim(node.ast.toStr()) + "\n```");
    }
    else if (node.cst !== undefined && node.cst !== null) {
        lines.push("```\n" + trim(node.cst.toStr(state.text)) + "\n```");
    }
    return lines.join("\n\n");
}

// A reference points at the node it names: the rule of that node, the prop the
// selector reads, and the text the reference was written with
function ref_of(node) {
    const path = node.ast.refPath().split(".");
    const prop = path.slice(1).join(".");
    const target = node.ref.rule();
    return prop.length === 0 ? target : target + "{" + prop + ":'" + node.ast.refValue() + "'}";
}

function escape(text) {
    return String(text).replace(/[`|]/g, (it) => "\\" + it);
}

function each(event, document, changes) {
    if (document === undefined || document === null) return;
    for (const language of languages) {
        if (document.languageId !== language.config.id) continue;
        if (event === "open") language.open(document);
        else if (event === "change") language.change(document, changes);
        else language.close(document);
    }
}

// The providers and collections of the languages, so that they can be dropped and
// registered again when the languages are restarted
const registrations = [];

async function start(context) {
    for (const config of EXTENSION.languages) {
        const language = new Language(config);
        if (await language.load(context) !== true) continue;
        languages.push(language);

        if (!config.parser) {
            log(config.id + ": no diagnostics, no hover (regex styling only)");
            continue;
        }

        registrations.push(
            vscode.languages.registerHoverProvider(
                { language: config.id },
                { provideHover: (document, position) => language.provideHover(document, position) }
            )
        );

        // a reference points at the node it resolved to, so the editor can jump
        // from it to the declaration it names
        if (config.ast) {
            registrations.push(
                vscode.languages.registerDefinitionProvider(
                    { language: config.id },
                    { provideDefinition: (document, position) => language.provideDefinition(document, position) }
                )
            );
        }

        // the ast nodes are styled by the `semantics` assignments, and a language
        // without an ast is colored by the textmate patterns of `regex` only
        if (language.legend.types.length > 0) {
            registrations.push(
                vscode.languages.registerDocumentSemanticTokensProvider(
                    { language: config.id },
                    {
                        onDidChangeSemanticTokens: language.changed.event,
                        provideDocumentSemanticTokens: (document) => language.provideSemanticTokens(document)
                    },
                    new vscode.SemanticTokensLegend(language.legend.types, language.legend.modifiers)
                )
            );
        }
        else {
            log(config.id + ": no semantic tokens, the style sheet declares no type");
        }
    }
}

function stop() {
    for (const it of registrations) it.dispose();
    registrations.length = 0;
    for (const language of languages) language.dispose();
    languages.length = 0;
}

/*
    The extension has no process of its own to restart: a language is a wasm module
    and the trees the editor keeps, so restarting it means loading the modules again
    and parsing every open document with what came back.
*/
async function restart(context) {
    log(EXTENSION.name + " restarting");
    stop();
    await start(context);
    for (const document of vscode.workspace.textDocuments) each("open", document);
    decorate_all();
    if (inspector !== null) inspector.update(inspector.document);
    log(EXTENSION.name + " restarted");
}

async function activate(context) {
    channel = vscode.window.createOutputChannel(EXTENSION.name);
    context.subscriptions.push(channel);
    log(EXTENSION.name + " activating, " + EXTENSION.languages.length + " languages");

    dim = vscode.window.createTextEditorDecorationType({ opacity: "0.55" });
    await start(context);

    context.subscriptions.push(
        vscode.commands.registerCommand(EXTENSION.id + ".inspect", () => inspect()),
        vscode.commands.registerCommand(EXTENSION.id + ".restart", () => restart(context)),
        vscode.workspace.onDidOpenTextDocument((document) => each("open", document)),
        vscode.workspace.onDidChangeTextDocument((event) => each("change", event.document, event.contentChanges)),
        vscode.workspace.onDidCloseTextDocument((document) => each("close", document)),
        vscode.window.onDidChangeVisibleTextEditors(() => decorate_all())
    );

    for (const document of vscode.workspace.textDocuments) each("open", document);
    decorate_all();

    log(EXTENSION.name + " ready");
}

function deactivate() {
    if (inspector !== null) inspector.close();
    stop();
    if (dim !== null) dim.dispose();
    dim = null;
    if (channel !== null) channel.dispose();
    channel = null;
}

module.exports = { activate, deactivate };
)JS";

    const std::string config = write_config(extension);
    auto&& pos = code.find("__EXTENSION__");
    while (pos != std::string::npos) {
        code.replace(pos, 13, config);
        pos = code.find("__EXTENSION__", pos + config.size());
    }
    return code;
}

/*
    Write
*/

vscode::res_t vscode::write_extension(const vscode::Extension& extension) {
    if (vscode::extension_id(extension.name).size() == 0) {
        return {
            .code = err::Code::VSCODE_INVALID_LANGNAME,
            .files = {}
        };
    }
    if (extension.languages.size() == 0) {
        return {
            .code = err::Code::VSCODE_NO_LANGUAGES,
            .files = {}
        };
    }

    vscode::Files files = {
        { .path = "package.json", .content = write_package(extension) },
        { .path = "extension.js", .content = write_extension_js(extension) }
    };

    for (const auto& language : extension.languages) {
        if (language.grammar.size() > 0) {
            std::ostringstream grammar_path;
            grammar_path << "syntaxes" << '/' << language.name << ".tmLanguage.json";
            files.push_back({ .path = grammar_path.str(), .content = language.grammar });
        }

        if (language.style_json.size() > 0) {
            std::ostringstream style_path;
            style_path << "style" << '/' << language.name << ".lss.json";
            files.push_back({ .path = style_path.str(), .content = language.style_json });
        }
    }

    if (extension.readme.size() > 0) {
        files.push_back({ .path = "README.md", .content = extension.readme });
    }

    files.push_back({ .path = "extension.vsixmanifest", .content = write_manifest(extension) });
    files.push_back({ .path = "[Content_Types].xml", .content = write_content_types() });

    return {
        .code = err::Code::OK,
        .files = files
    };
}

vscode::res_t vscode::write_extension(const std::string& langname, const lss::Schema& style, const std::string& grammar, const std::string& style_json) {
    return vscode::write_extension(vscode::Extension{
        .name = langname,
        .languages = {
            {
                .name = langname,
                .extensions = {"." + langname},
                .ast = true,
                .style = style,
                .style_json = style_json,
                .grammar = grammar
            }
        }
    });
}
