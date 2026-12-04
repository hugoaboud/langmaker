#include "test.h"
#include "core/syntax/parser.test.h"
#include "core/syntax/compiler.test.h"
// #include "core/syntax/bundler.test.h"
// #include "core/semantics/compiler.test.h"
// #include "core/semantics/parser.test.h"
// #include "core/semantics/bundler.test.h"

int main(int argc, char* argv[]) {

    test_syntax_parser();
    test_syntax_compiler();
    // test_syntax_bundler();
    // test_semantics_compiler();
    // test_semantics_parser();
    // test_semantics_bundler();

    report_test_results();
    return 0;
}
