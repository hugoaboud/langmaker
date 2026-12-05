// langmaker header: the parser of a language, written out as one header.
//
// The tables a language is read with at run time are the ones a parser of it is written
// out of, so the header a command writes reads exactly the language the cli read it as.

#include "cli/header.h"

namespace langmaker::cli {

    int run_header(const Args& args) {
        if (args.words.size() != 1) {
            return fail("header reads the peg of a language, and the gsf of it when it holds one: see `langmaker header -h`");
        }

        const std::string peg_path = args.words[0];
        const std::string name = name_of(peg_path);
        const std::string output = file_of(args, peg_path, ".h");

        // the tables of the language, read the way a parser of it reads them at run time
        const Read language = read_language(peg_path, args.gsf);
        if (!language.ok()) return fail(language.error, language.errors);

        // the parser of the language, as one header, written out of the tables of it
        const bundler::res_t written = language.semantics != nullptr
            ? bundler::bundle(name, *language.syntax, *language.semantics, args.embed)
            : bundler::bundle(name, *language.syntax, args.embed);
        if (!written.ok) return fail("the parser of " + name + " was not written", written.errors);

        if (!save(output, written.parser)) return fail("cannot write " + output);

        std::cout << output << std::endl;
        return 0;
    }
}
