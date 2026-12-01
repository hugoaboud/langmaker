#include <iostream>
#include <fstream>
#include <sstream>

#include "syntax/writer.h"

int main() {

    std::string path = "schema/lss.ebnf";

    std::cout << " - Reading EBNF file from " << path << std::endl;
    std::ifstream ebnf_file(path);
    std::ostringstream ebnf_file_str;
    ebnf_file_str << ebnf_file.rdbuf();
    std::string ebnf = ebnf_file_str.str();
    ebnf_file.close();
    std::cout << " - LSS EBNF file has " << ebnf.size() << " bytes" << std::endl;

    if (ebnf.size() == 0) {
        std::cout << "ERROR: Empty or Not Found EBNF file." << std::endl;
        return 1;
    }

    std::cout << " - Generating LSS syntax parser from EBNF" << std::endl;
    auto parser = syntax::write_parser("lss", ebnf, {
        .on_error = syntax::writer::Config::OnError::CONTINUE,
        .header_path = "styling/parser.h"
    });
    delete parser.schema;

    if (parser.code != syntax::writer::res_t::Code::OK) {
        std::cout << "ERROR: Failed parsing EBNF." << std::endl;
        std::cout << " - Parser error code:" << err::name(parser.code) << std::endl;
        std::cout << " - Syntax error code:" << err::name(parser.syntax_error_code) << std::endl;
        return -1;
    }

    // lss.cpp

    std::cout << " - Writing LSS syntax parser at '" << "src/styling/impl.cpp" << "'" << std::endl;
    std::ofstream syntax_cpp_file("src/styling/impl.cpp");
    syntax_cpp_file << parser.cpp;
    syntax_cpp_file.close();

}
