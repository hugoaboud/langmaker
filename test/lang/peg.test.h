#pragma once

#include <filesystem>
#include <string>

#include "cli/test.h"
#include "test.h"

using namespace langmaker;

qb_suite(lang_peg, "lang > peg", {
    cli::test(
        peg::GRAMMAR,
        cli::text_of_file("langs/peg/peg.gsf"),
        "langs/peg/peg.lspec.md"
    );
})