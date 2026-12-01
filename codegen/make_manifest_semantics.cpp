#include <iostream>
#include <fstream>
#include <sstream>

#include "syntax/writer.h"
#include "semantics/writer.h"

/*
    Generates the manifest AST parser (CST to AST) from `schema/lmnft.ebnf` and
    `schema/lmnft.gsf`, the same way generated languages are built.
*/

static const std::string read(const std::string& path) {
    std::ifstream file(path);
    std::ostringstream buf;
    buf << file.rdbuf();
    file.close();
    return buf.str();
}

int main() {

    const std::string ebnf = read("schema/lmnft.ebnf");
    if (ebnf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found EBNF file." << std::endl;
        return 1;
    }

    const std::string gsf = read("schema/lmnft.gsf");
    if (gsf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found GSF file." << std::endl;
        return 1;
    }

    std::cout << " - Generating manifest semantics parser from GSF" << std::endl;

    auto syntax = syntax::write_parser("manifest", ebnf, {
        .on_error = syntax::writer::Config::OnError::CONTINUE,
        .header_path = "manifest/parser.h"
    });

    if (syntax.code != syntax::writer::res_t::Code::OK) {
        std::cout << "ERROR: Failed parsing EBNF." << std::endl;
        std::cout << " - Parser error code:" << err::name(syntax.code) << std::endl;
        std::cout << " - Syntax error code:" << err::name(syntax.syntax_error_code) << std::endl;
        delete syntax.schema;
        return -1;
    }

    auto parser = semantics::write_parser("manifest_ast", *syntax.schema, gsf, {
        .on_error = semantics::writer::Config::OnError::CONTINUE,
        .header_path = "manifest/nodes.h",
        .build_function = false
    });
    delete syntax.schema;

    if (parser.code != semantics::writer::res_t::Code::OK) {
        std::cout << "ERROR: Failed parsing GSF." << std::endl;
        std::cout << " - Parser error code:" << err::name(parser.code) << std::endl;
        std::cout << " - Semantics error code:" << err::name(parser.semantics_error_code) << std::endl;
        delete parser.schema;
        return -1;
    }
    delete parser.schema;

    std::cout << " - Writing manifest AST header at '" << "include/manifest/nodes.h" << "'" << std::endl;
    std::ofstream header_file("include/manifest/nodes.h");
    header_file << "#pragma once" << std::endl;
    header_file << std::endl;
    header_file << parser.header;
    header_file.close();

    std::cout << " - Writing manifest AST parser at '" << "src/manifest/ast.cpp" << "'" << std::endl;
    std::ofstream cpp_file("src/manifest/ast.cpp");
    cpp_file << parser.cpp;
    cpp_file.close();

    return 0;
}
