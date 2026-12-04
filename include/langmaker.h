#pragma once

/*
    The headers a generated parser is written against, as one text: a generated parser
    includes this file, and what `src/syntax/assets.cpp` writes is a copy of it.

    A generated parser reads the tables of a schema, so it holds no compiler of one: the
    compiler is what a program in runtime mode reads a grammar with.
*/

#include "core/syntax/parser.h"
#include "core/semantics/parser.h"

