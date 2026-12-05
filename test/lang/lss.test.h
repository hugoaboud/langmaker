#pragma once

#include <filesystem>
#include <string>

#include "cli/test.h"
#include "test.h"
#include "lss.h"

using namespace langmaker;

qb_suite(lang_lss, "lang > lss", {
    cli::test(
        lss::GRAMMAR,
        cli::text_of_file("langs/lss/lss.gsf"),
        "langs/lss/lss.lspec"
    );
})