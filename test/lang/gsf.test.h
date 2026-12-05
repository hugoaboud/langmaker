#pragma once

#include "cli/test.h"
#include "test.h"

using namespace langmaker;

qb_suite(lang_gsf, "lang > gsf", {
    cli::test(
        gsf::GRAMMAR,
        cli::text_of_file("langs/gsf/gsf.gsf"),
        "langs/gsf/gsf.lspec"
    );
})
