#pragma once

#include <string>
#include <utility>
#include <vector>
#include "styling/writer.h"

namespace vscode {

    struct File {
        const std::string path;
        const std::string content;
    };

    typedef std::vector<File> Files;

    struct Language {
        /** Language id: prefixes the style, wasm and syntax files of the language. */
        const std::string name;
        /** Display name; the capitalized id when empty. */
        const std::string display = "";
        /** File extensions of the language, e.g. {".lss"}. */
        const std::vector<std::string> extensions = {};
        /** A wasm parser is shipped with the extension, enabling diagnostics and hover. */
        const bool parser = true;
        /** The wasm module exports an AST, enabling semantic tokens and AST errors. */
        const bool ast = true;
        /** Style sheet of the language. */
        const lss::Schema style = {};
        /** JSON form of the style sheet, shipped with the extension; empty for none. */
        const std::string style_json = "";
        /**
            TextMate grammar of the language, derived from the `regex` assignments
            of its style sheet. Empty means the language has no patterns.
        */
        const std::string grammar = "";
    };

    struct Extension {
        /** Extension id, e.g. "mylang". */
        const std::string name;
        /** Extension display name; the capitalized id when empty. */
        const std::string display = "";
        /** Publisher, e.g. the author of the project; the extension id when empty. */
        const std::string publisher = "";
        /** Version of the extension, e.g. "1.0.0". */
        const std::string version = "";
        /** Contents of the README shipped with the extension; nothing when empty. */
        const std::string readme = "";
        /** Languages the extension supports. */
        const std::vector<Language> languages = {};
    };

    struct res_t {
        const enum Code {
            OK = 0x00,
            INVALID_LANGNAME,
            NO_LANGUAGES
        } code;
        const Files files;
    };

    const std::string extension_id(const std::string& langname);

    /** Extension with one or more languages. */
    res_t write_extension(const Extension& extension);

    /** Single-language extension, as written by the language bundler. */
    res_t write_extension(const std::string& langname, const lss::Schema& style, const std::string& grammar, const std::string& style_json = "");

}
