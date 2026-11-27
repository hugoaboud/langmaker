#pragma once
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
    "Value<Number, Flag, Words>\n"
    "Number:\n"
    "  digits = text_of(number)\n"
    "  value = value_of(number)\n"
    "Flag:\n"
    "  raw = text_of(flag)\n"
    "  state = choice({\n"
    "    on: 0\n"
    "    off: 2\n"
    "  })\n"
    "Words:\n"
    "  raw = text_of(words)\n"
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

static int compile(const std::string& langname, const syntax::writer::res_t& syntax, const semantics::writer::res_t& semantics) {

    bundle(langname, syntax, semantics, "tmp/", "tmp/");

    std::ofstream main_file("tmp/main.cpp");
    main_file << "#include <iostream>" << std::endl;
    main_file << "#include \"" << langname << ".h\"" << std::endl;
    main_file << "int main(int argc, char* argv[]) {" << std::endl;
    main_file << "  auto ast = " << langname << "::build(argv[1]);" << std::endl;
    main_file << "  std::cout << ast.to_str() << std::endl;" << std::endl;
    main_file << "  return 0;" << std::endl;
    main_file << "}" << std::endl;
    main_file.close();

    std::ostringstream ss;
    ss << "g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/" << langname << ".cpp -o tmp/lang";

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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            const auto& header = semantics.header;
            qb_assert(contains(header, "std::vector<mylang::Entry*> entries = {};"))
            qb_assert(contains(header, "std::map<std::string, mylang::Entry*> bykey = {};"))
            qb_assert(contains(header, "bool debug = false;"))
            qb_assert(contains(header, "std::string key = \"\";"))
            qb_assert(contains(header, "int index = 0x0;"))
            qb_assert(contains(header, "mylang::Value* value = nullptr;"))
            qb_assert(contains(header, "std::string raw = \"\";"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Choice enum", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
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
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.header, "enum class StateEnum { on, off, NONE };"))
            qb_assert(contains(semantics.header, "enum class KindEnum { on, off, NONE };"))
            qb_assert(contains(semantics.header, "StateEnum state = StateEnum::NONE;"))
            qb_assert(contains(semantics.header, "KindEnum kind = KindEnum::NONE;"))
            qb_assert(contains(semantics.cpp, "_state_labels[(size_t) state]"))
            qb_assert(contains(semantics.cpp, "_kind_labels[(size_t) kind]"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Ruleset", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.header, "struct Value : public ASTNode {"))
            qb_assert(contains(semantics.header, "std::variant<Number*, Flag*, Words*> node;"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("Constructor", {

        qb_test("Parent selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "raw = _SMT_TEXT(cst);"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("List selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_EACH(cst, _entries, {\"entry\", 0}) {"))
            qb_assert(contains(semantics.cpp, "entries.push_back(_SMT_RULE(*_entries, Entry));"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Map selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "bykey[_SMT_TEXT(*_bykey, {\"key\", 0})] = _SMT_RULE(*_bykey, Entry);"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Term index selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_SELECT(cst, _index_0, {nullptr, 2})"))
            qb_assert(contains(semantics.cpp, "if (_index_0 != nullptr) index = _SMT_VALUE(*_index_0);"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Occurrence selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_SELECT(cst, _debug_0, {\"entry\", 1})"))
            qb_assert(contains(semantics.cpp, "if (_debug_0 != nullptr) debug = true;"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Path selector", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, WRITER_GSF);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_SELECT(cst, _second_0, {nullptr, 1}, {nullptr, 3})"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Choice", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "state = _SMT_CHOICE(cst, StateEnum, {\"on\", {{nullptr, 0}}, nullptr, 0}, {\"off\", {{nullptr, 2}}, nullptr, 0});"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Variant", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entry = #Entry(entry[1]) | #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
            );
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "_SMT_SELECT(cst, _entry_0, {\"entry\", 1})"))
            qb_assert(contains(semantics.cpp, "if (_entry_0 != nullptr) entry = _SMT_RULE(*_entry_0, Entry);"))
            qb_assert(contains(semantics.cpp, "else {"))
            qb_assert(contains(semantics.cpp, "_SMT_SELECT(cst, _entry_1, {\"entry\", 0})"))
            qb_assert(contains(semantics.cpp, "entry = _SMT_RULE(*_entry_1, Entry);"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Shaper", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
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
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "static const smt::Prop _shaper_0[] = { {\"count\", {{nullptr, 0}}, nullptr, 0} };"))
            qb_assert(contains(semantics.cpp, "summary = _SMT_RULE_SHAPE(cst, Summary, {\"label\", {{nullptr, 0}}, nullptr, 0}, {\"nested\", {}, _shaper_0, 1});"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("Destructor and printer", {

        qb_test("Rule props are released", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "for (const auto& it: entries) delete it;"))
            qb_assert(contains(semantics.cpp, "for (const auto& it: bykey) delete it.second;"))
            qb_assert(contains(semantics.cpp, "delete value;"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Props are printed", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "ss << \"  key: \" << \"'\" << key << \"'\" << std::endl;"))
            qb_assert(contains(semantics.cpp, "ss << \"  state: \" << _state_labels[(size_t) state] << std::endl;"))
            qb_assert(contains(semantics.cpp, "static const char* const _state_labels[] = { \"on\", \"off\", \"NONE\" };"))

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("On error", {

        qb_test("STOP", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, CHECK_GSF);
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(!contains(semantics.cpp, "ASTNode(cst) {\n  if (!("))
            qb_assert(contains(semantics.cpp, "if (!(smt::select(cst, {{\"key\", 0}}) != nullptr)) { ast_error(this->errors, cst.start, \"Entry.key: no match\"); return; }"))
            qb_assert(contains(semantics.cpp, "if (!(smt::select(cst, {{\"number\", 0}}) != nullptr)) { ast_error(this->errors, cst.start, \"Entry.number: no match\"); return; }"))
            qb_assert(contains(semantics.cpp, "if (!(smt::select_all(cst, {{\"entry\", 0}}).size() > 0)) { ast_error(this->errors, cst.start, \"Config.entries: no match\"); return; }"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("FAIL", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, CHECK_GSF, { .on_error = semantics::writer::Config::OnError::FAIL });
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(contains(semantics.cpp, "ASTNode(cst) {\n  if (!("))
            qb_assert(contains(semantics.cpp, " != nullptr && smt::select(cst, {{"))
            qb_assert(contains(semantics.cpp, ")) { ast_error(this->errors, cst.start, \"Entry: required props did not resolve\"); return; }"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("FAIL compiles", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, WRITER_GSF, { .on_error = semantics::writer::Config::OnError::FAIL });
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, CHECK_GSF, { .on_error = semantics::writer::Config::OnError::CONTINUE });
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            qb_assert(!contains(semantics.cpp, "return;"))

            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("CONTINUE tolerates GSF errors", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })

            auto strict = write_semantics("mylang", *syntax.schema, WRITER_GSF + "??\n");
            qb_assert_or(strict.code == semantics::writer::res_t::Code::SEMANTICS_ERROR, {
                delete syntax.schema;
                delete strict.schema;
            })

            auto lenient = write_semantics("mylang", *syntax.schema, WRITER_GSF + "??\n", { .on_error = semantics::writer::Config::OnError::CONTINUE });
            qb_assert_or(lenient.code == semantics::writer::res_t::Code::OK, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, "Config\n");
            qb_assert_or(semantics.code == semantics::writer::res_t::Code::SEMANTICS_ERROR, {
                delete syntax.schema;
                delete semantics.schema;
            })
            qb_assert(semantics.semantics_error_code == semantics::res_t::Code::SYNTAX_ERROR)
            delete syntax.schema;
            delete semantics.schema;
        })

        qb_test("Missing root rule", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema, "Entry:\n  key = text_of()\n");
            qb_assert_or(semantics.code == semantics::writer::res_t::Code::SEMANTICS_ERROR, {
                delete syntax.schema;
                delete semantics.schema;
            })
            qb_assert(semantics.semantics_error_code == semantics::res_t::Code::NO_ROOT_RULE)

            delete syntax.schema;
            delete semantics.schema;
        })
    })

    qb_describe("Compile", {

        qb_test("text_of and list", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  raw = text_of()\n"
            );
            qb_assert_or(semantics.code == 0, {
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

        qb_test("shaped nodes keep their cst", {
            auto syntax = write_syntax("mylang");
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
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
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            bundle("mylang", syntax, semantics, "tmp/", "tmp/");

            std::ofstream main_file("tmp/main.cpp");
            main_file << "#include <iostream>" << std::endl;
            main_file << "#include \"mylang.h\"" << std::endl;
            main_file << "int main(int argc, char* argv[]) {" << std::endl;
            main_file << "  auto ast = mylang::build(argv[1]);" << std::endl;
            main_file << "  for (const auto& it : ast.all_nodes()) {" << std::endl;
            main_file << "    std::cout << it->rule() << ' ' << it->cst->start << ':' << it->cst->end << std::endl;" << std::endl;
            main_file << "  }" << std::endl;
            main_file << "  return 0;" << std::endl;
            main_file << "}" << std::endl;
            main_file.close();

            auto compiled = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/mylang.cpp -o tmp/lang");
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "  bykey{} = {key} #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  index = value_of(2)\n"
            );
            qb_assert_or(semantics.code == 0, {
                delete syntax.schema;
                delete semantics.schema;
            })

            bundle("mylang", syntax, semantics, "tmp/", "tmp/");

            std::ofstream main_file("tmp/main.cpp");
            main_file << "#include <iostream>" << std::endl;
            main_file << "#include \"mylang.h\"" << std::endl;
            main_file << "int main(int argc, char* argv[]) {" << std::endl;
            main_file << "  auto ast = mylang::build(argv[1]);" << std::endl;
            main_file << "  std::cout << ast.to_json() << std::endl;" << std::endl;
            main_file << "  return ast.has_errors() ? 1 : 0;" << std::endl;
            main_file << "}" << std::endl;
            main_file.close();

            auto compiled = raymii::Command::exec("g++ -std=c++20 -Itmp -Iinclude tmp/main.cpp tmp/mylang.cpp -o tmp/lang");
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "  pair = exists(entry[1])\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  index = value_of(2)\n"
            );
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  entries[] = #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
                "  state = choice({\n"
                "    flag: 4\n"
                "  })\n"
            );
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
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
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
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
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema,
                "[Config]:\n"
                "  pick = #Entry(entry[1]) | #Entry(entry)\n"
                "Entry:\n"
                "  key = text_of(key)\n"
            );
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
            auto semantics = write_semantics("mylang", *syntax.schema);
            qb_assert_or(semantics.code == 0, {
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
            qb_assert_or(syntax.code == 0, { delete syntax.schema; })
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
            qb_assert_or(semantics.code == 0, {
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
