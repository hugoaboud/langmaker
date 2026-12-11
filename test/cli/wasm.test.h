#pragma once
#include "lib.h"

#include <filesystem>
#include <string>

using namespace cli_case;

qb_suite(cli_wasm, "cli > wasm", {

    qb_describe("The module of a language", {

        qb_test("the module of a language is written with the typings of it", {
            const Run run = write_module("plain");

            qb_assert(run.code == 0)
            qb_assert(run.err.empty())
            qb_assert(says(run.out, "zoo.wasm.cpp"))
            qb_assert(says(run.out, "zoo.ts"))

            // the module reads the header of the language, and holds what a host calls of it
            const std::string module = load((scratch() / "plain" / "zoo.wasm.cpp").string());
            qb_assert(says(module, "#include \"zoo.h\""))
            qb_assert(says(module, "namespace zoo {") == false)
            qb_assert(load((scratch() / "plain" / "zoo.h").string()).empty() == false)
            qb_assert(says(module, "langmaker_alloc"))
            qb_assert(says(module, "langmaker_parse"))
            qb_assert(says(module, "langmaker_free"))
        })

        qb_test("the typings name a type to each rule of the ast", {
            qb_assert(write_module("plain").code == 0)

            const std::string typings = load((scratch() / "plain" / "zoo.ts").string());
            // the cst of a document is what a host reads beside the ast of it
            qb_assert(says(typings, "_langmaker_cst(): number;"))
            // a rule of the gsf is an interface, and a prop of it is a field of it
            qb_assert(says(typings, "export interface Zoo {"))
            qb_assert(says(typings, "animals: Animal[];"))
            qb_assert(says(typings, "export interface Animal {"))
            qb_assert(says(typings, "type: Text;"))
            qb_assert(says(typings, "ast: Zoo"))
        })

        qb_test("the module says the ast of a document as json", {
            qb_assert(write_module("plain").code == 0)

            const Program& host = cli_case::host("plain");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"ok\":true"))
            qb_assert(says(run.out, "\"animals\":["))
            // a value says where it was read, so a token of it is a span of the document
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":0,\"end\":3,\"text\":\"cat\"}"))
        })

        qb_test("the module says a reference no node of the ast names", {
            // the ast is said as it is read, and what a check of it says is said with it
            const std::string gsf = written("unresolved-wasm.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of()\n  buddy? = ref<Animal.unknown>()\n");
            const Run written_ = checked(command() + " wasm " + quote(example("zoo.peg")) + " " + quote(gsf) + " -o " + quote(folder_of("refs")));
            qb_assert(written_.code == 0)

            const Program& host = cli_case::host("refs");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"ok\":true"))
            qb_assert(says(run.out, "\"animals\":["))
            qb_assert(says(run.out, "\"code\":\"AST_UNRESOLVED_REF\""))
            qb_assert(says(run.out, "no node matches 'Animal.unknown'"))
        })

        qb_test("the module reads the first alternative of a selector which matches", {
            // the term of a literal is the one of the alternative of the animal it is, so a cat
            // is read with the alternative of its own, and a dog with the one it is
            const std::string gsf = written("alternatives-wasm.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of(2 / 0)\n");
            const Run written_ = checked(command() + " wasm " + quote(example("zoo.peg")) + " " + quote(gsf) + " -o " + quote(folder_of("alternatives")));
            qb_assert(written_.code == 0)

            const Program& host = cli_case::host("alternatives");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"ok\":true"))
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":0,\"end\":3,\"text\":\"cat\"}"))
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":3,\"end\":6,\"text\":\"dog\"}"))
        })

        qb_test("the module reads the node itself as the last alternative of a selector", {
            // no child of an animal is named `nope`, so the animal is read as itself
            const std::string gsf = written("self-wasm.gsf",
                "[Zoo]:\n  animals[] = #Animal(animal)\nAnimal:\n  type = text_of(nope / $)\n");
            const Run written_ = checked(command() + " wasm " + quote(example("zoo.peg")) + " " + quote(gsf) + " -o " + quote(folder_of("self")));
            qb_assert(written_.code == 0)

            const Program& host = cli_case::host("self");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"ok\":true"))
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":0,\"end\":3,\"text\":\"cat\"}"))
            qb_assert(says(run.out, "\"type\":{\"kind\":\"text\",\"start\":3,\"end\":6,\"text\":\"dog\"}"))
        })

        qb_test("the module says the cst which the ast of a document was read out of", {
            qb_assert(write_module("plain").code == 0)

            const Program& host = cli_case::host("plain");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("catdog.txt", "catdog")) + " cst");
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"ok\":true"))
            // the notation of the document, which is a tree of its own beside the ast of it
            qb_assert(says(run.out, "\"cst\":{"))
            qb_assert(says(run.out, "\"rule\":\"animal\""))
        })

        qb_test("the module says what it could not read of a document", {
            const Program& host = cli_case::host("plain");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("bird.txt", "bird")));
            qb_assert(run.code == 0)
            // what a parser could not read of a text is what a host reads of the answer
            qb_assert(says(run.out, "\"ok\":false"))
            qb_assert(says(run.out, "\"errors\":["))
            qb_assert(says(run.out, "\"message\":"))
        })

        qb_test("a text which is not one of the language is said with the tree it was read as", {
            const Program& host = cli_case::host("plain");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            // the document holds two animals, and a text between them which is not one: what
            // the parser read of it is the tree of it, so a host draws the animals it read and
            // marks the text it did not
            const Run run = checked(quote(host.path) + " " + quote(document("catxdog.txt", "catxdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"ok\":false"))
            qb_assert(says(run.out, "\"stage\":\"syntax\""))
            qb_assert(says(run.out, "\"ast\":{"))
            qb_assert(says(run.out, "\"kind\":\"Zoo\""))
            qb_assert(says(run.out, "\"text\":\"cat\""))
            qb_assert(says(run.out, "\"text\":\"dog\""))
            qb_assert(says(run.out, "\"errors\":["))
        })

        qb_test("a language with no gsf says the cst of a document", {
            const Run written = write_module("syntax", false, true);
            qb_assert(written.code == 0)

            const std::string typings = load((scratch() / "syntax" / "zoo.ts").string());
            // a language with no gsf holds no ast, so the typings name the cst of it
            qb_assert(says(typings, "export interface CstNode"))
            qb_assert(says(typings, "cst: CstNode"))
            qb_assert(says(typings, "export interface Zoo {") == false)

            const Program& host = cli_case::host("syntax");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"ok\":true"))
            qb_assert(says(run.out, "\"cst\":"))
            // a byte of a node is said as the number it holds, and not as the character it is:
            // the answer is read as a C string, which a NUL of it would cut
            qb_assert(says(run.out, "\"iden\":0"))
            qb_assert(says(run.out, "\"rule\":\"animal\""))
        })

        qb_test("the core is written inside the module when it is asked to", {
            const Run written = write_module("embedded", true);
            qb_assert(written.code == 0)

            const std::string module = load((scratch() / "embedded" / "zoo.wasm.cpp").string());
            qb_assert(says(module, "namespace langmaker {"))
            qb_assert(says(module, "#include \"langmaker.h\"") == false)

            const Program& host = cli_case::host("embedded");
            qb_assert_or(host.path.empty() == false, std::cout << host.error;)

            const Run run = checked(quote(host.path) + " " + quote(document("catdog.txt", "catdog")));
            qb_assert(run.code == 0)
            qb_assert(says(run.out, "\"animals\":["))
        })

        qb_test("the module of a language which is not one is not written", {
            const std::string peg = written("broken.peg", "grammar <- (<-\n");

            const Run run = checked(command() + " wasm " + quote(peg) + " -o " + quote(folder_of("broken")));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "is not a peg a parser is written of"))
            qb_assert(std::filesystem::exists(scratch() / "broken" / "broken.wasm.cpp") == false)
        })
    })
})
