#include <iostream>
#include "test.h"
#include "../lang/peg.test.h"
#include "../syntax/parser.test.h"
#include "../bundle/syntax.test.h"

// #include "../errors.test.h"
// #include "../syntax/parser.test.h"
#include "../bundle/syntax.test.h"
// #include "../syntax/impl.test.h"
// #include "../syntax/writer.test.h"

// #include "../semantics/parser.test.h"
// #include "../semantics/impl.test.h"
// #include "../semantics/writer.test.h"

// #include "../styling/parser.test.h"
// #include "../styling/writer.test.h"

// #include "../manifest/parser.test.h"

// #include "../vscode/writer.test.h"

// #include "../wasm/writer.test.h"

int main(int argc, char* argv[]) {
    
    test_lang_peg();
    test_syntax_parser();
    test_bundle_syntax();

    // test_errors();
    // test_syntax_parser();
    // test_syntax_impl();
    // test_syntax_writer();
    
    // test_semantics_parser();
    // test_semantics_impl();
    // test_semantics_writer();
    // test_lss_parser();
    // test_lss_writer();
    // test_manifest_parser();
    // test_vscode_writer();
    // test_wasm_writer();
    
    report_test_results();
    return 0;
}
