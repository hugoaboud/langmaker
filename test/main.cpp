#include "syntax/bundler.test.h"
#include "lib/test.h"
#include "lang/peg.test.h"
#include "syntax/parser.test.h"

int main(int argc, char* argv[]) {
    
    test_lang_peg();
    test_syntax_parser();
    test_syntax_bundler();

    report_test_results();
    return 0;
}
