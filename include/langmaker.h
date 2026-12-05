#pragma once

#include "core/syntax/parser.h"
#include "core/semantics/parser.h"

// a parser reads the tables of a language, and a compiler reads a notation into the tables a
// parser reads: the tables of a language are what a build writes of it, unless it is read as
// it is written, which is what a host of the core at run time asks for
#ifdef RUNTIME_MODE
    #include "core/syntax/compiler.h"
    #include "core/semantics/compiler.h"
#endif
