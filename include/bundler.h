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
*/
void bundle_runtime(const std::string& include_path, const std::string& src_path);

/**
    Writes `<langname>.h` and `<langname>.cpp` for one language. Pass a null
    `semantics` for a language that has none, e.g. a grammar that is only parsed.
*/
void bundle(const std::string& langname, const syntax::writer::res_t& syntax, const semantics::writer::res_t* semantics, const std::string& include_path, const std::string& src_path);
