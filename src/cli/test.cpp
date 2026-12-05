// langmaker test: the tests of an lspec, run with the tables of a language.
//
// The cases of an lspec are the cases of the suite of the project, so a command says of a
// language what the suite of it says, and answers with the code the last of them answers by.

#include "cli/test.h"

namespace langmaker::cli {

    int run_test(const Args& args) {
        if (args.words.size() != 2) {
            return fail("test reads the peg of a language, and the lspec of its tests: see `langmaker test -h`");
        }

        const std::string peg_path = args.words[0];
        const std::string lspec_path = args.words[1];

        const std::string peg_text = load(peg_path);
        if (peg_text.empty()) return fail("cannot read " + peg_path);

        // a language with no gsf is tested by its syntax only, and its tests say so
        const std::string gsf_text = args.gsf.empty() ? "" : load(args.gsf);
        if (!args.gsf.empty() && gsf_text.empty()) return fail("cannot read " + args.gsf);

        if (gsf_text.empty()) test(peg_text, lspec_path);
        else test(peg_text, gsf_text, lspec_path);

        report_test_results();
        return ::test::error == 0 ? 0 : 1;
    }
}
