#pragma once
#include "lib.h"

#include <filesystem>
#include <string>

using namespace cli_case;

namespace cli_header_case {

    /** The peg of a language of an animal a line, which holds the text of it. */
    const char* const SEMANTIC_PEG = R"ANIMAL(grammar <- animal+
animal <- word eol
word <- [a-z]+
eol <- '\n' / '\0'
)ANIMAL";

    /** The gsf of it: the case an animal is built as is picked by the ast of the node which
        called the ruleset, and not by a selector of the cst of it. */
    const char* const SEMANTIC_GSF = R"ANIMAL([Zoo]:
  animals[] = #Animal(animal)

Animal:
  text = text_of(word)
  type = #Type()

Type{
  BirdType: text == 'bird' and ^* == Zoo
  CatType: (text == 'cat' or text == 'kitten') and $ == Animal
  DogType: text != 'cat'
}

BirdType:
CatType:
DogType:
)ANIMAL";

    /** The program which reads a document with the header of that language, and says the
        case of the ast each animal of it built. */
    const char* const SEMANTIC_READER = R"ANIMAL(#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "zoo.h"

int main(int argc, char* argv[]) {
    std::ifstream file(argv[1], std::ios::binary);
    std::ostringstream held;
    held << file.rdbuf();
    const std::string text = held.str();

    const syntax::res_t read = zoo::parse(text);
    if (!read.ok || read.cst == nullptr) {
        delete read.cst;
        std::cout << "invalid" << std::endl;
        return 1;
    }

    const zoo::Zoo* ast = zoo::build(*read.cst, text);
    delete read.cst;

    // the type of an animal is a ruleset, which a variant of the rules of it holds: the
    // case a node is one of is what the variant says at run time
    for (const auto* one : ast->animals) {
        if (const auto* held = std::get_if<zoo::BirdType*>(&one->type)) std::cout << (*held)->kind_str() << std::endl;
        else if (const auto* held = std::get_if<zoo::CatType*>(&one->type)) std::cout << (*held)->kind_str() << std::endl;
        else if (const auto* held = std::get_if<zoo::DogType*>(&one->type)) std::cout << (*held)->kind_str() << std::endl;
    }

    // a node of an ast owns the nodes it holds, so a tree is deleted at its root
    delete ast;
    return 0;
}
)ANIMAL";

    /** The peg of a language of sums, which is left recursive: a sum is a sum and a number,
        or a number, which is read as the sum which nests to the left. */
    const char* const RECURSIVE_PEG = R"SUM(grammar <- sum eol
sum <- sum ws '+' ws number / number
number <- [0-9]+
ws <- [ \t]*
eol <- '\n' / '\0'
)SUM";

    /** The program which reads a sum with the code of its language and with the terms of it,
        and says what both of them read, and how the sum of it nests. */
    const char* const RECURSIVE_READER = R"SUM(#include <iostream>
#include <string>
#include <vector>

#include "sum.h"

static void collect(const CST::Node& node, std::vector<const CST::Node*>& out) {
    if (node.rule == "sum") out.push_back(&node);
    for (const auto& one : node.children) collect(one, out);
}

int main() {
    const std::string text = "1 + 2 + 3\n";

    const syntax::res_t codes = sum::parse(text);
    const syntax::res_t terms = sum::interpret(text);
    if (codes.cst == nullptr || terms.cst == nullptr) {
        std::cout << "unread" << std::endl;
        return 1;
    }

    std::cout << (codes.ok ? "codes ok" : "codes not ok") << std::endl;
    std::cout << (codes.cst->to_json(text) == terms.cst->to_json(text) ? "same" : "different") << std::endl;

    // the rule of a sum is read again where it is written, so the sum of three numbers is a
    // sum of a sum and a number, and not a sum of a number and a sum
    std::vector<const CST::Node*> sums = {};
    collect(*codes.cst, sums);
    std::cout << "sums " << sums.size() << std::endl;
    for (const auto* one : sums) std::cout << "sum " << one->start << " " << one->end << std::endl;

    delete codes.cst;
    delete terms.cst;
    return 0;
}
)SUM";

    /** The header of a left recursive language, written where the cases keep it, and the
        program which reads a sum with it, built once. */
    inline const Program& recursive_reader() {
        static Program held = {};
        if (!held.path.empty() || !held.error.empty()) return held;

        const std::string folder = folder_of("recursive");
        const std::string peg = written("recursive/sum.peg", RECURSIVE_PEG);
        const std::string header = folder + "/sum.h";

        const Run run = checked(command() + " header " + quote(peg) + " -o " + quote(header));
        if (run.code != 0) {
            held.error = run.err;
            return held;
        }

        const std::string source = (scratch() / "recursive_reader.cpp").string();
        save(source, RECURSIVE_READER);

        const std::string exe = (scratch() / "recursive_reader").string();
        const Run built = build(source, exe, "-I " + quote(folder) + " -I " + quote((root() / "langs").string()));
        if (built.code != 0) {
            held.error = built.err;
            return held;
        }

        held.path = exe;
        return held;
    }

    /** The header of the language, written where the cases keep it, and the program which
        reads a document with it, built once. */
    inline const Program& semantic_reader() {
        static Program held = {};
        if (!held.path.empty() || !held.error.empty()) return held;

        const std::string folder = (scratch() / "semantic").string();
        const std::string peg = written("semantic/zoo.peg", SEMANTIC_PEG);
        const std::string gsf = written("semantic/zoo.gsf", SEMANTIC_GSF);
        const std::string header = folder + "/zoo.h";

        const Run run = checked(command() + " header " + quote(peg) + " " + quote(gsf) + " -o " + quote(header));
        if (run.code != 0) {
            held.error = run.err;
            return held;
        }

        const std::string source = (scratch() / "semantic_reader.cpp").string();
        save(source, SEMANTIC_READER);

        const std::string exe = (scratch() / "semantic_reader").string();
        const std::string with = "-I " + quote(folder)
            + " -I " + quote((root() / "include").string())
            + " -I " + quote((root() / "langs").string());
        const Run built = build(source, exe, with);
        if (built.code != 0) {
            held.error = built.err;
            return held;
        }

        held.path = exe;
        return held;
    }

    /** The program which reads a document with the tables of a gsf, and says the ast of it
        as json, with the name of each rule as the kind of its node. */
    const char* const RUNTIME_READER = R"READER(#define RUNTIME_MODE
#include "langmaker.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "gsf.h"
#include "peg.h"

static std::string load(const char* path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

int main(int argc, char** argv) {
    if (argc < 4) return 1;

    const std::string peg_text = load(argv[1]);
    const std::string gsf_text = load(argv[2]);
    const std::string input = argv[3];

    const syntax::res_t peg_read = peg::parse(peg_text);
    if (!peg_read.ok || peg_read.cst == nullptr) { delete peg_read.cst; return 1; }
    const peg::Grammar* peg_ast = peg::build(*peg_read.cst, peg_text);
    delete peg_read.cst;
    syntax::Compiled syntax_compiled = syntax::compile(*peg_ast, peg_text);
    delete peg_ast;
    if (!syntax_compiled.ok) return 1;

    const syntax::res_t gsf_read = gsf::parse(gsf_text);
    if (!gsf_read.ok || gsf_read.cst == nullptr) { delete gsf_read.cst; return 1; }
    const gsf::Grammar* gsf_ast = gsf::build(*gsf_read.cst, gsf_text);
    delete gsf_read.cst;
    semantics::Compiled semantics_compiled(*gsf_ast, gsf_text);
    delete gsf_ast;
    const semantics::Grammar& semantics_grammar = semantics_compiled;

    const syntax::res_t read = syntax::parse(syntax_compiled, input);
    if (!read.ok || read.cst == nullptr) { delete read.cst; return 1; }
    const semantics::res_t built = semantics::parse(semantics_grammar, *read.cst, input);
    delete read.cst;
    if (built.ast == nullptr) return 1;

    std::vector<const char*> kinds = {};
    for (uint32_t at = 0; at < semantics_grammar.rule_count; at++) kinds.push_back(semantics_grammar.rules[at].name);
    std::cout << built.ast->to_json(input, kinds.data(), kinds.size()) << std::endl;
    delete built.ast;
    return 0;
}
)READER";

    /** The program which reads a document with the header of a language, and says the ast
        of it as json. */
    const char* const GENERATED_READER = R"READER(#include <iostream>
#include <string>
#include "lang.h"

int main(int argc, char** argv) {
    const std::string input = argc > 1 ? argv[1] : "";
    const syntax::res_t read = lang::parse(input);
    if (!read.ok || read.cst == nullptr) { delete read.cst; return 1; }
    const auto* ast = lang::build(*read.cst, input);
    delete read.cst;
    std::cout << ast->to_json(input) << std::endl;
    delete ast;
    return 0;
}
)READER";

    /** The parser of a gsf at run time, built once from the core of the project. */
    inline const Program& runtime_reader() {
        static Program held = {};
        if (!held.path.empty() || !held.error.empty()) return held;

        const std::string source = (scratch() / "runtime_reader.cpp").string();
        save(source, RUNTIME_READER);

        const std::string exe = (scratch() / "runtime_reader").string();
        const std::string with = "-I " + quote((root() / "include").string())
            + " -I " + quote((root() / "langs").string());
        const Run built = build(source, exe, with);
        if (built.code != 0) held.error = built.err;
        else held.path = exe;
        return held;
    }

    /** The ast of a document, as the parser of the gsf written at run time says it, and as
        the parser the cli writes of it says it. */
    struct Asts {
        Run runtime = {};
        Run generated = {};
    };

    /** Reads a document with the tables of a gsf, and with the parser written of it. */
    inline Asts asts(
        const std::string& name,
        const std::string& peg,
        const std::string& gsf,
        const std::string& text
    ) {
        Asts out = {};

        const std::string folder = (scratch() / ("gsf_" + name)).string();
        const std::string peg_path = folder + "/lang.peg";
        const std::string gsf_path = folder + "/lang.gsf";
        const std::string header = folder + "/lang.h";
        save(peg_path, peg);
        save(gsf_path, gsf);

        const Program& runtime = runtime_reader();
        if (runtime.path.empty()) {
            out.runtime.code = 1;
            out.runtime.err = runtime.error;
            out.generated.code = 1;
            out.generated.err = runtime.error;
            return out;
        }
        out.runtime = checked(quote(runtime.path) + " " + quote(peg_path) + " " + quote(gsf_path) + " " + quote(text));

        const Run written = checked(command() + " header " + quote(peg_path) + " " + quote(gsf_path) + " -o " + quote(header));
        if (written.code != 0) {
            out.generated = written;
            return out;
        }

        const std::string source = folder + "/reader.cpp";
        const std::string exe = folder + "/reader";
        save(source, GENERATED_READER);

        const std::string with = "-I " + quote(folder)
            + " -I " + quote((root() / "include").string())
            + " -I " + quote((root() / "langs").string());
        const Run built = build(source, exe, with);
        if (built.code != 0) {
            out.generated = built;
            return out;
        }
        out.generated = checked(quote(exe) + " " + quote(text));
        return out;
    }

    /** Whether both parsers read the document, and say the same ast of it. */
    inline bool same_ast(const Asts& asts) {
        return asts.runtime.code == 0 && asts.generated.code == 0 && asts.runtime.out == asts.generated.out;
    }
}

using namespace cli_header_case;

qb_suite(cli_header, "cli > header", {

    qb_describe("The parser of a language", {

        qb_test("the header of a language is written where it is asked for", {
            const Run run = write_header("plain");

            qb_assert(run.code == 0)
            // a command which writes a parser says nothing, and writes one file
            qb_assert(run.err.empty())
            qb_assert(says(run.out, "zoo.h"))

            const std::string code = load((scratch() / "plain" / "zoo.h").string());
            qb_assert(code.empty() == false)
            qb_assert(says(code, "namespace zoo {"))
            qb_assert(says(code, "struct Animal : Node {"))
            // a header which is not asked to hold the core reads the one of the project
            qb_assert(says(code, "#include \"langmaker.h\""))
        })

        qb_test("the header of a language is written beside its peg by default", {
            // the peg of the example is copied, so the header it writes is no file of the
            // project: what a command writes is written where the language is
            const std::string peg = (scratch() / "beside" / "zoo.peg").string();
            save(peg, load(example("zoo.peg")));

            const Run run = checked(command() + " header " + quote(peg));

            qb_assert(run.code == 0)
            qb_assert(std::filesystem::exists(scratch() / "beside" / "zoo.h"))
        })

        qb_test("a language with no gsf is written as a parser of its syntax only", {
            const Run run = write_header("syntax", false, true);

            qb_assert(run.code == 0)

            const std::string code = load((scratch() / "syntax" / "zoo.h").string());
            qb_assert(says(code, "namespace zoo {"))
            // the syntax of a language holds no ast, so no node of a gsf is written of it
            qb_assert(says(code, "struct Animal : Node {") == false)
        })

        qb_test("the core is written inside the header when it is asked to", {
            const Run run = write_header("embedded", true);

            qb_assert(run.code == 0)

            const std::string code = load((scratch() / "embedded" / "zoo.h").string());
            qb_assert(says(code, "struct Animal : Node {"))
            // a header which holds the core includes nothing beside the standard library
            qb_assert(says(code, "#include \"langmaker.h\"") == false)
            qb_assert(says(code, "namespace langmaker {"))
        })

        qb_test("the folder of a header is made as it goes", {
            const Run run = shell(
                command() + " header " + quote(example("zoo.peg")) + " " + quote(example("zoo.gsf"))
                + " -o " + quote((scratch() / "deep" / "one" / "two").string())
            );

            qb_assert(run.code == 0)
            qb_assert(std::filesystem::exists(scratch() / "deep" / "one" / "two" / "zoo.h"))
        })
    })

    qb_describe("The header the cli wrote", {

        qb_test("reads a document of its language", {
            qb_assert(write_header("plain").code == 0)

            const Program& plain = reader(false);
            qb_assert_or(plain.path.empty() == false, std::cout << plain.error;)

            const Run run = checked(quote(plain.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            // `catdog` holds the two animals of the example, one after the other
            qb_assert(says(run.out, "animals 2"))
            qb_assert(says(run.out, "cat"))
            qb_assert(says(run.out, "dog"))
        })

        qb_test("reads it with the core inside it, and nothing beside it", {
            qb_assert(write_header("embedded", true).code == 0)

            const Program& embedded = reader(true);
            qb_assert_or(embedded.path.empty() == false, std::cout << embedded.error;)

            const Run run = checked(quote(embedded.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "animals 2"))
        })

        qb_test("reads a document with the case a semantic ruleset picks", {
            const Program& semantic = semantic_reader();
            qb_assert_or(semantic.path.empty() == false, std::cout << semantic.error;)

            // the cases are read in the order they are written, and the comparisons of one
            // from left to right: `bird` is the first, `kitten` and `cat` the second, and
            // `dog` the third, which is the one left for what no case above it holds
            const std::string animals = document("animals.txt", "bird\nkitten\ncat\ndog\n");
            const Run run = checked(quote(semantic.path) + " " + quote(animals));
            qb_assert_or(run.code == 0, std::cout << run.err;)
            qb_assert(run.out == "BirdType\nCatType\nCatType\nDogType\n")
        })

        qb_test("refuses a document which is not of its language", {
            const Program& plain = reader(false);
            qb_assert_or(plain.path.empty() == false, std::cout << plain.error;)

            const Run run = checked(quote(plain.path) + " " + quote(document("bird.txt", "bird")));
            // a parser says it read nothing, and says nothing of an ast it did not build
            qb_assert(run.code == 1)
            qb_assert(says(run.out, "invalid"))
            qb_assert(says(run.out, "animals") == false)
        })
    })

    qb_describe("The parser of a gsf", {

        qb_test("a ruleset applies its inner selector to the node its outer selector read", {
            // the case maps `inner` of the shape, and reads `square` of that node: a case
            // which read `square` of the shape would read nothing at all
            const std::string peg = R"PEG(grammar <- shape
shape <- 'a' inner
inner <- 'b' square
square <- 'c'
)PEG";
            const std::string gsf = R"GSF([Root]:
  node = #Outer(shape)

Outer<
  Leaf(inner): square
>

Leaf:
)GSF";

            const Asts read = asts("ruleset", peg, gsf, "abc");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)
            qb_assert(says(read.runtime.out, "\"kind\":\"Leaf\",\"start\":2,\"end\":3"))
            qb_assert(says(read.generated.out, "\"kind\":\"Leaf\",\"start\":2,\"end\":3"))
        })

        qb_test("a nested ruleset builds the node its case read, and no other", {
            // the outer case builds `Inner` from the square, and `Inner` reads its own node:
            // the node it is handed is the square, which starts after the shape it was in
            const std::string peg = R"PEG(grammar <- shape
shape <- 'a' inner
inner <- 'b' square
square <- 'c'
)PEG";
            const std::string gsf = R"GSF([Root]:
  node = #Outer(shape)

Outer<
  Inner(inner): square
>

Inner<
  Leaf: $
>

Leaf:
)GSF";

            const Asts read = asts("nested-ruleset", peg, gsf, "abc");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)
            qb_assert(says(read.runtime.out, "\"kind\":\"Leaf\",\"start\":2,\"end\":3"))
            qb_assert(says(read.generated.out, "\"kind\":\"Leaf\",\"start\":2,\"end\":3"))
        })

        qb_test("a shaper picks the branch of the node it reads", {
            const std::string peg = R"PEG(grammar <- literal / charmap
literal <- 'word'
charmap <- '[a]'
)PEG";
            const std::string gsf = R"GSF([Root]:
  kind = enum({literals: literal charmap: charmap})
)GSF";

            const Asts literal = asts("shaper-literal", peg, gsf, "word");
            qb_assert_or(same_ast(literal), std::cout << literal.runtime.err << literal.generated.err;)
            qb_assert(says(literal.runtime.out, "\"kind\":\"literals\""))
            qb_assert(says(literal.generated.out, "\"kind\":\"literals\""))

            const Asts charmap = asts("shaper-charmap", peg, gsf, "[a]");
            qb_assert_or(same_ast(charmap), std::cout << charmap.runtime.err << charmap.generated.err;)
            qb_assert(says(charmap.runtime.out, "\"kind\":\"charmap\""))
            qb_assert(says(charmap.generated.out, "\"kind\":\"charmap\""))
        })

        qb_test("a selector and a text transform read the same node of both parsers", {
            const std::string peg = R"PEG(grammar <- pair
pair <- left right
left <- 'l'
right <- 'r'
)PEG";
            const std::string gsf = R"GSF([Root]:
  value = text_of(pair.right)
)GSF";

            const Asts read = asts("selector", peg, gsf, "lr");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)
            qb_assert(says(read.runtime.out, "\"value\":{\"kind\":\"text\",\"start\":1,\"end\":2,\"text\":\"r\"}"))
            qb_assert(says(read.generated.out, "\"value\":{\"kind\":\"text\",\"start\":1,\"end\":2,\"text\":\"r\"}"))
        })

        qb_test("a prop of a list of nodes reads every node its selector reads", {
            const std::string peg = R"PEG(grammar <- item+
item <- [a-z]
)PEG";
            const std::string gsf = R"GSF([Root]:
  items[] = #Item(item)
Item:
  text = text_of()
)GSF";

            const Asts read = asts("list", peg, gsf, "ab");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)
            qb_assert(says(read.runtime.out, "\"items\":[{"))
            qb_assert(says(read.generated.out, "\"items\":[{"))
            qb_assert(says(read.runtime.out, "\"text\":\"b\""))
            qb_assert(says(read.generated.out, "\"text\":\"b\""))
        })

        qb_test("a prop of a list of values holds the values, and not the rule of one", {
            const std::string peg = R"PEG(grammar <- item+
item <- name ','
name <- [a-z]
)PEG";
            const std::string gsf = R"GSF([Root]:
  names[] = text_of(item.name)
)GSF";

            const Asts read = asts("values", peg, gsf, "a,b,");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)
            for (const std::string& out : { read.runtime.out, read.generated.out }) {
                qb_assert(says(out, "\"names\":[{"))
                qb_assert(says(out, "\"text\":\"a\""))
                qb_assert(says(out, "\"text\":\"b\""))
            }
        })

        qb_test("a prop of a list reads every alternative of its selector", {
            // the second term of the grammar holds a value of its own, which the first
            // alternative of the selector of the list does not read
            const std::string peg = R"PEG(grammar <- value+ block*
block <- '(' value ')'
value <- [a-z]
)PEG";
            const std::string gsf = R"GSF([Root]:
  values[] = #Value(value / block.value)
Value:
  text = text_of()
)GSF";

            const Asts read = asts("alternatives", peg, gsf, "ab(c)");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)

            // both alternatives are read, and what they read is held in the order of the cst
            for (const std::string& out : { read.runtime.out, read.generated.out }) {
                const size_t a = out.find("\"text\":\"a\"");
                const size_t b = out.find("\"text\":\"b\"");
                const size_t c = out.find("\"text\":\"c\"");
                qb_assert(a != std::string::npos)
                qb_assert(b != std::string::npos)
                qb_assert(c != std::string::npos)
                qb_assert(a < b && b < c)
            }
        })

        qb_test("a prop of a map of values holds the values by their keys", {
            const std::string peg = R"PEG(grammar <- item+
item <- name ','
name <- [a-z]
)PEG";
            const std::string gsf = R"GSF([Root]:
  names{$} = text_of(item.name)
)GSF";

            const Asts read = asts("value-map", peg, gsf, "a,b,");
            qb_assert_or(read.runtime.code == 0, std::cout << read.runtime.err;)
            qb_assert_or(read.generated.code == 0, std::cout << read.generated.err;)
            for (const std::string& out : { read.runtime.out, read.generated.out }) {
                qb_assert(says(out, "\"a\":{"))
                qb_assert(says(out, "\"b\":{"))
                qb_assert(says(out, "\"text\":\"a\""))
                qb_assert(says(out, "\"text\":\"b\""))
            }
        })

        qb_test("a prop of a map of nodes keys each node by its selector", {
            // the key is `name` of each item, and not the whole item, which also holds `:`
            const std::string peg = R"PEG(grammar <- item+
item <- name ':'
name <- [a-z]
)PEG";
            const std::string gsf = R"GSF([Root]:
  items{name} = #Item(item)
Item:
  name = text_of()
)GSF";

            const Asts read = asts("map", peg, gsf, "a:b:");
            qb_assert_or(read.runtime.code == 0, std::cout << read.runtime.err;)
            qb_assert_or(read.generated.code == 0, std::cout << read.generated.err;)
            for (const char* key : { "\"a\":{", "\"b\":{" }) {
                qb_assert(says(read.runtime.out, key))
                qb_assert(says(read.generated.out, key))
            }
        })

        qb_test("a prop which may hold nothing holds the node only when it reads one", {
            const std::string peg = R"PEG(grammar <- a b?
a <- 'a'
b <- 'b'
)PEG";
            const std::string gsf = R"GSF([Root]:
  b_text? = text_of(b)
)GSF";

            const Asts missing = asts("optional-missing", peg, gsf, "a");
            qb_assert_or(missing.runtime.code == 0, std::cout << missing.runtime.err;)
            qb_assert_or(missing.generated.code == 0, std::cout << missing.generated.err;)
            // a prop which read nothing is no node of the ast, and reading the document is
            // no error of either parser
            qb_assert(says(missing.runtime.out, "\"b_text\"") == false)

            const Asts read = asts("optional-read", peg, gsf, "ab");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)
            qb_assert(says(read.runtime.out, "\"b_text\":{\"kind\":\"text\",\"start\":1,\"end\":2,\"text\":\"b\"}"))
            qb_assert(says(read.generated.out, "\"b_text\":{\"kind\":\"text\",\"start\":1,\"end\":2,\"text\":\"b\"}"))
        })

        qb_test("the first transform of a prop which reads fills it", {
            const std::string peg = R"PEG(grammar <- a / b
a <- 'a'
b <- 'b'
)PEG";
            const std::string gsf = R"GSF([Root]:
  value = text_of(a) | text_of(b)
)GSF";

            const Asts first = asts("variant-first", peg, gsf, "a");
            qb_assert_or(same_ast(first), std::cout << first.runtime.err << first.generated.err;)
            qb_assert(says(first.runtime.out, "\"text\":\"a\""))
            qb_assert(says(first.generated.out, "\"text\":\"a\""))

            const Asts second = asts("variant-second", peg, gsf, "b");
            qb_assert_or(same_ast(second), std::cout << second.runtime.err << second.generated.err;)
            qb_assert(says(second.runtime.out, "\"text\":\"b\""))
            qb_assert(says(second.generated.out, "\"text\":\"b\""))
        })

        qb_test("a value and an existence are read from the node their selectors read", {
            const std::string number_peg = R"PEG(grammar <- number
number <- [0-9]+
)PEG";
            const std::string number_gsf = R"GSF([Root]:
  value = value_of(number)
)GSF";
            const Asts number = asts("value", number_peg, number_gsf, "42");
            qb_assert_or(same_ast(number), std::cout << number.runtime.err << number.generated.err;)
            qb_assert(says(number.runtime.out, "\"value\":42"))
            qb_assert(says(number.generated.out, "\"value\":42"))

            const std::string exists_peg = R"PEG(grammar <- a b?
a <- 'a'
b <- 'b'
)PEG";
            const std::string exists_gsf = R"GSF([Root]:
  has_b = exists(b)
)GSF";
            const Asts exists = asts("exists", exists_peg, exists_gsf, "ab");
            qb_assert_or(same_ast(exists), std::cout << exists.runtime.err << exists.generated.err;)
            qb_assert(says(exists.runtime.out, "\"has_b\":true"))
            qb_assert(says(exists.generated.out, "\"has_b\":true"))
        })

        qb_test("the selectors of a gsf read the same nodes in both parsers", {
            const std::string peg = R"PEG(grammar <- pair
pair <- left right
left <- 'l'
right <- 'r'
)PEG";
            const std::string gsf = R"GSF([Root]:
  node = #Item(pair)
Item:
  first = text_of(0)
  last = text_of(right)
  self = text_of($ / nope)
  up = text_of(^)
)GSF";

            const Asts read = asts("selectors", peg, gsf, "lr");
            qb_assert_or(read.runtime.code == 0, std::cout << read.runtime.err;)
            qb_assert_or(read.generated.code == 0, std::cout << read.generated.err;)
            for (const char* text : { "\"first\":{\"kind\":\"text\",\"start\":0,\"end\":1,\"text\":\"l\"}",
                                      "\"last\":{\"kind\":\"text\",\"start\":1,\"end\":2,\"text\":\"r\"}",
                                      "\"self\":{\"kind\":\"text\",\"start\":0,\"end\":2,\"text\":\"lr\"}",
                                      "\"up\":{\"kind\":\"text\",\"start\":0,\"end\":2,\"text\":\"lr\"}" }) {
                qb_assert(says(read.runtime.out, text))
                qb_assert(says(read.generated.out, text))
            }
        })

        qb_test("a path-only expression and a reference are read the same by both parsers", {
            const std::string peg = R"PEG(grammar <- item+
item <- [a-z]
)PEG";
            const std::string gsf = R"GSF([Root]:
  items[] = #Item(item)

Item:
  text = text_of()
  kind = #Kind()
  ref? = ref<$ == Item>(0)

Kind{
  HasText: text
  Fallback: $ == Item
}

HasText:
Fallback:
)GSF";

            const Asts read = asts("path-ref", peg, gsf, "ab");
            qb_assert_or(read.runtime.code == 0, std::cout << read.runtime.err;)
            qb_assert_or(read.generated.code == 0, std::cout << read.generated.err;)
            for (const std::string& out : { read.runtime.out, read.generated.out }) {
                qb_assert(says(out, "\"kind\":\"HasText\""))
                qb_assert(says(out, "\"target\":\"$ == Item\""))
            }
        })

        qb_test("a cst selector on the right of an expression is read by both parsers", {
            const std::string peg = R"PEG(grammar <- item
item <- name
name <- [a-zA-Z_]+
)PEG";
            const std::string gsf = R"GSF([Root]:
  node = #Thing(item)

Thing:
  name = text_of()
  target = ref<name == $.name>($)
)GSF";

            const Asts read = asts("cst-ref", peg, gsf, "abc");
            qb_assert_or(read.runtime.code == 0, std::cout << read.runtime.err;)
            qb_assert_or(read.generated.code == 0, std::cout << read.generated.err;)
            for (const std::string& out : { read.runtime.out, read.generated.out }) {
                qb_assert(says(out, "\"kind\":\"Thing\""))
                qb_assert(says(out, "\"target\":{\"kind\":\"ref\""))
            }
        })

        qb_test("an enum option on the right of an expression is read by both parsers", {
            const std::string peg = R"PEG(grammar <- object
object <- a / b
a <- 'a'
b <- 'b'
)PEG";
            const std::string gsf = R"GSF([Root]:
  object = #Object(object)

Object:
  type = enum({
    A: a
    B: b
  })
  target = ref<type == #A>($)
)GSF";

            const Asts read = asts("enum-ref", peg, gsf, "a");
            qb_assert_or(read.runtime.code == 0, std::cout << read.runtime.err;)
            qb_assert_or(read.generated.code == 0, std::cout << read.generated.err;)
            for (const std::string& out : { read.runtime.out, read.generated.out }) {
                qb_assert(says(out, "\"kind\":\"Object\""))
                qb_assert(says(out, "\"target\":{\"kind\":\"ref\""))
            }
        })

        qb_test("a semantic case compares an ast path to a cst selector", {
            const std::string peg = R"PEG(grammar <- item
item <- name
name <- [a-zA-Z_]+
)PEG";
            const std::string gsf = R"GSF([Root]:
  node = #Wrap(item)

Wrap{
  Match: $ == $.name
}

Match:
)GSF";

            const Asts read = asts("cst-case", peg, gsf, "abc");
            qb_assert_or(same_ast(read), std::cout << read.runtime.err << read.generated.err;)
            qb_assert(says(read.runtime.out, "\"kind\":\"Match\""))
            qb_assert(says(read.generated.out, "\"kind\":\"Match\""))
        })

        qb_test("a semantic ruleset picks the same case in both parsers", {
            const Asts read = asts("semantic-ruleset", SEMANTIC_PEG, SEMANTIC_GSF, "bird\nkitten\ncat\ndog\n");
            qb_assert_or(read.runtime.code == 0, std::cout << read.runtime.err;)
            qb_assert_or(read.generated.code == 0, std::cout << read.generated.err;)
            for (const char* kind : { "BirdType", "CatType", "DogType" }) {
                qb_assert(says(read.runtime.out, std::string("\"kind\":\"") + kind + "\""))
                qb_assert(says(read.generated.out, std::string("\"kind\":\"") + kind + "\""))
            }
        })
    })

    qb_describe("A left recursive rule", {
        qb_test("a rule read again where it is written is read the same by both parsers", {
            const Program& reader = recursive_reader();
            qb_assert_or(reader.error.empty(), { std::cout << reader.error << std::endl; })

            const Run run = checked(quote(reader.path));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "codes ok"))
            qb_assert(says(run.out, "same"))
        })

        qb_test("a sum of three numbers nests to the left, and not to the right", {
            const Program& reader = recursive_reader();
            qb_assert_or(reader.error.empty(), { std::cout << reader.error << std::endl; })

            // the sums of `1 + 2 + 3` are the whole text, the sum of the two first numbers, and
            // the first number: every one of them starts where the text does
            const Run run = checked(quote(reader.path));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "sums 3"))
            qb_assert(says(run.out, "sum 0 9"))
            qb_assert(says(run.out, "sum 0 5"))
            qb_assert(says(run.out, "sum 0 1"))
        })
    })

    qb_describe("A language which is not one", {

        qb_test("a peg which is not one is refused", {
            const std::string peg = written("broken.peg", "grammar <- (<-\n");

            const Run run = checked(command() + " header " + quote(peg) + " -o " + quote(folder_of("broken")));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "is not a peg a parser is written of"))
            // nothing is written of a language which could not be read
            qb_assert(std::filesystem::exists(scratch() / "broken" / "broken.h") == false)
        })

        qb_test("a peg of no grammar rule is refused", {
            const std::string peg = written("norule.peg", "animal <- 'cat' / 'dog'\n");

            const Run run = shell(command() + " header " + quote(peg) + " -o " + quote(folder_of("norule")));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "was not written"))
            qb_assert(says(run.err, "'grammar' rule"))
        })

        qb_test("a gsf which is not one is refused", {
            const std::string gsf = written("broken.gsf", "Zoo:\n  animals[] = #Animal(animal\n");

            const Run run = checked(command() + " header " + quote(example("zoo.peg")) + " " + quote(gsf) + " -o " + quote(folder_of("badgsf")));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "is not a gsf a parser is written of"))
            qb_assert(std::filesystem::exists(scratch() / "badgsf" / "zoo.h") == false)
        })

        qb_test("a gsf of no root rule is refused", {
            const std::string gsf = written("noroot.gsf", "Animal:\n  type = text_of()\n");

            const Run run = checked(command() + " header " + quote(example("zoo.peg")) + " " + quote(gsf) + " -o " + quote(folder_of("noroot")));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "was not written"))
            qb_assert(says(run.err, "root rule"))
        })

        qb_test("a file which is not there is refused", {
            const Run run = shell(command() + " header " + quote((scratch() / "nowhere.peg").string()));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "cannot read"))
        })
    })
})
