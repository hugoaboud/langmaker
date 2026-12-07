#pragma once

#include "cfgt.h"
#include "cli/test.h"
#include "test.h"

using namespace langmaker;

qb_suite(lang_cfgt, "lang > cfgt", {
    cli::test(
        cfgt::GRAMMAR,
        cli::text_of_file("langs/cfgt/cfgt.gsf"),
        "langs/cfgt/cfgt.lspec.md"
    );
})
