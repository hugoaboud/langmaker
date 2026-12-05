// #pragma once

// #include "errors.h"

// #include <string>
// #include "semantics/parser.h"

// namespace wasm {

//     struct res_t {
//         typedef err::Code Code;
//         const Code code;

//         const std::string cpp;
//         const std::string ts;
//     };

//     struct Config {
//         /** Namespace holding the generated AST; empty means the langname. */
//         const std::string ast_ns = "";
//         /** Header of the language; empty means `<langname>.h`. */
//         const std::string header_path = "";
//         /**
//             Build the AST root from the CST node it belongs to, which is what
//             langmaker's own parsers expose, instead of calling a `build(input)`
//             function in the AST namespace.
//         */
//         const bool ast_from_cst = false;
//     };

//     /** Module exporting the AST root, its nodes and the CST. */
//     const res_t write_module(const std::string& langname, const semantics::Schema& schema, const Config& config = {});

//     /** Module exporting the CST only, for languages without a semantics. */
//     const res_t write_cst_module(const std::string& langname, const Config& config = {});

// }
