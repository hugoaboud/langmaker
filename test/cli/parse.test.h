#pragma once
#include "lib.h"

#include <string>

using namespace cli_case;

// a text which is not one of the language answers with -1, which a shell reads as 255
static const int PARSE_ERROR = 255;

qb_suite(cli_parse, "cli > parse", {

    qb_describe("The ast of a text", {

        qb_test("reads a text into the ast of its gsf", {
            const Run run = parsed("catdog");

            qb_assert(run.code == 0)
            // the ast of `catdog` holds the two animals of the example, one after the other
            qb_assert(says(run.out, "animals: 2 nodes"))
            qb_assert(says(run.out, "type: 'cat'"))
            qb_assert(says(run.out, "type: 'dog'"))
        })

        qb_test("says the ast as json when it is asked", {
            const Run run = parsed("catdog", true, true);

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "{\"kind\":"))
            qb_assert(says(run.out, "\"animals\":["))
            // a value says what it is, where it was read, and the text of it
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":0,\"end\":3,\"text\":\"cat\"}"))
        })

        qb_test("says the cst of a language which holds no gsf", {
            const Run run = parsed("catdog", false);

            qb_assert(run.code == 0)
            // a language with no gsf has no ast, so what was read of the text is said
            qb_assert(says(run.out, "GRAMMAR"))
            qb_assert(says(run.out, "RULE(animal)"))
            qb_assert(says(run.out, "animals") == false)
        })

        qb_test("reads a text with a macro and the parameters of it", {
            const std::string peg = written("macro-parse.peg",
                "grammar <- (op_decl / expr)+\n"
                "@op <- {'A'} [ -~] {'B'}\n"
                "op_decl <- '#op ' op [\\n]\n"
                "expr <- @op{[a-z] [a-z]} [\\n]\n");

            const Run run = checked(command() + " parse " + quote(peg) + " " + quote("#op A+B\nq+i\n"));

            qb_assert(run.code == 0)
            // the macro of `op` kept the declaration, and filled its parameters with the
            // terms the expansion passed to it
            qb_assert(says(run.out, "RULE(op_decl)"))
            qb_assert(says(run.out, "RULE(expr)"))
        })

        qb_test("says what it could not read of a text", {
            const Run run = parsed("bird");

            qb_assert(run.code == PARSE_ERROR)
            qb_assert(says(run.err, "is not of the language of"))
            // a text which is not one is read as far as it could be, and what the language
            // wanted where the text stopped being read is what it says of it
            qb_assert(says(run.err, "Unexpected text, animal is required"))
        })

        qb_test("a reference says the rule it names", {
            const std::string gsf = written("refs-parse.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of()\n  buddy? = ref<Animal.type>()\n");

            const Run run = checked(command() + " parse " + quote(example("zoo.peg")) + " " + quote(gsf) + " --json catdog");

            qb_assert(run.code == 0)
            // a reference says what it is, where it was read, the text of it, and the rule it
            // names, which a reader of the tree resolves it with
            qb_assert(says(run.out, "\"buddy\":{\"kind\":\"ref\",\"start\":0,\"end\":3,\"text\":\"cat\",\"target\":\"Animal.type\"}"))
        })

        qb_test("a reference is resolved by the ast expression it writes", {
            const std::string gsf = written("ref-expression-parse.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of()\n  buddy? = ref<$ == Animal>(0)\n");

            const Run run = checked(command() + " parse " + quote(example("zoo.peg")) + " " + quote(gsf) + " --json catdog");

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"buddy\":{\"kind\":\"ref\",\"start\":0,\"end\":3,\"text\":\"cat\",\"target\":\"$ == Animal\"}"))
        })

        qb_test("a reference which names no node of the ast is an error", {
            const std::string gsf = written("unresolved-parse.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of()\n  buddy? = ref<Animal.unknown>()\n");

            const Run run = checked(command() + " parse " + quote(example("zoo.peg")) + " " + quote(gsf) + " catdog");

            qb_assert(run.code == PARSE_ERROR)
            // the ast of the text is said as far as it was read, and what the checks of it
            // said of it is said as well
            qb_assert(says(run.out, "animals: 2 nodes"))
            qb_assert(says(run.err, "Unresolved reference 'cat', no node matches 'Animal.unknown'"))
        })

        qb_test("a selector reads the first of its alternatives which matches", {
            const std::string gsf = written("alternatives-parse.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of(0 / 2)\n");

            const Run run = checked(command() + " parse " + quote(example("zoo.peg")) + " " + quote(gsf) + " --json catdog");

            qb_assert(run.code == 0)
            // the term of a literal is the one of the alternative of the animal it is, so a cat
            // is read with the first alternative and a dog with the second
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":0,\"end\":3,\"text\":\"cat\"}"))
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":3,\"end\":6,\"text\":\"dog\"}"))
        })

        qb_test("a selector reads the node it is read from as its last alternative", {
            const std::string gsf = written("self-parse.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of(unknown / $)\n");

            const Run run = checked(command() + " parse " + quote(example("zoo.peg")) + " " + quote(gsf) + " --json catdog");

            qb_assert(run.code == 0)
            // nothing is a child named `unknown`, so the animal is read as itself
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":0,\"end\":3,\"text\":\"cat\"}"))
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":3,\"end\":6,\"text\":\"dog\"}"))
        })

        qb_test("a gsf of no root rule builds no ast", {
            const std::string gsf = written("noroot-parse.gsf", "Animal:\n  type = text_of()\n");

            const Run run = checked(command() + " parse " + quote(example("zoo.peg")) + " " + quote(gsf) + " catdog");

            qb_assert(run.code == PARSE_ERROR)
            qb_assert(says(run.err, "root rule"))
        })
    })

    qb_describe("The command line", {

        qb_test("the help says what the commands do", {
            const Run run = shell(command() + " -h");

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "langmaker header <lang.peg>"))
            qb_assert(says(run.out, "langmaker wasm <lang.peg>"))
            qb_assert(says(run.out, "langmaker test <lang.peg>"))
            qb_assert(says(run.out, "langmaker parse <lang.peg>"))
            qb_assert(says(run.out, "-e, --embed"))
            qb_assert(says(run.out, "--json"))
        })

        qb_test("the help of a command is the one of the command", {
            const Run run = shell(command() + " header --help");

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "usage: langmaker header"))
            qb_assert(says(run.out, "syntax only"))
        })

        qb_test("the help of parse is the one of parse", {
            const Run run = shell(command() + " parse -h");

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "usage: langmaker parse"))
            // a language with no gsf is read as its syntax only, so the gsf is no word
            qb_assert(says(run.out, "cst"))
        })

        qb_test("a command which is not one is refused", {
            const Run run = shell(command() + " zebra");

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "no command zebra"))
        })

        qb_test("an option which is not one is refused", {
            const Run run = shell(command() + " header " + quote(example("zoo.peg")) + " -x");

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "no option -x"))
        })

        qb_test("an option with no path after it is refused", {
            const Run run = shell(command() + " header " + quote(example("zoo.peg")) + " -o");

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "no path after -o"))
        })

        qb_test("a command which reads more words than it does is refused", {
            // a peg, its gsf and a text is what parse reads: one word more is no command
            const Run run = shell(command() + " parse " + quote(example("zoo.peg")) + " catdog dog cat");

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "parse reads the peg of a language"))
        })
    })
})
