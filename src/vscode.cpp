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

static const std::string display_of(const vscode::Language& language) {
    return language.display.size() > 0 ? language.display : capitalize(language.name);
}

static const std::string write_package(const vscode::Extension& extension) {
    const std::string id = vscode::extension_id(extension.name);
    const std::string display = extension.display.size() > 0 ? extension.display : capitalize(extension.name);

    std::ostringstream ss;
    ss << "{" << std::endl;
    ss << "  \"name\": \"" << id << "\"," << std::endl;
    ss << "  \"displayName\": \"" << json_escape(display) << "\"," << std::endl;
    ss << "  \"description\": \"" << json_escape(display) << " language support\"," << std::endl;
    ss << "  \"version\": \"" << VERSION << "\"," << std::endl;
    ss << "  \"publisher\": \"" << id << "\"," << std::endl;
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
    for (size_t i = 0; i < extension.languages.size(); i++) {
        const auto& language = extension.languages[i];
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "      {" << std::endl;
        ss << "        \"language\": \"" << language.name << "\"," << std::endl;
        ss << "        \"scopeName\": \"source." << language.name << "\"," << std::endl;
        ss << "        \"path\": \"./syntaxes/" << language.name << ".tmLanguage.json\"" << std::endl;
        ss << "      }";
    }
    if (extension.languages.size() > 0) ss << std::endl << "    ";
    ss << "]," << std::endl;

    ss << "    \"themes\": [";
    for (size_t i = 0; i < extension.languages.size(); i++) {
        const auto& language = extension.languages[i];
        ss << (i > 0 ? "," : "") << std::endl;
        ss << "      {" << std::endl;
        ss << "        \"label\": \"" << json_escape(display_of(language)) << "\"," << std::endl;
        ss << "        \"uiTheme\": \"vs-dark\"," << std::endl;
        ss << "        \"path\": \"./themes/" << language.name << ".json\"" << std::endl;
        ss << "      }";
    }
    if (extension.languages.size() > 0) ss << std::endl << "    ";
    ss << "]," << std::endl;

    ss << "    \"configurationDefaults\": {" << std::endl;
    ss << "      \"editor.semanticTokenColorCustomizations\": {" << std::endl;
    ss << "        \"rules\": {";
    std::vector<std::string> selectors;
    bool first = true;
    for (const auto& language : extension.languages) {
        for (const auto& rule : lss::semantic_colors(language.style)) {
            bool duplicate = false;
            for (const auto& it : selectors) {
                if (it == rule.selector) {
                    duplicate = true;
                    break;
                }
            }
            if (duplicate) continue;
            selectors.push_back(rule.selector);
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

    std::ostringstream ss;
    ss << "<?xml version=\"1.0\" encoding=\"utf-8\"?>" << std::endl;
    ss << "<PackageManifest Version=\"2.0.0\" xmlns=\"http://schemas.microsoft.com/developer/vsx-schema/2011\">" << std::endl;
    ss << "  <Metadata>" << std::endl;
    ss << "    <Identity Language=\"en-US\" Id=\"" << id << "\" Version=\"" << VERSION << "\" Publisher=\"" << id << "\" />" << std::endl;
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
const AST_ERROR_KINDS = ["syntax", "semantics"];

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
}

class State {
    constructor(version, text, offsets, kind, root, nodes, errors) {
        this.version = version;
        this.text = text;
        this.offsets = offsets;
        this.kind = kind;
        this.root = root;
        this.nodes = nodes;
        this.errors = errors;
    }

    dispose() {
        if (this.root !== null && this.root !== undefined) this.root.delete();
        this.root = null;
        this.nodes = [];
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
                this.collectAstNodes(root, nodes, errors);
            }
            else {
                root = this.module.parseCst(text);
                this.collectCstNodes(root, 0, nodes, errors);
            }
        }
        catch (error) {
            log("ERROR while parsing with '" + this.config.id + "': " + error);
            if (error !== null && error !== undefined && error.stack !== undefined) log(error.stack);
            if (root !== null) root.delete();
            return new State(version, text, offsets, kind, null, [], []);
        }

        return new State(version, text, offsets, kind, root, nodes, errors);
    }

    collectAstNodes(root, nodes, errors) {
        const items = root.nodes();
        try {
            for (let i = 0; i < items.size(); i++) {
                const node = items.get(i);
                const cst = node.cst();
                nodes.push({
                    rule: node.rule(),
                    kind: "AST",
                    start: cst === null ? -1 : cst.start,
                    end: cst === null ? -1 : cst.end,
                    ast: node,
                    cst: cst
                });
            }
        }
        finally {
            items.delete();
        }

        const cst = root.cst();
        if (cst !== null) this.collectCstErrors(cst, errors);

        const list = root.allErrors();
        try {
            for (let i = 0; i < list.size(); i++) {
                const error = list.get(i);
                errors.push({ kind: name_of(error.kind, AST_ERROR_KINDS) || "syntax", pos: error.pos, message: error.message });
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
                errors.push({ kind: "cst", pos: error.pos, message: error.message });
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

    collectCstNodes(node, depth, nodes, errors) {
        nodes.push({
            rule: node.rule,
            kind: name_of(node.kind, CST_KINDS) || "CST",
            term: node.term,
            start: node.start,
            end: node.end,
            depth: depth,
            cst: node
        });

        const children = node.children();
        try {
            for (let i = 0; i < children.size(); i++) this.collectCstNodes(children.get(i), depth + 1, nodes, errors);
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
            const key = error.pos + ":" + error.message;
            if (seen.has(key)) continue;
            seen.add(key);

            const start = Math.max(0, Math.min(error.pos, state.offsets.bytes));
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

    tokens(document) {
        const state = this.stateFor(document);
        if (state === null || state.kind !== "ast") return [];
        const assignments = (this.style !== null && this.style.assignments !== undefined && this.style.assignments.semantics) || {};

        const items = new Map();
        for (const node of state.nodes) {
            if (node.start < 0 || node.end <= node.start) continue;
            const assignment = assignments[node.rule];
            if (assignment === undefined) continue;
            const type = this.legend.types.indexOf(assignment.type);
            // a modifier-only assignment has no token type to attach to
            if (type < 0) continue;
            const start = node.start;
            const end = Math.min(node.end, state.offsets.lineEnd(start));
            if (end <= start) continue;
            const modifiers = assignment.modifiers.reduce((mask, name) => {
                const index = this.legend.modifiers.indexOf(name);
                return index < 0 ? mask : mask | (1 << index);
            }, 0);
            // nodes can share a cst range: keep one type and merge the modifiers
            const key = start + ":" + end;
            const previous = items.get(key);
            if (previous === undefined) items.set(key, { start: start, end: end, type: type, modifiers: modifiers });
            else previous.modifiers |= modifiers;
        }

        const sorted = Array.from(items.values()).sort((a, b) => a.start - b.start || a.end - b.end);
        const data = [];
        let line = 0;
        let char = 0;
        for (const item of sorted) {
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

    provideHover(document, position) {
        if (!this.config.parser) return undefined;
        try {
            const uri = document.uri.toString();
            let state = this.states.get(uri);
            if (state === undefined) {
                // the document was not parsed yet: parse it once, then answer
                // every hover from the tree kept in memory
                this.open(document);
                state = this.states.get(uri);
                if (state === undefined || state.root === null) return undefined;
            }

            const byte = state.offsets.byteOf(position);
            let best = null;
            for (const node of state.nodes) {
                if (node.start < 0 || byte < node.start || byte >= node.end) continue;
                if (best === null || (node.end - node.start) <= (best.end - best.start)) best = node;
            }
            if (best === null || best.start >= best.end) return undefined;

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

    if (node.cst !== undefined && node.cst !== null) {
        lines.push("CST of `" + escape(name) + "`:\n```\n" + trim(node.cst.toStr(state.text)) + "\n```");
    }
    if (node.ast !== undefined && node.ast !== null) {
        lines.push("AST of `" + escape(name) + "`:\n```\n" + trim(node.ast.toStr()) + "\n```");
    }
    return lines.join("\n\n");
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

        if (config.ast && language.legend.types.length > 0) {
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
            log(config.id + ": no semantic tokens (syntax highlighting only)");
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
            .code = vscode::res_t::Code::INVALID_LANGNAME,
            .files = {}
        };
    }
    if (extension.languages.size() == 0) {
        return {
            .code = vscode::res_t::Code::NO_LANGUAGES,
            .files = {}
        };
    }

    vscode::Files files = {
        { .path = "package.json", .content = write_package(extension) },
        { .path = "extension.js", .content = write_extension_js(extension) }
    };

    for (const auto& language : extension.languages) {
        std::ostringstream theme_path;
        theme_path << "themes" << '/' << language.name << ".json";
        files.push_back({ .path = theme_path.str(), .content = language.theme });
    }

    files.push_back({ .path = "extension.vsixmanifest", .content = write_manifest(extension) });
    files.push_back({ .path = "[Content_Types].xml", .content = write_content_types() });

    return {
        .code = vscode::res_t::Code::OK,
        .files = files
    };
}

vscode::res_t vscode::write_extension(const std::string& langname, const lss::Schema& style, const std::string& theme) {
    return vscode::write_extension(vscode::Extension{
        .name = langname,
        .languages = {
            {
                .name = langname,
                .extensions = {"." + langname},
                .ast = true,
                .style = style,
                .theme = theme
            }
        }
    });
}
