#pragma once

#include "core/syntax/parser.h"
#include "core/semantics/parser.h"

// what the semantics of a language cannot read of a document is a check of the ast of it, which
// is read of the nodes of a runtime ast, or of the nodes a generated one holds: the checks are
// written before the notations of a language, since a generated parser is written against them
#include "core/semantics/checker.h"

// a parser reads the tables of a language, and a compiler reads a notation into the tables a
// parser reads: the tables of a language are what a build writes of it, unless it is read as
// it is written, which is what a host of the core at run time asks for
#ifdef RUNTIME_MODE
    #include "core/syntax/compiler.h"
    #include "core/semantics/compiler.h"
    // the pattern of a rule, which an editor reads the text of a language with, is read out of
    // the tables a language is compiled into, so it is held by a host of the core at run time
    #include "core/syntax/regex.h"
#endif
