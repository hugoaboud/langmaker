#pragma once
#include <string>
#include <sstream>
#include <fstream>
#include "syntax/writer.h"
#include "semantics/writer.h"

/**
    Writes the headers every generated language shares: the CST, the AST, and the
    macros the generated parsers expand. A project holds them once, so that the
    headers of two languages can be included together.

    The capacities are those of the widest selector of the project, since a project
    ships one of each header and every parser of a binary lays its paths out in
    them: `ast_path_terms` for an ast selector, which a reference node holds, and
    `selector_terms` for a cst one, which a field holds per alt. A language that
    writes a longer path than these does not compile. Zero keeps the one the header
    in `include/` declares.
*/
void bundle_runtime(const std::string& include_path, const std::string& src_path, const uint16_t ast_path_terms = 0, const uint16_t selector_terms = 0);

/**
    Writes `<langname>.h` and `<langname>.cpp` for one language. Pass a null
    `semantics` for a language that has none, e.g. a grammar that is only parsed.
*/
void bundle(const std::string& langname, const syntax::writer::res_t& syntax, const semantics::writer::res_t* semantics, const std::string& include_path, const std::string& src_path);
