#pragma once
#include "test.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

#include "cli/test.h"

using namespace langmaker;

/*
    The cases of the tests of a lspec: the language of them is written where they run, and
    the tests of its lspec are the cases the suite reports. A case of a lspec is a case of
    the suite, so what a test of a language says of it is what the report says.
*/

namespace cli_lspec_test {

    /** The folder the cases write the language and the lspecs of them in. */
    inline const std::filesystem::path& scratch() {
        static const std::filesystem::path held = [] {
            const std::filesystem::path folder = std::filesystem::temp_directory_path() / "langmaker_cli_lspec";
            std::filesystem::remove_all(folder);
            std::filesystem::create_directories(folder);
            return folder;
        }();
        return held;
    }

    /** A file of the cases, written, and where it was written. */
    inline std::string written(const std::string& name, const std::string& text) {
        const std::string path = (scratch() / name).string();

        std::ofstream file(path, std::ios::binary);
        file << text;
        return path;
    }

    /** The peg of the language of the cases: an animal, which holds its tail or does not. */
    const char* const PEG = R"ANIMAL(grammar <- animal
animal <- 'cat' tail?
tail <- '!'
)ANIMAL";

    /** The gsf of the language of the cases: the ast of an animal holds the tail it read. */
    const char* const GSF = R"ANIMAL([Doc]:
  animal = #Animal(animal)

Animal:
  tail = text_of(tail)
)ANIMAL";

    /** A lspec of the language: the tests of the code it reads, and of what it expects. */
    const char* const LSPEC = R"ANIMAL(# An animal

## Its tail

- an animal which holds its tail

```
cat!
```

- `syntax error` a text which is not an animal

```
bird
```

- `semantics error` an animal which holds no tail

```
cat
```
)ANIMAL";

    /** A lspec whose first test is wrong: its code is read, and a syntax error is what it
        expects of it, so the case of it fails. */
    const char* const WRONG = R"ANIMAL(# An animal

- `syntax error` an animal which is read

```
cat!
```
)ANIMAL";

    /** A lspec of a language which holds no gsf: what its tests say is what its syntax
        reads of their code, so no test of it says `semantics error`. */
    const char* const SYNTAX = R"ANIMAL(# An animal

- an animal which holds its tail

```
cat!
```

- `syntax error` a text which is not an animal

```
bird
```
)ANIMAL";

    qb_suite(cli_lspec, "cli > lspec", {

        qb_describe("The tests of a language", {

            qb_test("the tests of an lspec are the cases of the suite", {
                const std::string lspec = written("animal.lspec", LSPEC);

                // the tests of the lspec are the cases of the suite, so a test of a language
                // which fails is a case which fails
                const uint16_t errors = ::test::error;
                cli::test(PEG, GSF, lspec);

                qb_assert(::test::error == errors)
            })

            qb_test("a test which fails is a case which fails", {
                const std::string lspec = written("wrong.lspec", WRONG);

                std::cout << "    - the case of the test below is the one which is expected to fail" << std::endl;

                const uint16_t errors = ::test::error;
                const uint16_t passed = ::test::ok;
                const uint16_t total = ::test::total;
                cli::test(PEG, GSF, lspec);

                // the cases of the lspec of the test which is wrong are read back out of the
                // report: what they said of the language is what this case asserts
                const bool failed = ::test::error == errors + 1;
                ::test::error = errors;
                ::test::ok = passed;
                ::test::total = total;

                qb_assert(failed)
            })

            qb_test("the tables of a language are read as they are when they are held", {
                const std::string lspec = written("animal.lspec", LSPEC);
                const std::string syntax_lspec = written("syntax.lspec", SYNTAX);

                // the tables a language was compiled into are the ones its tests are read
                // with, as the ones of a peg the project is built with are
                const cli::Language language = cli::language_of(PEG, GSF);
                qb_assert(language.ok())
                qb_assert(language.semantics != nullptr)

                const uint16_t errors = ::test::error;
                cli::test(language.syntax, *language.semantics, lspec);
                cli::test(language.syntax, GSF, lspec);
                // a language of which no gsf is held says what its syntax reads, and no more
                cli::test(language.syntax, syntax_lspec);

                qb_assert(::test::error == errors)
            })

            qb_test("a language with no gsf is read by its syntax only", {
                const std::string lspec = written("syntax.lspec", SYNTAX);

                const uint16_t errors = ::test::error;
                cli::test(PEG, lspec);

                qb_assert(::test::error == errors)
            })
        })
    })
}

using cli_lspec_test::test_cli_lspec;
