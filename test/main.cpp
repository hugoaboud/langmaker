#include "test.h"

#include "core/syntax/parser.test.h"
#include "core/syntax/compiler.test.h"
#include "core/syntax/bundler.test.h"

#include "core/semantics/parser.test.h"
#include "core/semantics/compiler.test.h"
#include "core/semantics/bundler.test.h"

#include "cli/parser.test.h"
#include "cli/lspec.test.h"

#include "lang/peg.test.h"
#include "lang/gsf.test.h"
#include "lang/lss.test.h"
#include "lang/cfgt.test.h"

int main(int argc, char* argv[]) {
    test_syntax_parser();
    test_syntax_compiler();
    test_syntax_bundler();
    test_semantics_parser();
    test_semantics_compiler();
    test_semantics_bundler();
    test_cli_parser();
    test_cli_lspec();

    test_lang_peg();
    test_lang_gsf();
    test_lang_lss();
    test_lang_cfgt();

    report_test_results();
    return 0;
}
