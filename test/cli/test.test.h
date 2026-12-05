#pragma once
#include "cli/test.h"
#include "harness.h"

#include <string>

using namespace cli_case;

namespace cli_test_case {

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
}

using namespace cli_test_case;

qb_suite(cli_test, "cli > test", {

    qb_describe("The tests of a language", {

        qb_test("the tests of an lspec are the cases of the suite", {
            const std::string lspec = written("animal.lspec", LSPEC);

            // the tests of the lspec are the cases of the suite, so a test of a language
            // which fails is a case which fails
            const uint16_t errors = ::test::error;
            langmaker::cli::test(PEG, GSF, lspec);

            qb_assert(::test::error == errors)
        })

        qb_test("a test which fails is a case which fails", {
            const std::string lspec = written("wrong.lspec", WRONG);

            std::cout << "    - the case of the test below is the one which is expected to fail" << std::endl;

            const uint16_t errors = ::test::error;
            const uint16_t passed = ::test::ok;
            const uint16_t total = ::test::total;
            langmaker::cli::test(PEG, GSF, lspec);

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

            // the tables a language was compiled into are the ones its tests are read with,
            // as the ones of a peg the project is built with are
            const langmaker::cli::Language language = langmaker::cli::language_of(PEG, GSF);
            qb_assert(language.ok())
            qb_assert(language.semantics != nullptr)

            const uint16_t errors = ::test::error;
            langmaker::cli::test(language.syntax, *language.semantics, lspec);
            langmaker::cli::test(language.syntax, GSF, lspec);
            // a language of which no gsf is held says what its syntax reads, and no more
            langmaker::cli::test(language.syntax, syntax_lspec);

            qb_assert(::test::error == errors)
        })

        qb_test("a language with no gsf is read by its syntax only", {
            const std::string lspec = written("syntax.lspec", SYNTAX);

            const uint16_t errors = ::test::error;
            langmaker::cli::test(PEG, lspec);

            qb_assert(::test::error == errors)
        })
    })

    qb_describe("The command", {

        qb_test("runs the tests of the lspec of a language", {
            const Run run = tested(written("zoo.lspec", R"ZOO(# Zoo

## Animals

- a cat and a dog

```
catdog
```

- `syntax error` a bird

```
bird
```
)ZOO"));

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "a cat and a dog"))
            qb_assert(says(run.out, "a bird"))
            qb_assert(says(run.out, "ERROR : 0"))
        })

        qb_test("a test which fails answers with the code of a case which fails", {
            const Run run = tested(written("zoo-wrong.lspec", R"ZOO(# Zoo

- `syntax error` a cat and a dog

```
catdog
```
)ZOO"));

            qb_assert(run.code == 1)
            qb_assert(says(run.out, "ERROR a cat and a dog"))
            qb_assert(says(run.out, "ERROR : 1"))
        })

        qb_test("a language with no gsf is tested by its syntax only", {
            const Run run = tested(written("zoo-syntax.lspec", R"ZOO(# Zoo

- a cat and a dog

```
catdog
```
)ZOO"), false);

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "a cat and a dog"))
        })

        qb_test("a peg which is not one is refused", {
            const Run run = shell(command() + " test " + quote(written("broken.peg", "grammar <- (<-\n")) + " " + quote(written("zoo.lspec", "# Zoo\n")));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "cannot read") || says(run.out, "ERROR"))
        })
    })
})
