#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include "util/command.h"
#include "syntax/writer.h"
#include "semantics/writer.h"
#include "wasm.h"

/*
    Fixtures
*/

static const std::string WASM_SYNTAX =
    "grammar ::= entry+\n"
    "entry ::= key ws ':' ws value eol\n"
    "key ::= word\n"
    "value ::= number | flag | words\n"
    "number ::= [0-9]+\n"
    "flag ::= 'on' | 'off'\n"
    "words ::= word (ws? ',' ws? word)*\n"
    "word ::= letter+\n"
    "letter ::= [a-zA-Z]\n"
    "ws ::= [#x20#x09]+\n"
    "eol ::= ws? [#x0A#x0D#x00]\n";

static const std::string WASM_GSF =
    "[Config]:\n"
    "  entries[] = #Entry(entry)\n"
    "  bykey{} = {key} #Entry(entry)\n"
    "  debug? = exists(entry[1])\n"
    "  tags[] = text_of(entry)\n"
    "Entry:\n"
    "  key = text_of(key)\n"
    "  index = value_of(2)\n"
    "  value = #Value(value)\n"
    "Value<\n"
    "  Number: number\n"
    "  Flag: flag\n"
    "  Words: words\n"
    ">\n"
    "Number:\n"
    "  digits = text_of()\n"
    "Flag:\n"
    "  raw = text_of()\n"
    "  state = choice({\n"
    "    on: 0\n"
    "    off: 2\n"
    "  })\n"
    "Words:\n"
    "  raw = text_of()\n"
    "  second? = text_of(1.3)\n";

// Stub of the emscripten interface, enough to type-check the generated bindings
static const std::string EMSCRIPTEN_BIND_STUB =
    "#pragma once\n"
    "#include <cstddef>\n"
    "#include <string>\n"
    "#include <vector>\n"
    "\n"
    "#define EMSCRIPTEN_BINDINGS(NAME) static void __emscripten_bindings_##NAME()\n"
    "\n"
    "namespace emscripten {\n"
    "\n"
    "struct policy {};\n"
    "inline policy allow_raw_pointers() { return {}; }\n"
    "\n"
    "template <typename T>\n"
    "struct enum_ {\n"
    "  enum_(const char*) {}\n"
    "  enum_& value(const char*, T) { return *this; }\n"
    "};\n"
    "\n"
    "template <typename T>\n"
    "struct value_object {\n"
    "  value_object(const char*) {}\n"
    "  template <typename M> value_object& field(const char*, M T::*) { return *this; }\n"
    "  template <typename M> value_object& field(const char*, M T::*, policy) { return *this; }\n"
    "};\n"
    "\n"
    "template <typename T, typename B = void>\n"
    "struct class_ {\n"
    "  class_(const char*) {}\n"
    "  template <typename M> class_& property(const char*, M T::*) { return *this; }\n"
    "  template <typename F> class_& function(const char*, F) { return *this; }\n"
    "  template <typename F> class_& function(const char*, F, policy) { return *this; }\n"
    "};\n"
    "\n"
    "template <typename T> struct base {};\n"
    "\n"
    "template <typename T> void register_vector(const char*) {}\n"
    "\n"
    "template <typename F> void function(const char*, F) {}\n"
    "template <typename F> void function(const char*, F, policy) {}\n"
    "\n"
    "}\n";

static const bool wasm_contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

// Placeholders used when a fixture fails, so the suite can keep running
static const semantics::writer::res_t wasm_no_semantics() {
    return semantics::writer::res_t{ .code = err::Code::GSF_SEMANTICS_ERROR, .semantics_error_code = err::Code::OK, .schema = nullptr, .header = "", .cpp = "" };
}

static const wasm::res_t wasm_no_module() {
    return wasm::res_t{ .code = err::Code::WASM_NO_ROOT_RULE, .cpp = "", .ts = "" };
}

/*
    Suite
*/

qb_suite(test_wasm_writer, "wasm > writer", {

    auto syntax = syntax::write_parser("wlang", WASM_SYNTAX);
    auto semantics = syntax.schema == nullptr
        ? wasm_no_semantics()
        : semantics::write_parser("wlang", *syntax.schema, WASM_GSF);
    auto module = semantics.schema == nullptr
        ? wasm_no_module()
        : wasm::write_module("wlang", *semantics.schema);

    // Fixtures, reported as a single test each
    qb_describe("Fixtures", {

        qb_test("EBNF", {
            qb_assert(syntax.code == err::Code::OK)
        })

        qb_test("GSF", {
            qb_assert(semantics.code == err::Code::OK)
        })

        qb_test("Module", {
            qb_assert(module.code == err::Code::OK)
        })
    })

    if (module.code != err::Code::OK) {
        delete syntax.schema;
        delete semantics.schema;
        return;
    }

    qb_describe("Bindings", {

        qb_test("CST", {
            qb_assert(wasm_contains(module.cpp, "class_<CSTNode>(\"CSTNode\")"))
            qb_assert(wasm_contains(module.cpp, "enum_<CSTNode::Kind>(\"CSTKind\")"))
            qb_assert(wasm_contains(module.cpp, "value_object<FlatError>(\"FlatError\")"))
            qb_assert(wasm_contains(module.cpp, "register_vector<CSTNode*>(\"CSTNodeVector\")"))
            qb_assert(wasm_contains(module.cpp, ".function(\"children\", &cst_children)"))
            qb_assert(wasm_contains(module.cpp, ".function(\"toJson\", &cst_to_json)"))
        })

        qb_test("AST", {
            qb_assert(wasm_contains(module.cpp, "class_<ASTNode>(\"ASTNode\")"))
            qb_assert(wasm_contains(module.cpp, ".function(\"toStr\", +[](const ASTNode& node) -> std::string { return node.to_str(); })"))
            qb_assert(wasm_contains(module.cpp, ".function(\"toJson\", +[](const ASTNode& node) -> std::string { return node.to_json(); })"))
            qb_assert(wasm_contains(module.cpp, ".function(\"hasErrors\", +[](const ASTNode& node) -> bool { return node.has_errors(); })"))
            qb_assert(wasm_contains(module.cpp, ".function(\"allErrors\", &ast_all_errors)"))
            qb_assert(wasm_contains(module.cpp, "std::vector<FlatError> ast_all_errors(const ASTNode& node)"))
            qb_assert(wasm_contains(module.cpp, ".function(\"refTarget\", +[](const ASTNode& node) -> ASTNode*"))
            qb_assert(wasm_contains(module.cpp, "std::vector<WasmProp> props_of(const ASTNode& node)"))
            // a prop that holds many names each of its items by its key or its index
            qb_assert(wasm_contains(module.cpp, "std::string prop_item(const FlatProp& prop) {"))
            qb_assert(wasm_contains(module.cpp, "return std::to_string(prop.index);"))
            qb_assert(wasm_contains(module.cpp, ".field(\"item\", &WasmProp::item);"))
            qb_assert(wasm_contains(module.cpp, "function(\"propNode\", &prop_node_at, allow_raw_pointers())"))
        })

        qb_test("Rules", {
            qb_assert(wasm_contains(module.cpp, "class_<wlang::Entry, base<ASTNode>>(\"Entry\")"))
            qb_assert(wasm_contains(module.cpp, ".property(\"key\", &wlang::Entry::key)"))
            qb_assert(wasm_contains(module.cpp, ".property(\"index\", &wlang::Entry::index)"))
            // a ruleset is held as it is, so the accessor takes no raw pointer
            qb_assert(wasm_contains(module.cpp, ".function(\"value\", &wlang_entry_value)"))
            qb_assert(wasm_contains(module.cpp, "auto wlang_entry_value(const wlang::Entry& node) { return node.value; }"))
        })

        qb_test("Lists", {
            qb_assert(wasm_contains(module.cpp, ".function(\"entries\", &wlang_config_entries)"))
            qb_assert(wasm_contains(module.cpp, "auto wlang_config_entries(const wlang::Config& node) { return node.entries; }"))
            qb_assert(wasm_contains(module.cpp, "register_vector<wlang::Entry*>(\"EntryVector\")"))
            qb_assert(wasm_contains(module.cpp, ".function(\"tags\", &wlang_config_tags)"))
            qb_assert(wasm_contains(module.cpp, "std::vector<std::string> wlang_config_tags(const wlang::Config& node)"))
            qb_assert(wasm_contains(module.cpp, "register_vector<std::string>(\"StringVector\")"))
        })

        qb_test("Maps", {
            qb_assert(wasm_contains(module.cpp, ".function(\"bykeyKeys\", &wlang_config_bykey_keys)"))
            qb_assert(wasm_contains(module.cpp, ".function(\"bykeyAt\", &wlang_config_bykey_at, allow_raw_pointers())"))
            qb_assert(wasm_contains(module.cpp, "std::vector<std::string> wlang_config_bykey_keys(const wlang::Config& node)"))
            qb_assert(wasm_contains(module.cpp, "wlang::Entry* wlang_config_bykey_at(const wlang::Config& node, const std::string& key)"))
        })

        qb_test("Scalars are properties", {
            qb_assert(wasm_contains(module.cpp, ".property(\"debug\", &wlang::Config::debug)"))
            qb_assert(!wasm_contains(module.cpp, "wlang_config_debug("))
        })

        qb_test("Rulesets", {
            qb_assert(wasm_contains(module.cpp, "class_<wlang::Value>(\"Value\")"))
            qb_assert(!wasm_contains(module.cpp, "base<ASTNode>>(\"Value\")"))
            qb_assert(wasm_contains(module.cpp, ".function(\"kind\", &wlang_value_kind)"))
            qb_assert(wasm_contains(module.cpp, ".function(\"asNumber\", &wlang_value_as_number, allow_raw_pointers())"))
            qb_assert(wasm_contains(module.cpp, "std::string wlang_value_kind(const wlang::Value& node) {"))
            qb_assert(wasm_contains(module.cpp, "switch (node.index()) {"))
            qb_assert(wasm_contains(module.cpp, "case 1: return \"Flag\";"))
        })

        qb_test("Choice enums", {
            qb_assert(wasm_contains(module.cpp, "enum_<wlang::Flag::StateEnum>(\"FlagStateEnum\")"))
            qb_assert(wasm_contains(module.cpp, ".value(\"on\", wlang::Flag::StateEnum::on)"))
            qb_assert(wasm_contains(module.cpp, ".value(\"NONE\", wlang::Flag::StateEnum::NONE);"))
        })

        qb_test("Entry points", {
            qb_assert(wasm_contains(module.cpp, "wlang::Config* parse(const std::string& input) {"))
            qb_assert(wasm_contains(module.cpp, "return new wlang::Config(wlang::build(input));"))
            qb_assert(wasm_contains(module.cpp, "auto* cst = new CSTNode(wlang::parse(input));"))
            qb_assert(wasm_contains(module.cpp, "function(\"parse\", &parse, allow_raw_pointers());"))
            qb_assert(wasm_contains(module.cpp, "function(\"parseCst\", &parse_cst, allow_raw_pointers());"))
        })
    })

    qb_describe("CST-only module", {

        qb_test("bindings", {
            auto cst = wasm::write_cst_module("wlang");
            qb_assert(cst.code == err::Code::OK)
            qb_assert(wasm_contains(cst.cpp, "auto* cst = new CSTNode(wlang::parse(input));"))
            qb_assert(wasm_contains(cst.cpp, "cst_set_parents(*cst);"))
            qb_assert(wasm_contains(cst.cpp, "class_<CSTNode>(\"CSTNode\")"))
            qb_assert(wasm_contains(cst.cpp, "function(\"parseCst\", &parse_cst, allow_raw_pointers());"))
            qb_assert(!wasm_contains(cst.cpp, "class_<ASTNode>"))
            qb_assert(!wasm_contains(cst.cpp, "function(\"parse\","))
            qb_assert(!wasm_contains(cst.cpp, "ASTErrorKind"))
        })

        qb_test("typescript", {
            auto cst = wasm::write_cst_module("wlang");
            qb_assert(wasm_contains(cst.ts, "parseCst(input: string): CSTNode;"))
            qb_assert(!wasm_contains(cst.ts, "parse(input: string):"))
            qb_assert(!wasm_contains(cst.ts, "ASTError"))
        })

        qb_test("AST built from its CST node", {
            auto ast = wasm::write_module("wlang", *semantics.schema, {
                .ast_ns = "wlang_ast",
                .ast_from_cst = true
            });
            qb_assert(ast.code == err::Code::OK)
            qb_assert(wasm_contains(ast.cpp, "CSTNode cst = wlang::parse(input);"))
            qb_assert(wasm_contains(ast.cpp, "auto* ast = new wlang_ast::Config(cst, input);"))
            qb_assert(wasm_contains(ast.cpp, "ast::link_refs(*ast);"))
            qb_assert(wasm_contains(ast.cpp, "class_<wlang_ast::Config, base<ASTNode>>(\"Config\")"))
        })
    })

    qb_describe("Typescript", {

        qb_test("CST", {
            qb_assert(wasm_contains(module.ts, "export enum CSTKind { GRAMMAR = 0, LITERAL = 1, GROUP = 2, RULE = 3 }"))
            qb_assert(wasm_contains(module.ts, "export interface CSTNode {"))
            qb_assert(wasm_contains(module.ts, "children(): Vector<CSTNode>;"))
            qb_assert(wasm_contains(module.ts, "errors(): Vector<CSTError>;"))
            qb_assert(wasm_contains(module.ts, "text(input: string): string;"))
        })

        qb_test("AST", {
            qb_assert(wasm_contains(module.ts, "export interface ASTNode {"))
            qb_assert(wasm_contains(module.ts, "hasErrors(): boolean;"))
            qb_assert(wasm_contains(module.ts, "errors(): Vector<FlatError>;"))
            qb_assert(wasm_contains(module.ts, "props(): Vector<FlatProp>;"))
            qb_assert(wasm_contains(module.ts, "export interface FlatProp {"))
            qb_assert(wasm_contains(module.ts, "item: string;"))
            qb_assert(wasm_contains(module.ts, "refTarget(): ASTNode | null;"))
            qb_assert(wasm_contains(module.ts, "allErrors(): Vector<FlatError>;"))
        })

        qb_test("Rules", {
            qb_assert(wasm_contains(module.ts, "export interface Entry extends ASTNode {"))
            qb_assert(wasm_contains(module.ts, "key: string;"))
            qb_assert(wasm_contains(module.ts, "index: number;"))
            qb_assert(wasm_contains(module.ts, "value(): Value;"))
            qb_assert(wasm_contains(module.ts, "second: string;"))
        })

        qb_test("Lists and maps", {
            qb_assert(wasm_contains(module.ts, "entries(): Vector<Entry>;"))
            qb_assert(wasm_contains(module.ts, "tags(): Vector<string>;"))
            qb_assert(wasm_contains(module.ts, "bykeyKeys(): Vector<string>;"))
            qb_assert(wasm_contains(module.ts, "bykeyAt(key: string): Entry | null;"))
            qb_assert(wasm_contains(module.ts, "debug: boolean;"))
        })

        qb_test("Rulesets and enums", {
            qb_assert(wasm_contains(module.ts, "export interface Value {"))
            qb_assert(!wasm_contains(module.ts, "interface Value extends ASTNode"))
            qb_assert(wasm_contains(module.ts, "kind(): \"Number\" | \"Flag\" | \"Words\" | \"\";"))
            qb_assert(wasm_contains(module.ts, "asNumber(): Number | null;"))
            qb_assert(wasm_contains(module.ts, "export enum FlagStateEnum { on = 0, off = 1, NONE = 2 }"))
            qb_assert(wasm_contains(module.ts, "state: FlagStateEnum;"))
        })

        qb_test("Module", {
            qb_assert(wasm_contains(module.ts, "export interface Wlang {"))
            qb_assert(wasm_contains(module.ts, "parse(input: string): Config;"))
            qb_assert(wasm_contains(module.ts, "parseCst(input: string): CSTNode;"))
            qb_assert(wasm_contains(module.ts, "export default async function load(module: string = \"./wlang.mjs\"): Promise<Wlang> {"))
        })
    })

    qb_describe("References", {

        // a language with a reference prop and a list of references: both hold
        // ast nodes, and the module registers their vector once
        qb_test("A single and a list of references", {
            auto ref_syntax = syntax::write_parser("rlang", WASM_SYNTAX);
            qb_assert_or(ref_syntax.code == err::Code::OK, { delete ref_syntax.schema; })
            auto ref_semantics = semantics::write_parser("rlang", *ref_syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  point = ref<Entry.key>(value)\n"
                "  points[] = ref<Entry.key>(value)\n"
            );
            qb_assert_or(ref_semantics.code == err::Code::OK, {
                delete ref_syntax.schema;
                delete ref_semantics.schema;
            })

            auto ref_module = wasm::write_module("rlang", *ref_semantics.schema);
            qb_assert(ref_module.code == err::Code::OK)

            const std::string& cpp = ref_module.cpp;
            // one registration, however many ref props the language has
            const size_t first = cpp.find("register_vector<ASTNode*>(\"ASTNodeVector\")");
            qb_assert(first != std::string::npos)
            qb_assert(cpp.find("register_vector<ASTNode*>(\"ASTNodeVector\")", first + 1) == std::string::npos)

            qb_assert(wasm_contains(cpp, ".function(\"point\", &rlang_entry_point, allow_raw_pointers())"))
            qb_assert(wasm_contains(cpp, "std::vector<ASTNode*> rlang_entry_points(const rlang::Entry& node)"))
            qb_assert(wasm_contains(ref_module.ts, "points(): Vector<ASTNode>;"))

            delete ref_syntax.schema;
            delete ref_semantics.schema;
        })
    })

    qb_describe("Nested rulesets", {

        // a ruleset whose case names another ruleset holds the rules of that one:
        // it names them, and hands out a node of any of them
        qb_test("Flattened rules", {
            auto nested_syntax = syntax::write_parser("nlang", WASM_SYNTAX);
            qb_assert_or(nested_syntax.code == err::Code::OK, { delete nested_syntax.schema; })
            auto nested_semantics = semantics::write_parser("nlang", *nested_syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  value = #Value(value)\n"
                "Value<\n"
                "  ValueDef: number\n"
                "  Flag: flag\n"
                ">\n"
                "ValueDef<\n"
                "  Number\n"
                ">\n"
                "Flag:\n"
                "  raw = text_of()\n"
                "Number:\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(nested_semantics.code == err::Code::OK, {
                delete nested_syntax.schema;
                delete nested_semantics.schema;
            })

            auto nested_module = wasm::write_module("nlang", *nested_semantics.schema);
            qb_assert(nested_module.code == err::Code::OK)

            qb_assert(wasm_contains(nested_module.cpp, "case 0: return \"Number\";"))
            qb_assert(wasm_contains(nested_module.cpp, "case 1: return \"Flag\";"))
            qb_assert(wasm_contains(nested_module.cpp, "nlang::Number* nlang_value_as_number(const nlang::Value& node) {"))
            // the cases it is bound by are those of the rules it builds, not the
            // ruleset it names: there is no accessor of `ValueDef` to hand out
            qb_assert(wasm_contains(nested_module.cpp, ".function(\"asNumber\", &nlang_value_as_number, allow_raw_pointers())"))
            qb_assert(!wasm_contains(nested_module.cpp, "asValueDef"))
            qb_assert(wasm_contains(nested_module.ts, "kind(): \"Number\" | \"Flag\" | \"\";"))
            qb_assert(wasm_contains(nested_module.ts, "asNumber(): Number | null;"))

            // and the bindings compile against the ruleset they name
            std::filesystem::create_directories("tmp/emscripten");
            std::ofstream stub("tmp/emscripten/bind.h");
            stub << EMSCRIPTEN_BIND_STUB;
            stub.close();

            bundle_runtime("tmp/", "tmp/", semantics::max_ast_path_terms(*nested_semantics.schema), semantics::max_selector_terms(*nested_semantics.schema));
            bundle("nlang", nested_syntax, &nested_semantics, "tmp/", "tmp/");

            std::ofstream cpp("tmp/wasm_nested.cpp");
            cpp << nested_module.cpp;
            cpp.close();

            auto compiled = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/wasm_nested.cpp -fsyntax-only");
            qb_assert(compiled.exitstatus == 0)

            delete nested_syntax.schema;
            delete nested_semantics.schema;
        })
    })

    qb_describe("Compile", {

        qb_test("Bindings", {
            std::filesystem::create_directories("tmp/emscripten");
            std::ofstream stub("tmp/emscripten/bind.h");
            stub << EMSCRIPTEN_BIND_STUB;
            stub.close();

            bundle_runtime("tmp/", "tmp/", semantics::max_ast_path_terms(*semantics.schema), semantics::max_selector_terms(*semantics.schema));
            bundle("wlang", syntax, &semantics, "tmp/", "tmp/");
            std::ofstream cpp("tmp/wasm.cpp");
            cpp << module.cpp;
            cpp.close();

            auto res = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/wasm.cpp -fsyntax-only");
            qb_assert(res.exitstatus == 0)
        })
    })

    delete syntax.schema;
    delete semantics.schema;
})
