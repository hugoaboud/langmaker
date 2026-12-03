#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include "util/command.h"
#include "syntax/writer.h"
#include "semantics/writer.h"
#include "bundler.h"

/*
    Fixtures
*/

static const std::string WRITER_SYNTAX =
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

static const std::string WRITER_GSF =
    "[Config]:\n"
    "  entries[] = #Entry(entry)\n"
    "  bykey{} = {key} #Entry(entry)\n"
    "  debug? = exists(entry[1])\n"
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
    "  value = value_of()\n"
    "Flag:\n"
    "  raw = text_of()\n"
    "  state = choice({\n"
    "    on: 0\n"
    "    off: 2\n"
    "  })\n"
    "Words:\n"
    "  raw = text_of()\n"
    "  second? = text_of(1.3)\n";

static const std::string CHECK_GSF =
    "[Config]:\n"
    "  entries[] = #Entry(entry)\n"
    "Entry:\n"
    "  key = text_of(key)\n"
    "  number = text_of(number)\n";

static const bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

static const syntax::writer::res_t write_syntax(const std::string& langname, const std::string& def = WRITER_SYNTAX) {
    return syntax::write_parser(langname, def);
}

static const semantics::writer::res_t write_semantics(const std::string& langname, const syntax::Schema& syntax, const std::string& def = WRITER_GSF, const semantics::writer::Config& config = {}) {
    return semantics::write_parser(langname, syntax, def, config);
}

// The runtime of the generated parsers, its paths as wide as the language writes
static void write_runtime(const semantics::writer::res_t& semantics) {
    const uint16_t ast_terms = semantics.schema == nullptr ? 0 : semantics::max_ast_path_terms(*semantics.schema);
    const uint16_t cst_terms = semantics.schema == nullptr ? 0 : semantics::max_selector_terms(*semantics.schema);
    bundle_runtime("tmp/", "tmp/", ast_terms, cst_terms);
}

static int compile(const std::string& langname, const syntax::writer::res_t& syntax, const semantics::writer::res_t& semantics) {

    write_runtime(semantics);
    bundle(langname, syntax, &semantics, "tmp/", "tmp/");

    std::ofstream main_file("tmp/main.cpp");
    main_file << "#include <iostream>" << std::endl;
    main_file << "#include \"" << langname << ".h\"" << std::endl;
    main_file << "int main(int argc, char* argv[]) {" << std::endl;
    main_file << "  auto ast = " << langname << "::build(argv[1]);" << std::endl;
    main_file << "  std::cout << ast.to_str() << std::endl;" << std::endl;
    main_file << "  for (const auto& it : ast.all_errors()) std::cout << it.to_str() << std::endl;" << std::endl;
    main_file << "  return 0;" << std::endl;
    main_file << "}" << std::endl;
    main_file.close();

    std::ostringstream ss;
    ss << "g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/" << langname << ".cpp tmp/runtime.cpp -o tmp/lang";

    auto res = raymii::Command::exec(ss.str());
    std::cout << res.output << std::endl;
    return res.exitstatus;
}

static const std::string run(const std::string& input) {

    std::ostringstream ss;
    ss << "tmp/lang '" << input << "'";

    auto res = raymii::Command::exec(ss.str());
    std::cout << res.output << std::endl;
    return res.output;
}

qb_suite(test_semantics_writer, "semantics > writer", {

    qb_describe("Header", {

        qb_test("Root rule", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.header, "struct Config;"))
            qb_assert(contains(semantics.header, "struct Config : public ASTNode {"))
            qb_assert(contains(semantics.header, "const Config build(std::string input);"))
            qb_assert(contains(semantics.header, "namespace mylang {"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Prop types", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            const auto& header = semantics.header;
            qb_assert(contains(header, "std::vector<mylang::Entry*> entries = {};"))
            qb_assert(contains(header, "std::map<std::string, mylang::Entry*> bykey = {};"))
            qb_assert(contains(header, "bool debug = false;"))
            qb_assert(contains(header, "Text key = {};"))
            qb_assert(contains(header, "int index = 0x0;"))
            qb_assert(contains(header, "mylang::Value value = {};"))
            qb_assert(contains(header, "Text raw = {};"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Choice enum", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.header, "enum class StateEnum { on, off, NONE };"))
            qb_assert(contains(semantics.header, "StateEnum state = StateEnum::NONE;"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Choice enums do not collide", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  state = choice({\n"
                "    on: 0\n"
                "    off: 2\n"
                "  })\n"
                "  kind = choice({\n"
                "    on: 0\n"
                "    off: 2\n"
                "  })\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.header, "enum class StateEnum { on, off, NONE };"))
            qb_assert(contains(semantics.header, "enum class KindEnum { on, off, NONE };"))
            qb_assert(contains(semantics.header, "StateEnum state = StateEnum::NONE;"))
            qb_assert(contains(semantics.header, "KindEnum kind = KindEnum::NONE;"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_CHOICE(Entry, state, Entry::StateEnum, _state_labels, 3,"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_CHOICE(Entry, kind, Entry::KindEnum, _kind_labels, 3,"))
            qb_assert(contains(semantics.cpp, "static const char* const _state_labels[] = { \"on\", \"off\", \"NONE\" };"))
            qb_assert(contains(semantics.cpp, "static const char* const _kind_labels[] = { \"on\", \"off\", \"NONE\" };"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Ruleset", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            // a ruleset is a typedef of a variant, and no node of its own
            qb_assert(contains(semantics.header, "typedef std::variant<Number*, Flag*, Words*> Value;"))
            qb_assert(!contains(semantics.header, "struct Value"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE(mylang::Number, _SMT_P(1, { \"number\", 0 }))"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE(mylang::Flag, _SMT_P(1, { \"flag\", 0 }))"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE(mylang::Words, _SMT_P(1, { \"words\", 0 }))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        // a selector picks the case, so alternatives may share their fields
        qb_test("Ruleset with selectors", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  value = #Value(value)\n"
                "Value<\n"
                " Number: number\n"
                " Flag: flag\n"
                ">\n"
                "Number:\n"
                "  raw = text_of()\n"
                "  first = text_of(0)\n"
                "Flag:\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.header, "typedef std::variant<Number*, Flag*> Value;"))
            qb_assert(!contains(semantics.header, "struct Value"))
            qb_assert(!contains(semantics.cpp, "Value::Value"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE(mylang::Number, _SMT_P(1, { \"number\", 0 }))"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE(mylang::Flag, _SMT_P(1, { \"flag\", 0 }))"))

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto number = run("age : 42\n");
            qb_assert(contains(number, "Number{"))
            qb_assert(contains(number, "raw: '42'"))
            // the rule is built from the node the case selector mapped: `0` is
            // the first digit of the number, not the number the value node holds
            qb_assert(contains(number, "first: '4'"))

            auto flag = run("state : on\n");
            qb_assert(contains(flag, "Flag{"))

            delete syntax.schema;
            delete semantics.schema;
        })

        // a prop holds as many alternatives as its language writes: there is no
        // count it can reach that the parser did not allocate for
        qb_test("A prop with many alternatives", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  text = text_of(0) | text_of(1) | text_of(2) | text_of(3) | text_of(4)\n"
                "  kind = choice({\n"
                "    a: 0\n"
                "    b: 1\n"
                "    c: 2\n"
                "    d: 3\n"
                "    e: 4\n"
                "    f: 5\n"
                "    g: 6\n"
                "    h: 7\n"
                "    i: 8\n"
                "  })\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            // five alternatives, the last of them a path of its own
            qb_assert(contains(semantics.cpp, "_SMT_ALT(_SMT_P(1, { nullptr, 4 }))"))
            // and nine labels, the last of them too
            qb_assert(contains(semantics.cpp, "\"i\""))

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "text: 'age'"))
            qb_assert(contains(out, "kind: a"))

            delete syntax.schema;
            delete semantics.schema;
        })

        // a case that names another ruleset takes the case that one built, so the
        // rules of the inner one are rules of the outer one as well
        qb_test("Ruleset with a ruleset", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  value = #Value(value)\n"
                "Value<\n"
                "  ValueDef: number\n"
                "  Flag: flag\n"
                "  WordsDef(words): word\n"
                ">\n"
                "ValueDef<\n"
                "  Number\n"
                ">\n"
                "WordsDef<\n"
                "  Words\n"
                ">\n"
                "Flag:\n"
                "  raw = text_of()\n"
                "Number:\n"
                "  raw = text_of()\n"
                "Words:\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            // `Value` is written before `ValueDef`, and built after it: a case
            // needs the builder of the ruleset it names
            qb_assert(semantics.cpp.find("_SMT_UNION(mylang::ValueDef,") < semantics.cpp.find("_SMT_UNION(mylang::Value,"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE_UNION(mylang::ValueDef, _SMT_P(1, { \"number\", 0 }))"))
            // the node is mapped before it is handed over, when the case says so
            qb_assert(contains(semantics.cpp, "_SMT_CASE_UNION_CST(mylang::WordsDef, _SMT_P(1, { \"words\", 0 }), _SMT_P(1, { \"word\", 0 }))"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE(mylang::Number, _SMT_P(0))"))

            // the rules of `ValueDef` and `WordsDef` are alternatives of `Value`
            qb_assert(contains(semantics.header, "typedef std::variant<Number*> ValueDef;"))
            qb_assert(contains(semantics.header, "typedef std::variant<Words*> WordsDef;"))
            qb_assert(contains(semantics.header, "typedef std::variant<Number*, Flag*, Words*> Value;"))
            qb_assert(!contains(semantics.header, "std::variant<ValueDef>"))

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto number = run("age : 42\n");
            qb_assert(contains(number, "Number{"))
            qb_assert(contains(number, "raw: '42'"))

            auto flag = run("state : on\n");
            qb_assert(contains(flag, "Flag{"))

            // `WordsDef(words): word` maps the value to its words, and the rule is
            // built from the first word of them
            auto words = run("names : a, b\n");
            qb_assert(contains(words, "Words{"))
            qb_assert(contains(words, "raw: 'a'"))

            delete syntax.schema;
            delete semantics.schema;
        })

        // a case may map the node the ruleset was given before its own selector
        // reads that node
        qb_test("Ruleset with a cst selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  value = #Value(value)\n"
                "Value<\n"
                " Words(words): word\n"
                " Number: number\n"
                " Flag: flag\n"
                ">\n"
                "Words:\n"
                "  raw = text_of()\n"
                "Number:\n"
                "  raw = text_of()\n"
                "Flag:\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            // the case maps the `value` node to its `words` node first, then its
            // own selector reads the first word of it
            qb_assert(contains(semantics.cpp, "_SMT_CASE_CST(mylang::Words, _SMT_P(1, { \"words\", 0 }), _SMT_P(1, { \"word\", 0 }))"))
            qb_assert(contains(semantics.cpp, "_SMT_CASE(mylang::Number, _SMT_P(1, { \"number\", 0 }))"))

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto words = run("names : a, b\n");
            qb_assert(contains(words, "Words{"))
            qb_assert(contains(words, "raw: 'a'"))

            auto number = run("age : 42\n");
            qb_assert(contains(number, "Number{"))
            qb_assert(contains(number, "raw: '42'"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    // the longest selector and the longest reference of a language are what its
    // parsers allocate, so that a path holds what the language reads
    qb_describe("Capacities", {

        const std::string CAPACITY_GSF =
            "[Config]:\n"
            "  entries[] = #Entry(entry)\n"
            "Entry:\n"
            "  key = text_of(key)\n"
            "  deep = text_of(box.inner.leaf.word)\n"
            "  point = ref<Entry.key>(value)\n";

        qb_test("The widest selectors of a language", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto res = write_semantics("mylang", *syntax.schema, CAPACITY_GSF);
            qb_assert_or(res.code == err::Code::OK, {
                delete syntax.schema;
                delete res.schema;
            })

            qb_assert(semantics::max_selector_terms(*res.schema) == 4)
            qb_assert(semantics::max_ast_path_terms(*res.schema) == 2)

            delete syntax.schema;
            delete res.schema;
        })

        // a project ships one of each header, and its parsers lay their paths out
        // in them, so the widest of its languages is what they hold
        qb_test("The runtime holds the paths of the project", {
            std::filesystem::create_directories("tmp/capacity");
            bundle_runtime("tmp/capacity/", "tmp/capacity/", 3, 4);

            std::ifstream ast_file("tmp/capacity/ast.h");
            const std::string ast((std::istreambuf_iterator<char>(ast_file)), std::istreambuf_iterator<char>());
            qb_assert(contains(ast, "#define _AST_PATH_TERMS 3"))

            std::ifstream impl_file("tmp/capacity/semantics/impl.h");
            const std::string impl((std::istreambuf_iterator<char>(impl_file)), std::istreambuf_iterator<char>());
            qb_assert(contains(impl, "#define _SMT_PATH_TERMS 4"))
        })
    })

    qb_describe("References", {

        const std::string REF_GSF =
            "[Config]:\n"
            "  entries[] = #Entry(entry)\n"
            "Entry:\n"
            "  key = text_of(key)\n"
            "  point = ref<Entry.key>(value)\n";

        qb_test("Field", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, REF_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            // a reference is a node of its own, holding the ast selector it names
            qb_assert(contains(semantics.header, "ASTRef* point = nullptr;"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_REF(Entry, point, _SMT_A(2, \"Entry\", \"key\"), _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { \"value\", 0 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Linked to the node it names", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, REF_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            // `age : name` names the entry whose key is `name`
            auto out = run("age : name\nname : age\n");
            qb_assert(contains(out, "ref<Entry.key>('name') -> Entry{key:'name'}"))
            qb_assert(contains(out, "ref<Entry.key>('age') -> Entry{key:'age'}"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Linked across a forest", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, REF_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            write_runtime(semantics);
            bundle("mylang", syntax, &semantics, "tmp/", "tmp/");

            // a tree of its own cannot resolve a name declared in another one
            std::ofstream main_file("tmp/main.cpp");
            main_file << "#include <iostream>" << std::endl;
            main_file << "#include \"mylang.h\"" << std::endl;
            main_file << "int main(int argc, char* argv[]) {" << std::endl;
            main_file << "  auto one = mylang::build(argv[1]);" << std::endl;
            main_file << "  auto two = mylang::build(argv[2]);" << std::endl;
            main_file << "  std::cout << one.to_str() << std::endl;" << std::endl;
            main_file << "  ast::link_refs(one, { &two });" << std::endl;
            main_file << "  std::cout << one.to_str() << std::endl;" << std::endl;
            main_file << "  return 0;" << std::endl;
            main_file << "}" << std::endl;
            main_file.close();

            auto compiled = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/mylang.cpp tmp/runtime.cpp -o tmp/lang");
            qb_assert(compiled.exitstatus == 0)

            auto out = raymii::Command::exec("tmp/lang 'age : name\n' 'name : age\n'").output;
            // the first printing is the tree alone, the second its linking to the forest
            const size_t first = out.find("ref<Entry.key>('name')");
            const size_t linked = out.find("ref<Entry.key>('name') -> Entry{key:'name'}");
            qb_assert(first != std::string::npos)
            qb_assert(linked != std::string::npos)
            qb_assert(first < linked)

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("A name nothing declares is not linked", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, REF_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : zzz\n");
            qb_assert(contains(out, "ref<Entry.key>('zzz')"))
            qb_assert(!contains(out, "-> Entry"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("A list of references", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  points[] = ref<Entry.key>(value)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            // every match is a reference of its own, in the order of the cst
            qb_assert(contains(semantics.header, "std::vector<ASTRef*> points = {};"))

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : name\nname : age\n");
            qb_assert(contains(out, "points: [ref<Entry.key>('name') -> Entry{key:'name'},]"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("A reference needs a prop", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  point = ref<Entry>(value)\n"
            );

            qb_assert(semantics.code == err::Code::GSF_SEMANTICS_ERROR)
            qb_assert(semantics.semantics_error_code == err::Code::GSF_REF_WITHOUT_PROP)
            qb_assert(semantics.errors[0].message() == "The reference 'Entry' needs a prop, as in ref<Type.prop>")

            delete syntax.schema;
            delete semantics.schema;
        })

        // the text an error is about is what the editor draws it on: the reference
        // itself, and no text after it
        qb_test("An unresolved reference is about its own text", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, REF_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            write_runtime(semantics);
            bundle("mylang", syntax, &semantics, "tmp/", "tmp/");

            std::ofstream main_file("tmp/main.cpp");
            main_file << "#include <iostream>" << std::endl;
            main_file << "#include \"mylang.h\"" << std::endl;
            main_file << "int main(int argc, char* argv[]) {" << std::endl;
            main_file << "  const std::string input = argv[1];" << std::endl;
            main_file << "  auto ast = mylang::build(input);" << std::endl;
            main_file << "  for (const auto& it : ast.all_errors()) {" << std::endl;
            main_file << "    std::cout << it.code_str() << ' ' << it.line << ':' << it.column << ' ';" << std::endl;
            main_file << "    std::cout << it.start << ',' << it.end << ' ' << input.substr(it.start, it.end - it.start) << std::endl;" << std::endl;
            main_file << "  }" << std::endl;
            main_file << "  return 0;" << std::endl;
            main_file << "}" << std::endl;
            main_file.close();

            auto compiled = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/mylang.cpp tmp/runtime.cpp -o tmp/lang");
            qb_assert(compiled.exitstatus == 0)

            // the reference is `zzz`, at the column the editor shows it in
            auto out = run("age : zzz\n");
            qb_assert(contains(out, "AST_UNRESOLVED_REF 1:7 6,9 zzz"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("A name nothing declares is an error of the tree", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, REF_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            // linking the tree reports what it could not resolve
            auto out = run("age : zzz\n");
            qb_assert(contains(out, "Unresolved reference 'zzz', no Entry.key is named that"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("Constructor", {

        qb_test("Parent selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_TEXT(Config, raw, _SMT_REQ, _SMT_UNCHECKED, _SMT_ALT(_SMT_P(0)))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Deep selector", {
            const std::string syntax_def =
                "grammar ::= box+\n"
                "box ::= '(' inner ')'\n"
                "inner ::= leaf\n"
                "leaf ::= word\n"
                "word ::= [a-z]+\n";
            auto syntax = write_syntax("mylang", syntax_def);
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  name = text_of(box.inner.leaf.word)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_ALT(_SMT_P(4, { \"box\", 0 }, { \"inner\", 0 }, { \"leaf\", 0 }, { \"word\", 0 }))"))

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("(abc)");
            qb_assert(contains(out, "name: 'abc'"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("List selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_RULE(Config, entries, Entry, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { \"entry\", 0 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Map selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_RULE_MAP(Config, bykey, Entry, _SMT_REQ, _SMT_CHECKED, _SMT_P(1, { \"key\", 0 }), _SMT_ALT(_SMT_P(1, { \"entry\", 0 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Term index selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_VALUE(Entry, index, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 2 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Occurrence selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_BOOL(Config, debug, _SMT_OPT, _SMT_UNCHECKED, _SMT_ALT(_SMT_P(1, { \"entry\", 1 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Path selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, WRITER_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_TEXT(Words, second, _SMT_OPT, _SMT_CHECKED, _SMT_ALT(_SMT_P(2, { nullptr, 1 }, { nullptr, 3 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Choice", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "static const char* const _state_labels[] = { \"on\", \"off\", \"NONE\" };"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_CHOICE(Flag, state, Flag::StateEnum, _state_labels, 3, _SMT_REQ, _SMT_UNCHECKED, _SMT_ALT(_SMT_P(1, { nullptr, 0 })), _SMT_ALT(_SMT_P(1, { nullptr, 2 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Variant", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entry = #Entry(entry[1]) | #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_RULE(Config, entry, Entry, _SMT_REQ, _SMT_CHECKED, _SMT_ALT(_SMT_P(1, { \"entry\", 1 })), _SMT_ALT(_SMT_P(1, { \"entry\", 0 })))"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Shaper", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  summary = #Summary({\n"
                "    label: 0\n"
                "    nested: {\n"
                "      count: 0\n"
                "    }\n"
                "  })\n"
                "Summary:\n"
                "  label = text_of(label)\n"
                "  count = value_of(nested.count)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "static const smt::Shape _shape_1[] = { {\"count\", _SMT_P(1, { nullptr, 0 }), nullptr, 0} };"))
            qb_assert(contains(semantics.cpp, "static const smt::Shape _shape_0[] = { {\"label\", _SMT_P(1, { nullptr, 0 }), nullptr, 0}, {\"nested\", {}, _shape_1, 1} };"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_RULE(Config, summary, Summary, _SMT_REQ, _SMT_UNCHECKED, _SMT_ALT_SHAPE(_SMT_P(0), _shape_0, 2))"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("Destructor and printer", {

        qb_test("Rule props are released", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_ROOT_NODE(Config, _fields_Config)"))
            qb_assert(contains(semantics.cpp, "_SMT_NODE(Entry, _fields_Entry)"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_RULE(Config, entries, Entry,"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_RULE_MAP(Config, bykey, Entry,"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Props are printed", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_FIELD_TEXT(Entry, key,"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_CHOICE(Flag, state, Flag::StateEnum, _state_labels, 3,"))
            qb_assert(contains(semantics.cpp, "static const char* const _state_labels[] = { \"on\", \"off\", \"NONE\" };"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("On error", {

        qb_test("STOP", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, CHECK_GSF);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_NODE(Entry, _fields_Entry)"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_TEXT(Entry, key, _SMT_REQ, _SMT_CHECKED,"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_TEXT(Entry, number, _SMT_REQ, _SMT_CHECKED,"))
            qb_assert(contains(semantics.cpp, "_SMT_FIELD_RULE(Config, entries, Entry, _SMT_REQ, _SMT_CHECKED,"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("FAIL", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, CHECK_GSF, { .on_error = semantics::writer::Config::OnError::FAIL });
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_NODE_FAIL(Entry, _fields_Entry)"))
            qb_assert(contains(semantics.cpp, "_SMT_ROOT_NODE_FAIL(Config, _fields_Config)"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("FAIL compiles", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, WRITER_GSF, { .on_error = semantics::writer::Config::OnError::FAIL });
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "Number{"))
            qb_assert(contains(out, "value: 42"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("CONTINUE", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, CHECK_GSF, { .on_error = semantics::writer::Config::OnError::CONTINUE });
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(!contains(semantics.cpp, "return;"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("CONTINUE tolerates GSF errors", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })

            auto strict = write_semantics("mylang", *syntax.schema, WRITER_GSF + "??\n");
            qb_assert_or(strict.code == err::Code::GSF_SEMANTICS_ERROR, {
                delete syntax.schema;
                delete strict.schema;
            })

            auto lenient = write_semantics("mylang", *syntax.schema, WRITER_GSF + "??\n", { .on_error = semantics::writer::Config::OnError::CONTINUE });
            qb_assert_or(lenient.code == err::Code::OK, {
                delete syntax.schema;
                delete strict.schema;
                delete lenient.schema;
            })
            qb_assert(contains(lenient.header, "struct Config : public ASTNode {"))

            delete syntax.schema;
            delete strict.schema;
            delete lenient.schema;
        })
    })

    qb_describe("Errors", {

        qb_test("GSF syntax error", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, "Config\n");
            qb_assert_or(semantics.code == err::Code::GSF_SEMANTICS_ERROR, {
                delete syntax.schema;
                delete semantics.schema;
            })
            qb_assert(semantics.semantics_error_code == err::Code::GSF_SYNTAX_ERROR)
            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Missing root rule", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, "Entry:\n  key = text_of()\n");
            qb_assert_or(semantics.code == err::Code::GSF_SEMANTICS_ERROR, {
                delete syntax.schema;
                delete semantics.schema;
            })
            qb_assert(semantics.semantics_error_code == err::Code::GSF_NO_ROOT_RULE)

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("Compile", {

        qb_test("text_of and list", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "Config{"))
            qb_assert(contains(out, "key: 'age'"))
            qb_assert(contains(out, "raw: 'age : 42"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("shaped nodes keep their span", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  pair = #Pair({\n"
                "    name: key\n"
                "    value: value\n"
                "  })\n"
                "Pair:\n"
                "  name = text_of(name)\n"
                "  value = text_of(value)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            write_runtime(semantics);
            bundle("mylang", syntax, &semantics, "tmp/", "tmp/");

            std::ofstream main_file("tmp/main.cpp");
            main_file << "#include <iostream>" << std::endl;
            main_file << "#include \"mylang.h\"" << std::endl;
            main_file << "int main(int argc, char* argv[]) {" << std::endl;
            main_file << "  auto ast = mylang::build(argv[1]);" << std::endl;
            main_file << "  for (const auto& it : ast.all_nodes()) {" << std::endl;
            main_file << "    std::cout << it->rule() << ' ' << it->span.start << ':' << it->span.end << std::endl;" << std::endl;
            main_file << "  }" << std::endl;
            main_file << "  return 0;" << std::endl;
            main_file << "}" << std::endl;
            main_file.close();

            auto compiled = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/mylang.cpp tmp/runtime.cpp -o tmp/lang");
            qb_assert(compiled.exitstatus == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "Config 0:9"))
            qb_assert(contains(out, "Entry 0:9"))
            qb_assert(contains(out, "Pair 0:9"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("JSON", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "  bykey{} = {key} #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  index = value_of(2)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            write_runtime(semantics);
            bundle("mylang", syntax, &semantics, "tmp/", "tmp/");

            std::ofstream main_file("tmp/main.cpp");
            main_file << "#include <iostream>" << std::endl;
            main_file << "#include \"mylang.h\"" << std::endl;
            main_file << "int main(int argc, char* argv[]) {" << std::endl;
            main_file << "  auto ast = mylang::build(argv[1]);" << std::endl;
            main_file << "  std::cout << ast.to_json() << std::endl;" << std::endl;
            main_file << "  return ast.has_errors() ? 1 : 0;" << std::endl;
            main_file << "}" << std::endl;
            main_file.close();

            auto compiled = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/mylang.cpp tmp/runtime.cpp -o tmp/lang");
            qb_assert(compiled.exitstatus == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "{\"$\":\"Config\""))
            qb_assert(contains(out, "\"entries\":[{\"$\":\"Entry\""))
            qb_assert(contains(out, "\"bykey\":{\"age\":{\"$\":\"Entry\""))
            qb_assert(contains(out, "\"key\":\"age\""))
            qb_assert(contains(out, "\"index\":"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("value_of and exists", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "  pair = exists(entry[1])\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  index = value_of(2)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "pair: false"))
            qb_assert(contains(out, "index: 0"))

            out = run("age : 42\nage : 7\n");
            qb_assert(contains(out, "pair: true"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("choice", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  state = choice({\n"
                "    flag: 4\n"
                "  })\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("debug : on\n");
            qb_assert(contains(out, "state: flag"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("choice enums do not collide", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  state = choice({\n"
                "    on: 4\n"
                "    off: 6\n"
                "  })\n"
                "  kind = choice({\n"
                "    on: 4\n"
                "    off: 6\n"
                "  })\n"
                "  other = choice({\n"
                "    on: 4\n"
                "    off: 6\n"
                "  })\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("debug : on\n");
            qb_assert(contains(out, "state: on"))
            qb_assert(contains(out, "kind: on"))
            qb_assert(contains(out, "other: on"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("shaper", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  pair = #Pair({\n"
                "    name: key\n"
                "    raw: value\n"
                "  })\n"
                "Pair:\n"
                "  name = text_of(name)\n"
                "  raw = text_of(raw)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "name: 'age'"))
            qb_assert(contains(out, "raw: '42'"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("ruleset", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "Number{"))
            qb_assert(contains(out, "value: 42"))

            out = run("debug : off\n");
            qb_assert(contains(out, "Flag{"))
            qb_assert(contains(out, "state: off"))

            out = run("names : bob, alice\n");
            qb_assert(contains(out, "Words{"))
            qb_assert(contains(out, "raw: 'bob, alice'"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("variant", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  pick = #Entry(entry[1]) | #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "pick: Entry{"))
            qb_assert(contains(out, "key: 'age'"))

            out = run("age : 42\nmax : 7\n");
            qb_assert(contains(out, "key: 'max'"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("map", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\nmax : 7\n");
            qb_assert(contains(out, "bykey: {age: Entry{"))
            qb_assert(contains(out, "max: Entry{"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("comments", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == err::Code::OK, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "// Sandbox.\n"
                "\n"
                "[Config]:  // root\n"
                "  // all entries\n"
                "  entries[] = #Entry(entry)  // trailing\n"
                "Entry:\n"
                "  // the key text\n"
                "  key = text_of(key)\n"
            );
            qb_assert_or(semantics.code == err::Code::OK, {
                delete syntax.schema;
                delete semantics.schema;
            })

            auto status = compile("mylang", syntax, semantics);
            qb_assert(status == 0)

            auto out = run("age : 42\n");
            qb_assert(contains(out, "key: 'age'"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })
})
