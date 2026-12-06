// langmaker parse: a text, read with the tables of a language.
//
// A language with no gsf holds no ast, so the tree a command says of a text is the cst of
// it: either way, what a command says is what the parser of the notation said of the text.

#include "cli/parse.h"

namespace langmaker::cli {

    namespace {

        /** Says the tree of a document: as a string, or as json when it is asked. A tree as
            a string ends with a line of its own, and one as json does not. */
        template <typename Node>
        void say(const Node& node, const std::string& input, const bool json) {
            if (json) std::cout << node.to_json(input) << std::endl;
            else std::cout << node.to_str(input);
        }
    }

    int run_parse(const Args& args) {
        if (args.words.size() != 2) {
            return fail("parse reads the peg of a language, and the text it reads: see `langmaker parse -h`");
        }

        const std::string peg_path = args.words[0];
        const std::string input = args.words[1];

        // a text which is not one of the language answers with -1, which the cli exits by
        const Read language = read_language(peg_path, args.gsf);
        if (!language.ok()) {
            fail(language.error, language.errors);
            return -1;
        }

        // the text of the document, as the syntax of the language reads it
        const syntax::res_t read = syntax::parse(*language.syntax, input);
        if (read.cst == nullptr) {
            fail("cannot read " + peg_path);
            return -1;
        }

        // a language with no gsf has no ast, so the cst of the document is what is said of it
        if (language.semantics == nullptr) {
            say(*read.cst, input, args.json);

            const bool ok = read.ok;
            if (!ok) fail("the text is not of the language of " + peg_path, read.errors);
            delete read.cst;
            return ok ? 0 : -1;
        }

        // the ast of the document, as the semantics of the language builds it out of the cst
        const semantics::res_t built = semantics::parse(*language.semantics, *read.cst, input);
        const bool ok = read.ok && built.ok;
        // a text the syntax of the language does not read says nothing of the semantics of
        // it: what it could not read is the error of it, and not what follows from it
        const std::vector<err::CST::Error> syntax_errors = read.errors;
        delete read.cst;

        if (built.ast == nullptr) {
            fail(args.gsf + " names no root rule, so no ast is built of the text");
            return -1;
        }

        say(*built.ast, input, args.json);

        // what the checks of the ast say of the text, which is what the semantics of the
        // language cannot read of it: a reference to a node no rule of the ast built
        const semantics::Checked checked = semantics::check(*built.ast, *language.semantics, input);
        delete built.ast;

        // a text which is not one of the language answers with -1, which the cli exits by
        if (!ok && !read.ok) {
            fail("the text is not of the language of " + peg_path, syntax_errors);
            return -1;
        }
        if (!ok) {
            fail("the text is not of the language of " + peg_path, built.errors);
            return -1;
        }
        if (!checked.ok) {
            fail("the text is not of the language of " + peg_path, checked.errors);
            return -1;
        }

        return 0;
    }
}
