#include <filesystem>
#include "bundler.h"
#include "inline.h"

/*
    Shared runtime

    The generated parsers are built on `errors.h`, `cst.h`, `ast.h` and the
    `impl.h` macro headers. A project ships them once: a language header includes them, so the
    headers of every language of the project can be used together.
*/

static void write_runtime_file(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    file << content;
}

void bundle_runtime(const std::string& include_path, const std::string& src_path, const uint16_t ast_path_terms, const uint16_t selector_terms) {
    // a project ships one of each header, so the paths they lay out are as wide as
    // the widest selector of every language of the project, and no wider
    std::ostringstream ast;
    if (ast_path_terms > 0) ast << "#define _AST_PATH_TERMS " << ast_path_terms << std::endl;
    ast << __INLINE_AST;

    std::ostringstream impl;
    if (selector_terms > 0) impl << "#define _SMT_PATH_TERMS " << selector_terms << std::endl;
    impl << __INLINE_SEMANTICS_IMPL;

    // the headers of a project live in the layout the language headers include
    std::filesystem::create_directories(include_path + "util");
    std::filesystem::create_directories(include_path + "syntax");
    std::filesystem::create_directories(include_path + "semantics");

    write_runtime_file(include_path + "errors.h", __INLINE_ERRORS);
    write_runtime_file(include_path + "diag.h", __INLINE_DIAG);
    write_runtime_file(include_path + "cst.h", __INLINE_CST);
    write_runtime_file(include_path + "ast.h", ast.str());
    write_runtime_file(include_path + "util/string.h", __INLINE_UTIL_STRING);
    write_runtime_file(include_path + "syntax/impl.h", __INLINE_SYNTAX_IMPL);
    write_runtime_file(include_path + "semantics/impl.h", impl.str());

    // the one symbol the parsers of a project share
    std::ofstream file(src_path + "runtime.cpp");
    file << "#include \"syntax/impl.h\"" << std::endl;
    file << std::endl;
    file << "bool syntax::check_literal(const std::string input, uint32_t n, uint32_t i0, const std::string literal) {" << std::endl;
    file << "  n = n-i0;" << std::endl;
    file << "  uint32_t ln = literal.size();" << std::endl;
    file << "  if (ln < n) n = ln;" << std::endl;
    file << "  uint32_t i = 0;" << std::endl;
    file << "  for (; i < n; i++) {" << std::endl;
    file << "      if (input[i+i0] != literal[i]) return false;" << std::endl;
    file << "  };" << std::endl;
    file << "  return i == ln;" << std::endl;
    file << "}" << std::endl;
}

/*
    Language

    The header and the parser of one language: its syntax, and its semantics when
    it has one. Both include the shared runtime of the project.
*/

void bundle(const std::string& langname, const syntax::writer::res_t& syntax, const semantics::writer::res_t* semantics, const std::string& include_path, const std::string& src_path) {

    // header

    std::ostringstream header_path;
    header_path << include_path << langname << ".h";
    std::ofstream h_file(header_path.str());

    h_file << "#pragma once" << std::endl;
    h_file << std::endl;
    h_file << "/* syntax */" << std::endl;
    h_file << std::endl;
    h_file << syntax.header;
    h_file << std::endl;

    if (semantics != nullptr) {
        h_file << "/* semantics */" << std::endl;
        h_file << std::endl;

        auto semantics_header = std::string(semantics->header);
        {
            auto&& pos = semantics_header.find("#pragma once", size_t{});
            if (pos != std::string::npos) semantics_header.replace(pos, 12, "");
        }
        h_file << semantics_header;
        h_file << std::endl;
    }

    h_file.close();

    // cpp

    std::ostringstream cpp_path;
    cpp_path << src_path << langname << ".cpp";
    std::ofstream cpp_file(cpp_path.str());

    cpp_file << "/* syntax */" << std::endl;
    cpp_file << std::endl;

    auto syntax_cpp = std::string(syntax.cpp);
    {
        auto&& pos = syntax_cpp.find("#pragma once", size_t{});
        if (pos != std::string::npos) syntax_cpp.replace(pos, 12, "");
    }
    cpp_file << syntax_cpp;

    if (semantics != nullptr) {
        cpp_file << std::endl;
        cpp_file << "/* semantics */" << std::endl;
        cpp_file << std::endl;

        auto semantics_cpp = std::string(semantics->cpp);
        {
            auto&& pos = semantics_cpp.find("#pragma once", size_t{});
            if (pos != std::string::npos) semantics_cpp.replace(pos, 12, "");
        }
        cpp_file << semantics_cpp;
        cpp_file << std::endl;
    }

    cpp_file.close();
}
