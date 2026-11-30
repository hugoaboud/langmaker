#pragma once
#include <string>
#include <sstream>
#include <fstream>
#include "syntax/writer.h"
#include "semantics/writer.h"

/**
    Writes `<langname>.h` and `<langname>.cpp`, self-contained: the headers the
    generated code needs are inlined. Pass a null `semantics` for a language
    that has none, e.g. the extension of a meta grammar that is only parsed.
*/
void bundle(const std::string& langname, const syntax::writer::res_t& syntax, const semantics::writer::res_t* semantics, const std::string& include_path, const std::string& src_path);