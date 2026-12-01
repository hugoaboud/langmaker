#include <iostream>
#include <fstream>
#include <sstream>

#include "syntax/writer.h"

/*
    Generates the manifest syntax parser (EBNF to CST) from `schema/lmnft.ebnf`,
    the same way `make-lss-syntax` generates the parser of a style sheet.
*/

int main() {

    std::string path = "schema/lmnft.ebnf";

    std::cout << " - Reading EBNF file from " << path << std::endl;
    std::ifstream ebnf_file(path);
    std::ostringstream ebnf_file_str;
    ebnf_file_str << ebnf_file.rdbuf();
    std::string ebnf = ebnf_file_str.str();
    ebnf_file.close();
    std::cout << " - Manifest EBNF file has " << ebnf.size() << " bytes" << std::endl;

    if (ebnf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found EBNF file." << std::endl;
        return 1;
    }

    std::cout << " - Generating manifest syntax parser from EBNF" << std::endl;
    auto parser = syntax::write_parser("manifest", ebnf, {
        .on_error = syntax::writer::Config::OnError::CONTINUE,
        .header_path = "manifest/parser.h"
    });

    if (parser.code != syntax::writer::res_t::Code::OK) {
        std::cout << "ERROR: Failed parsing EBNF." << std::endl;
        std::cout << " - Parser error code:" << err::name(parser.code) << std::endl;
        std::cout << " - Syntax error code:" << err::name(parser.syntax_error_code) << std::endl;
        delete parser.schema;
        return -1;
    }
    delete parser.schema;

    std::cout << " - Writing manifest syntax parser at '" << "src/manifest/impl.cpp" << "'" << std::endl;
    std::ofstream syntax_cpp_file("src/manifest/impl.cpp");
    syntax_cpp_file << parser.cpp;
    syntax_cpp_file.close();

    return 0;
}
