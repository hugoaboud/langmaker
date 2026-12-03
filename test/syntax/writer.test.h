#pragma once
#include <fstream>
#include "util/command.h"
#include "syntax/writer.h"

int compile(const std::string& langname, const std::string& header, const std::string& cpp) {

    std::ostringstream header_name;
    header_name << "tmp/" << langname << ".h";
    std::ofstream h_file(header_name.str());
    h_file << "#include \"cst.h\"\n";
    h_file << header;
    h_file.close();

    std::ofstream cpp_file("tmp/lang.cpp");
    cpp_file << cpp;
    cpp_file.close();
    
    std::ostringstream ss;
    ss << "g++ -c tmp/lang.cpp -Iinclude";

    auto res = raymii::Command::exec(ss.str());
    std::cout << res.output << std::endl;
    return res.exitstatus;
}


// Continue mode is about the documents a language is being written in: a mistake
// costs what it covers, it is reported where it happened, and everything after it
// still becomes a tree. The generated parser is compiled and run so the test
// covers the arms the writer chooses, not a hand written copy of them.
static std::string run_parser(const std::string& langname, const std::string& ebnf, const std::string& input) {
    auto parser = syntax::write_parser(langname, ebnf, {
        .on_error = syntax::writer::Config::OnError::CONTINUE,
        .header_path = langname + ".h"
    });
    if (parser.code != err::Code::OK) {
        delete parser.schema;
        return "GRAMMAR ERROR";
    }
    delete parser.schema;

    std::ofstream header_file("tmp/" + langname + ".h");
    header_file << "#include \"cst.h\"\n" << parser.header;
    header_file.close();

    std::ofstream cpp_file("tmp/" + langname + ".cpp");
    cpp_file << parser.cpp;
    cpp_file.close();

    std::ofstream input_file("tmp/" + langname + ".txt");
    input_file << input;
    input_file.close();

    std::ofstream main_file("tmp/" + langname + "_main.cpp");
    main_file << "#include <fstream>\n";
    main_file << "#include <iostream>\n";
    main_file << "#include <sstream>\n";
    main_file << "#include <vector>\n";
    main_file << "#include \"" << langname << ".h\"\n";
    main_file << "int main() {\n";
    main_file << "  std::ifstream file(\"tmp/" << langname << ".txt\");\n";
    main_file << "  std::ostringstream buf;\n";
    main_file << "  buf << file.rdbuf();\n";
    main_file << "  const std::string def = buf.str();\n";
    main_file << "  const CSTNode cst = " << langname << "::parse(def);\n";
    main_file << "  std::vector<CSTError> errors;\n";
    main_file << "  cst.collect_errors(errors);\n";
    main_file << "  std::cout << \"end \" << cst.end << \"/\" << def.size() << std::endl;\n";
    main_file << "  for (const auto& it : errors) std::cout << it.pos << \": \" << it.message() << std::endl;\n";
    main_file << "  return 0;\n";
    main_file << "}\n";
    main_file.close();

    std::ostringstream ss;
    ss << "g++ -std=c++20 -Iinclude -Itmp -o tmp/" << langname << "_run tmp/" << langname << "_main.cpp tmp/" << langname << ".cpp src/syntax/impl.cpp";
    auto res = raymii::Command::exec(ss.str());
    if (res.exitstatus != 0) return "COMPILE ERROR " + res.output;

    std::ostringstream run;
    run << "./tmp/" << langname << "_run";
    return raymii::Command::exec(run.str()).output;
}

qb_suite(test_syntax_writer, "syntax > writer", {

    qb_describe("Compile", {
    
        qb_test("literal term", {
            auto syntax = syntax::write_parser(
                "mylang",
                "grammar ::= 'hello'"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })
    
        qb_test("charmap term", {
            auto syntax = syntax::write_parser(
                "mylang",
                "grammar ::= [abc]"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })
    
        // a charmap that starts with `^` matches what it does not list
        qb_test("negative charmap term", {
            auto syntax = syntax::write_parser(
                "mylang",
                "grammar ::= [^ab]+"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            qb_assert(syntax.cpp.find("!(ch == 97 || ch == 98)") != std::string::npos)
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })

        // a negative charmap refuses what it lists and nothing else, the line
        // ending included: a grammar that ends its lines excludes them itself
        qb_test("negative charmap term with a line ending", {
            auto syntax = syntax::write_parser(
                "mylang",
                "grammar ::= [^ #x0A]+"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            qb_assert(syntax.cpp.find("!(ch == 32 || ch == 10)") != std::string::npos)
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })

        // `\n` writes the byte `#x0A` does, and the escaped brackets are bytes too
        qb_test("escaped charmap term", {
            auto syntax = syntax::write_parser(
                "mylang",
                "grammar ::= [\\n\\]]+"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            qb_assert(syntax.cpp.find("ch == 10 || ch == 93") != std::string::npos)
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })

        qb_test("group term", {
            auto syntax = syntax::write_parser(
                "mylang",
                "grammar ::= ('a' 'b')"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })

        qb_test("or term", {
            auto syntax = syntax::write_parser(
                "mylang",
                "grammar ::= 'a' | 'b'"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })

        qb_test("rule term", {
            auto syntax = syntax::write_parser(
                "mylang",
                "greet ::= 'hello'\ngrammar ::= greet"
            );
            qb_assert_or(syntax.code == err::Code::OK, {
                delete syntax.schema;
            })
            delete syntax.schema;
            auto status = compile("mylang", syntax.header, syntax.cpp);
            qb_assert(status == 0)
        })
    })
    qb_describe("Errors", {

        qb_test("missing grammar rule", {
            auto res = syntax::write_parser("mylang", "rule ::= 'a'\n");
            qb_assert(res.code == err::Code::EBNF_NO_GRAMMAR_RULE)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::AST)
            qb_assert(res.errors[0].message() == "Missing 'grammar' rule")
            delete res.schema;
        })

        qb_test("invalid rule reference", {
            auto res = syntax::write_parser("mylang", "grammar ::= a+\na ::= missing\n");
            qb_assert(res.code == err::Code::EBNF_INVALID_CST_RULE)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::AST)
            qb_assert(res.errors[0].message() == "Invalid CST rule 'missing' referenced by 'a'")
            delete res.schema;
        })

        qb_test("invalid rule reference inside a group", {
            auto res = syntax::write_parser("mylang", "grammar ::= a+\na ::= 'x' (missing | 'y')\n");
            qb_assert(res.code == err::Code::EBNF_INVALID_CST_RULE)
            qb_assert(res.errors[0].message() == "Invalid CST rule 'missing' referenced by 'a'")
            delete res.schema;
        })

        // a rule the parser can reach again without a character having been read
        // has no position to go on from: it would call itself forever
        qb_test("left recursive rule", {
            auto res = syntax::write_parser("mylang", "grammar ::= term\nterm ::= 'a' | term 'b'\n");
            qb_assert(res.code == err::Code::EBNF_LEFT_RECURSION)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].kind == diag::Error::Kind::AST)
            qb_assert(res.errors[0].message() == "Cannot build a parser for syntax rule 'term', it reaches itself without consuming a character")
            delete res.schema;
        })

        // and neither does a rule that reaches itself through another one, which
        // is the shape the calculus of constructions example wrote
        qb_test("left recursion through another rule", {
            auto res = syntax::write_parser("mylang",
                "grammar ::= term\n"
                "term ::= 'a' | 'b' | application\n"
                "application ::= term 'c'\n"
            );
            qb_assert(res.code == err::Code::EBNF_LEFT_RECURSION)
            qb_assert(res.errors.size() == 2)
            qb_assert(res.errors[0].message() == "Cannot build a parser for syntax rule 'application', it reaches itself without consuming a character")
            qb_assert(res.errors[1].message() == "Cannot build a parser for syntax rule 'term', it reaches itself without consuming a character")
            delete res.schema;
        })

        // a term that reads nothing hands the position of the rule to the one
        // after it, so the rule that follows it is reached at the same position
        qb_test("left recursion after a term that reads nothing", {
            auto res = syntax::write_parser("mylang", "grammar ::= term\nterm ::= 'a'? term\n");
            qb_assert(res.code == err::Code::EBNF_LEFT_RECURSION)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].message() == "Cannot build a parser for syntax rule 'term', it reaches itself without consuming a character")
            delete res.schema;
        })

        // a rule that reads a character before it recurses is read as it is
        qb_test("recursion after a term that reads a character", {
            auto res = syntax::write_parser("mylang",
                "grammar ::= term\n"
                "term ::= 'a' | ('b' | 'c') term\n"
            );
            qb_assert(res.code == err::Code::OK)

            auto status = compile("mylang", res.header, res.cpp);
            qb_assert(status == 0)

            delete res.schema;
        })

        qb_test("syntax errors are reported", {
            auto res = syntax::write_parser("mylang", "grammar ::= 'x");
            qb_assert(res.code == err::Code::EBNF_SYNTAX_ERROR)
            qb_assert(res.errors.size() == 1)
            qb_assert(res.errors[0].message() == "Unexpected end of file, the last rule is incomplete")
            delete res.schema;
        })
    })

    qb_describe("Continue mode", {

        // the language below is the shape that broke: declarations that hold a
        // literal or an object, one per line
        const std::string grammar =
            "grammar ::= (decl | eol)*\n"
            "decl ::= 'k' ws* name ws* ':' ws* body eol\n"
            "body ::= literal | object\n"
            "object ::= '{' eol (prop)* ws* '}'\n"
            "prop ::= ws* name ws* ':' ws* body eol\n"
            "literal ::= quote name quote\n"
            "name ::= [a-z]+\n"
            "quote ::= [#x27]\n"
            "ws ::= [#x20]\n"
            "eol ::= [#x0A]\n";

        qb_test("a valid document parses without an error", {
            auto out = run_parser("cont_valid", grammar, "k a: 'x'\nk b: {\n}\n");
            qb_assert(out.find("errors") == std::string::npos)
            qb_assert(out.find("end 18/18") != std::string::npos)
        })

        qb_test("an empty object is not an error", {
            auto out = run_parser("cont_object", grammar, "k a: {\n}\n");
            qb_assert(out.find("end 9/9") != std::string::npos)
            qb_assert(out.find("errors") == std::string::npos)
        })

        qb_test("an unterminated literal is reported once, where it is", {
            auto out = run_parser("cont_literal", grammar, "k a: 'x\n}\n");
            qb_assert(out.find("end 10/10") != std::string::npos)
            qb_assert(out.find("7: quote is required") != std::string::npos)
            // one error, not one per rule that noticed it
            qb_assert(out.find(" is required", out.find(" is required") + 1) == std::string::npos)
        })

        // a negative charmap matches the line ending too, so a repeat over one
        // reads through it and the rule after it finds nothing left: a grammar that
        // ends its lines writes the endings in the charmap it refuses
        qb_test("a negative charmap reads through the line ending", {
            const std::string line = "grammar ::= line+\nline ::= word eol\n";

            // the word read the line ending, so the eol after it finds nothing left
            auto through = run_parser("cont_negative_through", line + "word ::= [^ ]+\neol ::= [#x0A]\n", "ab\n");
            qb_assert(through.find("3: eol is required") != std::string::npos)

            // a word that refuses the endings leaves them to the eol
            auto stopped = run_parser("cont_negative_stopped", line + "word ::= [^ #x0A]+\neol ::= [#x0A]\n", "ab\n");
            qb_assert(stopped.find("end 3/3") != std::string::npos)
            qb_assert(stopped.find("is required") == std::string::npos)
        })

        // `\n` and `#x0A` are the same byte, so a line ending is written either way
        qb_test("an escaped charmap reads the line ending", {
            auto out = run_parser("cont_escaped",
                "grammar ::= line+\n"
                "line ::= word [\\n]\n"
                "word ::= [^\\n]+\n",
                "ab\ncd\n"
            );
            qb_assert(out.find("end 6/6") != std::string::npos)
            qb_assert(out.find("is required") == std::string::npos)
        })

        // a charmap that starts with `^` matches every character it does not list
        qb_test("a charmap that matches what it does not list", {
            auto out = run_parser("cont_negative",
                "grammar ::= line+\n"
                "line ::= word eol\n"
                "word ::= [^#x0A]+\n"
                "eol ::= [#x0A]\n",
                "bc\nd\n"
            );
            qb_assert(out.find("end 5/5") != std::string::npos)
            qb_assert(out.find("is required") == std::string::npos)

            // the characters it lists are the ones it does not read
            auto refused = run_parser("cont_negative_excluded",
                "grammar ::= line+\n"
                "line ::= word eol\n"
                "word ::= [^ab#x0A]+\n"
                "eol ::= [#x0A]\n",
                "ab\n"
            );
            qb_assert(refused.find("end 3/3") != std::string::npos)
            qb_assert(refused.find("0: Unexpected text") != std::string::npos)
        })

        qb_test("the document is read to its end after a mistake", {
            auto out = run_parser("cont_end", grammar, "k a: 'x\nk b: 'y'\n");
            qb_assert(out.find("end 17/17") != std::string::npos)
            // the declaration after the broken one still parses
            qb_assert(out.find("7: quote is required") != std::string::npos)
            qb_assert(out.find(" is required", out.find(" is required") + 1) == std::string::npos)
        })

        // the innermost term that could not be read is what a node reports: the
        // rules that needed a whole line of it say nothing of their own
        qb_test("a literal left open at the end of the file", {
            auto out = run_parser("cont_open_literal", grammar, "k a: 'x");
            qb_assert(out.find("quote is required") != std::string::npos)
            qb_assert(out.find(" is required", out.find(" is required") + 1) == std::string::npos)
        })

        qb_test("a block left open at the end of the file", {
            auto out = run_parser("cont_open_block", grammar, "k b: {\n");
            qb_assert(out.find("end 7/7") != std::string::npos)
            qb_assert(out.find("'}' is required") != std::string::npos)
            qb_assert(out.find(" is required", out.find(" is required") + 1) == std::string::npos)
        })

        qb_test("text no rule reads is reported once, where it starts", {
            auto out = run_parser("cont_unreadable", grammar, "k a: 'x'\n#\n");
            qb_assert(out.find("Unexpected text") != std::string::npos)
            qb_assert(out.find("Unexpected text", out.find("Unexpected text") + 1) == std::string::npos)
        })
    })
})
