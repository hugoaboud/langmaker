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

    for (const auto* one : ast->animals) std::cout << one->type->kind_str() << std::endl;

    ast->destroy();
    return 0;
}
)ANIMAL";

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
