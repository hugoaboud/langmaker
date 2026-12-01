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
            if (size > 1) this.extra.push([bytes, size - 1, i]);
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
                errors.push({ kind: "ast", pos: -1, line: error.line, column: error.column, code: error.code, message: error.message });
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
                errors.push({ kind: "cst", pos: error.pos, message: error.message });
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
        log(this.config.id + ": parsed '" + uri + "', " + state.nodes.length + " nodes, " + state.errors.length + " errors, " + (Date.now() - started) + " ms");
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
        this.changed.fire();
        log(this.config.id + ": re-parsed '" + uri + "', " + parsed.nodes.length + " nodes, " + parsed.errors.length + " errors, " + (Date.now() - started) + " ms");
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
    }

    // > diagnostics

    publish(uri, state) {
        const list = [];
        const seen = new Set();
        for (const error of state.errors) {
            const key = error.code + ":" + error.line + ":" + error.column + ":" + error.pos + ":" + error.message;
            if (seen.has(key)) continue;
            seen.add(key);

            const pos = error.pos >= 0 ? error.pos : state.offsets.byteAt(error.line, error.column);
            const start = Math.max(0, Math.min(pos, state.offsets.bytes));
            const end = Math.min(Math.max(state.offsets.lineEnd(start) + 1, start + 1), state.offsets.bytes);
            const severity = error.kind === "semantics" ? vscode.DiagnosticSeverity.Warning : vscode.DiagnosticSeverity.Error;
            const item = new vscode.Diagnostic(state.offsets.range(start, end), error.message, severity);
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
}

const TOOLTIP_LIMIT = 1200;

function trim(text) {
    const value = String(text).replace(/\u001b\[[0-9;]*m/g, "");
    return value.length > TOOLTIP_LIMIT ? value.substring(0, TOOLTIP_LIMIT) + "..." : value;
}

// A node is described by the two trees it belongs to: the cst it was read from and
// the ast node built from it. Both are kept in memory, and the text is built once
// per node, on its first hover.
function tooltip(state, node) {
    const lines = [];
    const name = node.rule !== undefined && node.rule.length > 0 ? node.rule : node.kind;

    if (state.kind === "ast") lines.push("**AST node**: `" + escape(name) + "`");
    else {
        let title = "**CST node**: `" + escape(node.kind) + "`";
        if (node.rule !== undefined && node.rule.length > 0) title += ", rule `" + escape(node.rule) + "`";
        if (node.term !== undefined) title += ", term `" + node.term + "`";
        lines.push(title);
    }

    if (node.ref !== undefined && node.ref !== null) {
        lines.push("Refers to `" + escape(ref_of(node)) + "`");
    }
    // the ast says what a node is; the cst only speaks when there is no ast
    if (node.ast !== undefined && node.ast !== null) {
        lines.push("AST of `" + escape(name) + "`:\n```\n" + trim(node.ast.toStr()) + "\n```");
    }
    else if (node.cst !== undefined && node.cst !== null) {
        lines.push("CST of `" + escape(name) + "`:\n```\n" + trim(node.cst.toStr(state.text)) + "\n```");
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

async function activate(context) {
    channel = vscode.window.createOutputChannel(EXTENSION.name);
    context.subscriptions.push(channel);
    log(EXTENSION.name + " activating, " + EXTENSION.languages.length + " languages");

    for (const config of EXTENSION.languages) {
        const language = new Language(config);
        if (await language.load(context) !== true) continue;
        languages.push(language);

        context.subscriptions.push(language.diagnostics);

        if (!config.parser) {
            log(config.id + ": no diagnostics, no hover (regex styling only)");
            continue;
        }

        context.subscriptions.push(
            vscode.languages.registerHoverProvider(
                { language: config.id },
                { provideHover: (document, position) => language.provideHover(document, position) }
            )
        );

        // a reference points at the node it resolved to, so the editor can jump
        // from it to the declaration it names
        if (config.ast) {
            context.subscriptions.push(
                vscode.languages.registerDefinitionProvider(
                    { language: config.id },
                    { provideDefinition: (document, position) => language.provideDefinition(document, position) }
                )
            );
        }

        // the ast nodes are styled by the `semantics` assignments, and a language
        // without an ast is colored by the textmate patterns of `regex` only
        if (language.legend.types.length > 0) {
            context.subscriptions.push(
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

    context.subscriptions.push(
        vscode.workspace.onDidOpenTextDocument((document) => each("open", document)),
        vscode.workspace.onDidChangeTextDocument((event) => each("change", event.document, event.contentChanges)),
        vscode.workspace.onDidCloseTextDocument((document) => each("close", document))
    );

    for (const document of vscode.workspace.textDocuments) each("open", document);

    log(EXTENSION.name + " ready");
}

function deactivate() {
    for (const language of languages) {
        for (const state of language.states.values()) state.dispose();
        language.states.clear();
        language.diagnostics.dispose();
    }
    languages.length = 0;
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
