#include <iostream>
#include <fstream>
#include <sstream>

#include "syntax/writer.h"
#include "semantics/writer.h"

/*
    Generates the LSS AST parser (CST to AST) from `schema/lss.ebnf` and
    `schema/lss.gsf`, the same way generated languages are built.
*/

static const std::string read(const std::string& path) {
    std::ifstream file(path);
    std::ostringstream buf;
    buf << file.rdbuf();
    file.close();
    return buf.str();
}

int main() {

    const std::string ebnf = read("schema/lss.ebnf");
    if (ebnf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found EBNF file." << std::endl;
        return 1;
    }

    const std::string gsf = read("schema/lss.gsf");
    if (gsf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found GSF file." << std::endl;
        return 1;
    }

    std::cout << " - Generating LSS semantics parser from GSF" << std::endl;

    auto syntax = syntax::write_parser("lss", ebnf, {
        .on_error = syntax::writer::Config::OnError::CONTINUE,
        .header_path = "styling/parser.h"
    });

    if (syntax.code != syntax::writer::res_t::Code::OK) {
        delete syntax.schema;
        std::cout << "ERROR: Failed parsing EBNF." << std::endl;
        std::cout << " - Parser error code:" << err::name(syntax.code) << std::endl;
        std::cout << " - Syntax error code:" << err::name(syntax.syntax_error_code) << std::endl;
        return -1;
    }

    auto parser = semantics::write_parser("lss_ast", *syntax.schema, gsf, {
        .on_error = semantics::writer::Config::OnError::CONTINUE,
        .header_path = "styling/nodes.h",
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

    std::cout << " - Writing LSS AST header at '" << "include/styling/nodes.h" << "'" << std::endl;
    std::ofstream header_file("include/styling/nodes.h");
    header_file << "#pragma once" << std::endl;
    header_file << std::endl;
    header_file << parser.header;
    header_file.close();

    std::cout << " - Writing LSS AST parser at '" << "src/styling/ast.cpp" << "'" << std::endl;
    std::ofstream cpp_file("src/styling/ast.cpp");
    cpp_file << parser.cpp;
    cpp_file.close();

    delete parser.schema;

    return 0;
}
