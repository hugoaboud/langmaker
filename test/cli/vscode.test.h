#pragma once
#include "lib.h"

#include <filesystem>
#include <string>

using namespace cli_case;

namespace cli_vscode_case {

    /** The manifest of the example: one language, which holds a syntax and a semantics. */
    const char* const MANIFEST = R"MANIFEST(name: Zoo
version: 0.2.0
author: Hugo Aboud

languages:

  Zoo:
    syntax: {{PEG}}
    semantics: {{GSF}}
)MANIFEST";

    /** The style sheet of the cases: a type of a node, a modifier, and a pattern of text. */
    const char* const STYLE = R"STYLE(#keyword {
  color: #c678dd
}

@declaration {
  bold: true
}

regex {
  "//.*": keyword
}

semantics {
  Animal: keyword [declaration]
}
)STYLE";

    /** The style sheet of the cases of the colors: a type which an editor holds, a type of the
        sheet which it does not, a meaning no selector of the sheet names, and a modifier. */
    const char* const COLORS = R"STYLE(#comment {
  color: #7f848e
  italic: true
}

#identifier {
  color: #d19a66
}

@definition {
  bold: true
}

#animal {
  color: #123456
  italic: true
}

@beast {
  bold: true
}

regex {
  "//.*": comment
  "cat|dog": animal
}

semantics {
  Animal: identifier [definition]
  Zoo: identifier
  Prey: animal [beast]
}
)STYLE";

    /** The manifest of a language of syntax only: a language may hold no semantics. */
    const char* const ONLY_SYNTAX = R"MANIFEST(name: Zoo
languages:

  Zoo:
    syntax: {{PEG}}
)MANIFEST";

    /** The style sheet of the live server: a type of a node, and patterns of the text. */
    const char* const LIVE_LSS = R"LSS(#keyword {
  color: #c678dd
}

regex {
  animal: keyword
  "//.*": comment
}

semantics {
  Animal: keyword
}
)LSS";

    /** The spec of the live server: a section of tests, and the tests of it. */
    const char* const LIVE_LSPEC = R"LSPEC(# The tests of the language

- a document of the language

```
catdog
```

- `syntax error` a document which is not one

```
catdoge
```
)LSPEC";

    /** The manifest of a language of a styling only: its text is styled by its patterns. */
    const char* const ONLY_STYLE = R"MANIFEST(name: Zoo
languages:

  Peg:
    styling: {{LSS}}
)MANIFEST";
}

using namespace cli_vscode_case;

/** A manifest written where the cases live, with the paths of the example read into it. */
static std::string manifest_of(const std::string& name, const std::string& text) {
    std::string held = text;

    // a manifest holds the notations it names, and only those
    const size_t peg = held.find("{{PEG}}");
    if (peg != std::string::npos) held = held.replace(peg, 7, example("zoo.peg"));

    const size_t gsf = held.find("{{GSF}}");
    if (gsf != std::string::npos) held = held.replace(gsf, 7, example("zoo.gsf"));

    const size_t lss = held.find("{{LSS}}");
    if (lss != std::string::npos) held = held.replace(lss, 7, (root() / "langs" / "peg" / "peg.lss").string());

    return written(name, held);
}

/** The text of a file of an extension the cases wrote, or nothing. */
static std::string file_of(const std::string& folder, const std::string& path) {
    return load((std::filesystem::path(folder) / path).string());
}

/** A folder of a custom feature of an extension, as the example of the project writes one. */
static std::string example_impl() {
    return (root() / "examples" / "impl" / "go-to-definition").string();
}

qb_suite(cli_vscode, "cli > vscode", {

    qb_describe("The extension of a project", {

        qb_test("the extension of a manifest is written where it is asked for", {
            const std::string folder = folder_of("plain");
            const Run run = checked(command() + " vscode " + quote(manifest_of("plain.langmaker", MANIFEST)) + " -o " + quote(folder));

            qb_assert(run.code == 0)
            qb_assert(run.err.empty())
            qb_assert(says(run.out, folder))

            // what the editor reads of the extension, and what the build of it reads
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "package.json"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "README.md"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "tsconfig.json"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / ".vscodeignore"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "extension.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "language.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "inspector.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "style.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "offsets.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "config.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "zoo.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "CMakeLists.txt"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "zoo.h"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "zoo.wasm.cpp"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "scripts" / "wasm.js"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "syntaxes" / "zoo.tmLanguage.json"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "style" / "zoo.lss.json"))
        })

        qb_test("a generated extension holds no live server", {
            const std::string folder = (scratch() / "plain").string();

            // the live server is a tool for writing a language, and no feature of a language
            // which is read by an extension: none of its sources is written unless it is asked for
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "live.ts") == false)
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "live") == false)

            const std::string package = file_of(folder, "package.json");
            qb_assert(says(package, "\"command\": \"zoo.live\"") == false)

            const std::string config = file_of(folder, "src/config.ts");
            qb_assert(says(config, "live:") == false)

            const std::string cmake = file_of(folder, "wasm/CMakeLists.txt");
            qb_assert(says(cmake, "add_executable(compiler") == false)
            qb_assert(says(cmake, "_langmaker_compile") == false)

            // the source of the extension holds no code of a live server, and no directive of
            // the build which writes one either
            const std::string extension = file_of(folder, "src/extension.ts");
            qb_assert(says(extension, "LiveServer") == false)
            qb_assert(says(extension, "EXTENSION.live") == false)
            qb_assert(says(extension, "#ifdef LIVE") == false)
        })

        qb_test("the manifest of the extension is the one of its languages", {
            const std::string folder = folder_of("declared");
            const Run run = checked(command() + " vscode " + quote(manifest_of("declared.langmaker", MANIFEST)) + " -o " + quote(folder));
            qb_assert(run.code == 0)

            const std::string package = file_of(folder, "package.json");
            qb_assert(says(package, "\"name\": \"zoo\""))
            qb_assert(says(package, "\"version\": \"0.2.0\""))
            qb_assert(says(package, "\"displayName\": \"Zoo\""))
            // the editor activates the extension for a document of one of its languages
            qb_assert(says(package, "\"onLanguage:zoo\""))
            qb_assert(says(package, "\"scopeName\": \"source.zoo\""))
            qb_assert(says(package, "./syntaxes/zoo.tmLanguage.json"))
            // the commands of the extension, which the palette offers
            qb_assert(says(package, "\"command\": \"zoo.inspect\""))
            qb_assert(says(package, "\"command\": \"zoo.logs\""))
            qb_assert(says(package, "\"title\": \"Show Output\""))
            qb_assert(says(package, "\"command\": \"zoo.restart\""))
            // the inspector shows the tree of a document of a language of the extension
            qb_assert(says(package, "editorLangId =~ /^(zoo)$/"))
            qb_assert(says(package, "\"onCommand:zoo.inspect\""))
            // a generated extension holds no live server unless it is asked for
            qb_assert(says(package, "zoo-live") == false)
            qb_assert(says(package, "\"onCommand:zoo.live\"") == false)
        })

        qb_test("the language of the extension is read by the module of it", {
            const std::string folder = (scratch() / "declared").string();
            const std::string config = file_of(folder, "src/config.ts");

            qb_assert(says(config, "id: \"zoo\""))
            qb_assert(says(config, "wasm: \"zoo.js\""))
            qb_assert(says(config, "style: \"style/zoo.lss.json\""))
            // a language of a gsf holds an ast, and the module of it says that ast
            qb_assert(says(config, "ast: true"))

            const std::string module = file_of(folder, "wasm/zoo.wasm.cpp");
            qb_assert(says(module, "#include \"zoo.h\""))
            qb_assert(says(module, "langmaker_parse"))
            qb_assert(says(module, "langmaker_alloc"))
            qb_assert(says(module, "langmaker_free"))
        })

        qb_test("a language with no gsf is written as the syntax of it only", {
            const std::string folder = folder_of("syntax");
            const Run run = checked(command() + " vscode " + quote(manifest_of("syntax.langmaker", ONLY_SYNTAX)) + " -o " + quote(folder));

            qb_assert(run.code == 0)

            const std::string config = file_of(folder, "src/config.ts");
            qb_assert(says(config, "ast: false"))

            const std::string typings = file_of(folder, "src/zoo.ts");
            qb_assert(says(typings, "export interface CstNode"))
            qb_assert(says(typings, "export interface Animal") == false)
        })

        qb_test("a language of a styling only is styled by the grammar of its text", {
            const std::string folder = folder_of("styled-only");
            const Run run = checked(command() + " vscode " + quote(manifest_of("styled-only.langmaker", ONLY_STYLE)) + " -o " + quote(folder));

            qb_assert(run.code == 0)

            // the language holds no parser, so no module of it is written, and the editor
            // reads it as a grammar alone
            const std::string config = file_of(folder, "src/config.ts");
            qb_assert(says(config, "id: \"peg\""))
            // a language of a grammar alone holds no module, so the extension loads none
            qb_assert(says(config, "wasm:") == false)
            qb_assert(says(config, "ast: false"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "peg.ts") == false)

            const std::string cmake = file_of(folder, "wasm/CMakeLists.txt");
            qb_assert(says(cmake, "    peg") == false)

            const std::string package = file_of(folder, "package.json");
            qb_assert(says(package, "\"onLanguage:peg\"") == false)
            qb_assert(says(package, "\"path\": \"./syntaxes/peg.tmLanguage.json\""))

            // the patterns of its style are the grammar of its text, as a language of a
            // parser has them
            const std::string grammar = file_of(folder, "syntaxes/peg.tmLanguage.json");
            qb_assert(says(grammar, "\"match\": \"//.*\""))
            qb_assert(says(grammar, "\"name\": \"peg.comment\""))
        })

        qb_test("the extension is written beside the manifest by default", {
            const std::string manifest = manifest_of("beside/.langmaker", ONLY_SYNTAX);
            const Run run = checked(command() + " vscode " + quote(manifest));

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "vscode"))
            qb_assert(std::filesystem::exists(scratch() / "beside" / "vscode" / "package.json"))
        })

        qb_test("the module of a language is built by the project of the extension", {
            const std::string folder = (scratch() / "declared").string();
            const std::string cmake = file_of(folder, "wasm/CMakeLists.txt");

            // the project is a CMake one, built with Emscripten into the folder the
            // extension reads its modules from
            qb_assert(says(cmake, "if(NOT EMSCRIPTEN)"))
            qb_assert(says(cmake, "add_executable(${LANGUAGE} ${LANGUAGE}.wasm.cpp)"))
            qb_assert(says(cmake, "    zoo"))
            qb_assert(says(cmake, "-sEXPORTED_FUNCTIONS=['_langmaker_alloc','_langmaker_parse','_langmaker_cst','_langmaker_free'"))
            qb_assert(says(cmake, "SUFFIX \".js\""))
            // the module is a commonjs one, as the extension which reads it is
            qb_assert(says(cmake, "-sEXPORT_ES6") == false)
            qb_assert(says(cmake, "RUNTIME_OUTPUT_DIRECTORY \"${EXTENSION}/dist\""))

            // what the build reads is not bundled: the module it wrote is
            const std::string ignore = file_of(folder, ".vscodeignore");
            qb_assert(says(ignore, "wasm/**"))
            qb_assert(says(ignore, "src/**"))
        })
    })

    qb_describe("The style of a language", {

        qb_test("the style sheet of a language is read into the manifest of the extension", {
            const std::string folder = folder_of("styled");

            const std::string text =
                std::string("name: Zoo\nversion: 0.2.0\nauthor: Hugo Aboud\n\nlanguages:\n\n  Zoo:\n")
                + "    syntax: " + example("zoo.peg") + "\n"
                + "    semantics: " + example("zoo.gsf") + "\n"
                + "    styling: " + written("zoo.lss", STYLE) + "\n";

            const Run run = checked(command() + " vscode " + quote(written("styled.langmaker", text)) + " -o " + quote(folder));
            qb_assert(run.code == 0)

            const std::string package = file_of(folder, "package.json");
            // a type of a style sheet is a type of the tokens of the language it is written for,
            // and a modifier of it is a modifier of them
            qb_assert(says(package, "{\"id\": \"zoo.keyword\", \"description\""))
            qb_assert(says(package, "{\"id\": \"zoo.declaration\", \"description\""))
            qb_assert(says(package, "editor.semanticHighlighting.enabled"))
            // no color of a sheet is a color of the editor: the extension draws the tokens of a
            // document itself, so that a theme colors no token of a language of the extension
            qb_assert(says(package, "textMateRules") == false)
            qb_assert(says(package, "ColorCustomizations") == false)
            qb_assert(says(package, "semanticTokenScopes") == false)

            // the patterns of the `regex` block are the grammar of the text of the language
            const std::string grammar = file_of(folder, "syntaxes/zoo.tmLanguage.json");
            qb_assert(says(grammar, "\"match\": \"//.*\""))
            qb_assert(says(grammar, "\"name\": \"zoo.keyword\""))

            // the `semantics` block styles the nodes of the ast, through the parser of it
            const std::string style = file_of(folder, "style/zoo.lss.json");
            qb_assert(says(style, "\"name\": \"keyword\""))
            qb_assert(says(style, "\"selector\": \"Animal\""))
            qb_assert(says(style, "\"type\": \"keyword\""))
            qb_assert(says(style, "\"modifiers\": [\"declaration\"]"))
            // a font which a sheet does not declare is a font it says nothing of, so that a
            // modifier which declares it is the one a token is drawn with
            qb_assert(says(style, "{\"name\": \"keyword\", \"color\": \"#c678dd\", \"italic\": null, \"bold\": null"))
        })

        qb_test("a language is drawn by the scopes and the colors of its own sheet", {
            const std::string folder = folder_of("colored");
            const std::string lss = written("colors.lss", COLORS);

            const std::string text =
                std::string("name: Zoo\n\nlanguages:\n\n  Zoo:\n")
                + "    syntax: " + example("zoo.peg") + "\n"
                + "    semantics: " + example("zoo.gsf") + "\n"
                + "    styling: " + lss + "\n";

            const Run run = checked(command() + " vscode " + quote(written("colored.langmaker", text)) + " -o " + quote(folder));
            qb_assert(run.code == 0)

            const std::string package = file_of(folder, "package.json");

            // a type of a sheet is a type of the language it is written for, whatever it is
            // named
            qb_assert(says(package, "{\"id\": \"zoo.comment\", \"description\""))
            qb_assert(says(package, "{\"id\": \"zoo.identifier\", \"description\""))
            qb_assert(says(package, "{\"id\": \"zoo.definition\", \"description\""))
            qb_assert(says(package, "{\"id\": \"zoo.animal\", \"description\""))
            qb_assert(says(package, "{\"id\": \"zoo.beast\", \"description\""))
            // a generated extension holds no live language, so it names no token of one
            qb_assert(says(package, "zoo-live") == false)
            // no type of a sheet is a type of an editor, which the colors of a theme draw
            qb_assert(says(package, "superType") == false)

            // the text of a document is drawn by the patterns of its own grammar, which are the
            // name of the language it is written in
            const std::string grammar = file_of(folder, "syntaxes/zoo.tmLanguage.json");
            qb_assert(says(grammar, "\"name\": \"zoo.comment\""))
            qb_assert(says(grammar, "\"name\": \"zoo.animal\""))

            // a token of a document is drawn in the colors of the sheet of its language, which
            // the extension draws on the document: a color of a theme is no color of a token
            const std::string style = file_of(folder, "src/style.ts");
            qb_assert(says(style, "token_style_of(style, types[type], modifiers.filter((_, at) => (bits & (1 << at)) !== 0))"))
            qb_assert(says(style, "editor.setDecorations(type, one === undefined ? [] : one.ranges)"))
            // a modifier is drawn over the type it is of, and the font it declares is the one the
            // token is drawn with
            qb_assert(says(file_of(folder, "src/language.ts"), "declare(style.modifiers.find((one) => one.name === name))"))
            // no color of a sheet is a rule of the colors of the editor, which says one color for
            // the languages of every extension
            qb_assert(says(package, "textMateRules") == false)
            qb_assert(says(package, "semanticTokenColorCustomizations") == false)
        })

        qb_test("a pattern of a style sheet is a regex, or a rule of the language", {
            const std::string folder = folder_of("styled-rule");

            // `animal` is a rule of the language, and `'cat' / 'dog'` are the terms it reads
            const std::string lss = written("rule.lss",
                "regex {\n  animal: keyword\n  \"//.*\": comment\n}\n");

            const std::string text =
                std::string("name: Zoo\n\nlanguages:\n\n  Zoo:\n")
                + "    syntax: " + example("zoo.peg") + "\n"
                + "    semantics: " + example("zoo.gsf") + "\n"
                + "    styling: " + lss + "\n";

            const Run run = checked(command() + " vscode " + quote(written("rule.langmaker", text)) + " -o " + quote(folder));
            qb_assert(run.code == 0)

            // the pattern of a rule is the terms it reads, and a pattern between quotes is the
            // regex it is
            const std::string style = file_of(folder, "style/zoo.lss.json");
            qb_assert(says(style, "\"selector\": \"(?:cat|dog)\""))
            qb_assert(says(style, "\"selector\": \"//.*\""))

            const std::string grammar = file_of(folder, "syntaxes/zoo.tmLanguage.json");
            qb_assert(says(grammar, "\"match\": \"(?:cat|dog)\""))
        })

        qb_test("a pattern of a style sheet which is no regex is refused", {
            // a rule which names no rule of the language is no pattern of its text
            const std::string unknown = written("unknown-rule.lss", "regex {\n  unknown_rule: keyword\n}\n");
            const std::string text =
                std::string("name: Zoo\n\nlanguages:\n\n  Zoo:\n")
                + "    syntax: " + example("zoo.peg") + "\n"
                + "    styling: " + unknown + "\n";

            const Run run = checked(command() + " vscode " + quote(written("unknown-rule.langmaker", text)) + " -o " + quote(folder_of("styled-unknown")));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "is no regex"))
            qb_assert(says(run.err, "`unknown_rule` is no rule of the language"))

            // a rule which reads a predicate is no pattern of a text either
            const std::string peg = written("predicate.peg", "grammar <- !'x' [a-z]+\n");
            const std::string predicate = written("predicate.lss", "regex {\n  grammar: keyword\n}\n");
            const std::string held =
                std::string("name: Zoo\n\nlanguages:\n\n  Zoo:\n")
                + "    syntax: " + peg + "\n"
                + "    styling: " + predicate + "\n";

            const Run broken = checked(command() + " vscode " + quote(written("predicate.langmaker", held)) + " -o " + quote(folder_of("styled-predicate")));
            qb_assert(broken.code == 1)
            qb_assert(says(broken.err, "is no regex"))
            qb_assert(says(broken.err, "is read by a predicate"))
        })

        qb_test("a language with no style sheet is styled by its grammar alone", {
            const std::string folder = (scratch() / "plain").string();
            const std::string style = file_of(folder, "style/zoo.lss.json");

            qb_assert(says(style, "\"types\": ["))
            qb_assert(says(style, "\"keyword\"") == false)

            const std::string grammar = file_of(folder, "syntaxes/zoo.tmLanguage.json");
            qb_assert(says(grammar, "\"patterns\": ["))
            qb_assert(says(grammar, "\"match\"") == false)
        })
    })

    qb_describe("The live server of the extension", {

        qb_test("the extension reads a language of the workspace with its compiler", {
            const std::string folder = folder_of("live");
            const Run run = checked(command() + " vscode " + quote(manifest_of("live.langmaker", MANIFEST)) + " -o " + quote(folder) + " --live");
            qb_assert(run.code == 0)

            // the sources of the extension are the panel of every command, the live server, and
            // the webview the panels are made of
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "webview.ts"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "live.ts"))

            // the compiler reads a language at run time, so it holds the core of langmaker and
            // the parsers of the notations a language is written in
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "live" / "compiler.wasm.cpp"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "live" / "langmaker.h"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "live" / "peg.h"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "live" / "gsf.h"))
            // the style sheet of a language, and the spec of its tests, are read as well
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "live" / "lss.h"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "wasm" / "live" / "lspec.h"))

            // and it is built beside the modules of the languages of the extension
            // the live language reads the documents which are opened as it, and takes none from a
            // language of the extension, which reads the documents of it with the module of it
            const std::string server = file_of(folder, "src/live.ts");
            qb_assert(says(server, "if (EXTENSION.languages.some((one) => one.id === document.languageId)) return null;"))

            // the source which reads the live language holds its code, and no directive of the
            // build which writes it: the directives are read by the cli, and none is written
            const std::string extension = file_of(folder, "src/extension.ts");
            qb_assert(says(extension, "new LiveServer(root)"))
            qb_assert(says(extension, "#ifdef LIVE") == false)

            const std::string cmake = file_of(folder, "wasm/CMakeLists.txt");
            qb_assert(says(cmake, "add_executable(compiler live/compiler.wasm.cpp)"))
            qb_assert(says(cmake, "_langmaker_compile"))
            qb_assert(says(cmake, "_langmaker_syntax"))
            // what a host calls of the module, which is the style and the spec of a language
            qb_assert(says(cmake, "_langmaker_lss"))
            qb_assert(says(cmake, "_langmaker_style"))
            qb_assert(says(cmake, "_langmaker_spec"))
        })

        qb_test("the live language of the extension is declared with its command", {
            const std::string folder = (scratch() / "live").string();
            const std::string package = file_of(folder, "package.json");

            // a document is read as the live language while the server reads the language of it
            qb_assert(says(package, "\"id\": \"zoo-live\""))
            qb_assert(says(package, "\"aliases\": [\"Zoo Live\"]"))
            qb_assert(says(package, "\"command\": \"zoo.live\""))
            qb_assert(says(package, "\"title\": \"Live Language Server\""))
            qb_assert(says(package, "\"onCommand:zoo.live\""))
            // the live language is highlighted by the sheet of the language it reads
            qb_assert(says(package, "\"[zoo-live]\": { \"editor.semanticHighlighting.enabled\": true }"))

            const std::string config = file_of(folder, "src/config.ts");
            qb_assert(says(config, "live: \"zoo-live\""))
        })

        qb_test("a reference of a document goes to the declaration it names", {
            const std::string folder = (scratch() / "live").string();
            const std::string language = file_of(folder, "src/language.ts");
            const std::string server = file_of(folder, "src/extension.ts");

            // a reference names a node of the type it was read with, which is what the target of
            // it says, and the name of that node is the prop that target names: what the gsf of a
            // language says, and not what a style sheet says of it
            qb_assert(says(language, "const target = reference.target ?? \"\""))
            qb_assert(says(language, "export function definition_in(document: vscode.TextDocument, state: State, position: vscode.Position): vscode.Location | null"))
            qb_assert(says(language, "definition_in(document, this.state_of(document), position)"))

            // a document of a language of the extension goes to a declaration as its language reads
            // it, and a document of the live language as the language which is selected reads it
            qb_assert(says(server, "provideDefinition: (document, position) => language.definition(document, position)"))
            qb_assert(says(server, "provideDefinition: (document, position) => live === null ? null : live.definition(document, position)"))
        })

        qb_test("the compiler of the live server reads a language as it is written", {
            const Program& program = cli_case::live("live");
            qb_assert_or(program.path.empty() == false, std::cout << program.error;)

            const std::string path = document("catdog.txt", "catdog");
            const Run read = cli_case::run(program.path, { example("zoo.peg"), example("zoo.gsf"), path });

            qb_assert(read.code == 0)
            qb_assert(says(read.out, "compile: {\"ok\":true,\"ast\":true}"))
            // a node is named by the rule of the language it is of, as a module of the
            // language says it, and not by the index of the rule
            qb_assert(says(read.out, "\"kind\":\"Zoo\""))
            qb_assert(says(read.out, "\"kind\":\"Animal\""))

            // a document which is not one of the language is what the parser could not read,
            // and the step of the language it was not read at is what says where the error is
            const Run broken = cli_case::run(program.path, { example("zoo.peg"), example("zoo.gsf"), document("catdoge.txt", "catdoge") });
            qb_assert(broken.code == 0)
            qb_assert(says(broken.out, "\"ok\":false"))
            qb_assert(says(broken.out, "\"stage\":\"syntax\""))
            // what the parser read of a document which is being written is the tree of it, so a
            // host draws the parts of it which are read, and marks the ones which are not
            qb_assert(says(broken.out, "\"ast\":{"))
            qb_assert(says(broken.out, "\"text\":\"cat\""))

            // a document whose ast is not built stops at the semantics of the language, which
            // is a step of its own: a test of a semantics error is a test of that step
            const std::string missing = written("missing-prop.gsf", "[Zoo]:\n  animals[] = #Animal(animal.nothing)\nAnimal:\n  type = text_of()\n");
            const Run broken_ast = cli_case::run(program.path, { example("zoo.peg"), missing, path });
            qb_assert(broken_ast.code == 0)
            qb_assert(says(broken_ast.out, "\"stage\":\"semantics\""))

            // a language of no gsf is read as its syntax, and says the cst of a document
            const Run cst = cli_case::run(program.path, { example("zoo.peg"), "-", path });
            qb_assert(cst.code == 0)
            qb_assert(says(cst.out, "compile: {\"ok\":true,\"ast\":false}"))
            qb_assert(says(cst.out, "\"cst\":"))
        })

        qb_test("the compiler of the live server reads the style and the tests of a language", {
            const Program& program = cli_case::live("live");
            qb_assert_or(program.path.empty() == false, std::cout << program.error;)

            const std::string path = document("catdog.txt", "catdog");
            const std::string lss = written("live.lss", LIVE_LSS);
            const std::string lspec = written("live.lspec", LIVE_LSPEC);

            // the style sheet of a language is what the editor draws a document of it with:
            // the types of it, and the nodes and the patterns they are assigned to
            const Run style = cli_case::run(program.path, { example("zoo.peg"), example("zoo.gsf"), path, lss });
            qb_assert(style.code == 0)
            qb_assert(says(style.out, "style: {\"ok\":true"))
            qb_assert(says(style.out, "\"name\": \"keyword\", \"color\": \"#c678dd\""))
            qb_assert(says(style.out, "\"selector\": \"(?:cat|dog)\", \"type\": \"keyword\""))
            qb_assert(says(style.out, "\"selector\": \"//.*\", \"type\": \"comment\""))
            qb_assert(says(style.out, "\"selector\": \"Animal\", \"type\": \"keyword\""))

            // the spec of a language is the tests of it, which the panel of the live server
            // says, and the code of a test is the document it expects something of
            const Run spec = cli_case::run(program.path, { example("zoo.peg"), example("zoo.gsf"), "-", "-", lspec });
            qb_assert(spec.code == 0)
            qb_assert(says(spec.out, "spec: {\"ok\":true"))
            qb_assert(says(spec.out, "\"kind\":\"Section\""))
            qb_assert(says(spec.out, "\"kind\":\"Test\""))
            qb_assert(says(spec.out, "\"text\":\"a document of the language\""))
            qb_assert(says(spec.out, "\"text\":\"syntax error\""))
            qb_assert(says(spec.out, "\"text\":\"catdog\""))
            qb_assert(says(spec.out, "\"text\":\"catdoge\""))

            // a pattern of the sheet which is no regex is said of it, and the patterns which
            // the sheet does hold are read all the same
            const std::string unknown = written("live-unknown.lss", "regex {\n  unknown_rule: keyword\n  \"cat\": keyword\n}\n");
            const Run broken = cli_case::run(program.path, { example("zoo.peg"), example("zoo.gsf"), "-", unknown });
            qb_assert(broken.code == 0)
            qb_assert(says(broken.out, "\"code\":\"PATTERN\""))
            qb_assert(says(broken.out, "the pattern `unknown_rule` is no regex"))
            qb_assert(says(broken.out, "\"selector\": \"cat\", \"type\": \"keyword\""))
        })

        qb_test("a language which is not one is not compiled by the live server", {
            const Program& program = cli_case::live("live");
            qb_assert_or(program.path.empty() == false, std::cout << program.error;)

            const std::string peg = written("not-a-peg.peg", "this is not a peg");
            const Run run = cli_case::run(program.path, { peg, "-" });

            qb_assert(run.code == 0)
            qb_assert(says(run.out, "compile: {\"ok\":false"))
        })
    })

    qb_describe("The custom features of an extension", {

        qb_test("a folder of a feature is written into the extension, and booted by it", {
            const std::string folder = folder_of("impl");
            const Run run = checked(command() + " vscode " + quote(manifest_of("impl.langmaker", MANIFEST))
                + " -o " + quote(folder) + " --impl " + quote(example_impl()));

            qb_assert(run.code == 0)
            qb_assert(run.err.empty())

            // what the command line named is written into the sources of the extension as it is,
            // under the name of the folder of the feature
            const std::string source = load((std::filesystem::path(example_impl()) / "index.ts").string());
            const std::string copied = file_of(folder, "src/impl/go-to-definition/index.ts");
            qb_assert(copied.empty() == false)
            qb_assert(copied == source)

            // the boot of the feature is called by the one of the extension, which is given the
            // languages of it
            const std::string boot = file_of(folder, "src/boot.ts");
            qb_assert(says(boot, "import * as impl_go_to_definition from \"./impl/go-to-definition/index\";"))
            qb_assert(says(boot, "impl_go_to_definition.boot(api);"))
            qb_assert(says(boot, "export interface Boot {"))
            qb_assert(says(boot, "state_of(document: vscode.TextDocument): State | null;"))

            // the extension boots what was written for it once its languages are read
            const std::string extension = file_of(folder, "src/extension.ts");
            qb_assert(says(extension, "import { boot } from \"./boot\";"))
            qb_assert(says(extension, "register_impl(context);"))
            qb_assert(says(extension, "boot({"))
        })

        qb_test("an extension of no feature boots none", {
            const std::string folder = folder_of("impl-none");
            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-none.langmaker", MANIFEST)) + " -o " + quote(folder));

            qb_assert(run.code == 0)

            // the source which boots the features of an extension is written for every one of
            // them, and an extension of none boots nothing and imports nothing beside it
            const std::string boot = file_of(folder, "src/boot.ts");
            qb_assert(says(boot, "this extension holds no custom feature"))
            qb_assert(says(boot, "impl_") == false)
            qb_assert(says(boot, "export function boot(api: Boot): void {"))
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "impl") == false)
        })

        qb_test("the sources of a feature are written whole, and the packages of it are not", {
            const std::string feature = (scratch() / "features" / "checker").string();
            written("features/checker/index.ts", "export function boot(api: any): void {}\n");
            written("features/checker/rules/check.ts", "export const check = 1;\n");
            written("features/checker/node_modules/pkg/index.ts", "export const pkg = 1;\n");
            written("features/checker/.git/HEAD", "ref: refs/heads/main\n");

            const std::string folder = folder_of("impl-whole");
            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-whole.langmaker", MANIFEST))
                + " -o " + quote(folder) + " -i " + quote(feature));

            qb_assert(run.code == 0)

            // a feature is a folder of TypeScript, so what a build of it holds and what the
            // history of it is are no part of the extension
            qb_assert(file_of(folder, "src/impl/checker/index.ts").empty() == false)
            qb_assert(file_of(folder, "src/impl/checker/rules/check.ts").empty() == false)
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "impl" / "checker" / "node_modules") == false)
            qb_assert(std::filesystem::exists(std::filesystem::path(folder) / "src" / "impl" / "checker" / ".git") == false)

            const std::string boot = file_of(folder, "src/boot.ts");
            qb_assert(says(boot, "import * as impl_checker from \"./impl/checker/index\";"))
            qb_assert(says(boot, "impl_checker.boot(api);"))
        })

        qb_test("each folder of a feature is booted by its own name", {
            written("features-a/lint/index.ts", "export function boot(api: any): void {}\n");
            written("features-b/go-to-def/index.ts", "export function boot(api: any): void {}\n");

            const std::string folder = folder_of("impl-many");
            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-many.langmaker", MANIFEST))
                + " -o " + quote(folder)
                + " -i " + quote((scratch() / "features-a" / "lint").string())
                + " " + quote((scratch() / "features-b" / "go-to-def").string()));

            qb_assert(run.code == 0)

            const std::string boot = file_of(folder, "src/boot.ts");
            qb_assert(says(boot, "import * as impl_lint from \"./impl/lint/index\";"))
            qb_assert(says(boot, "import * as impl_go_to_def from \"./impl/go-to-def/index\";"))
            qb_assert(says(boot, "impl_lint.boot(api);"))
            qb_assert(says(boot, "impl_go_to_def.boot(api);"))
        })

        qb_test("a folder of no index.ts is refused", {
            written("empties/feature/notes.md", "nothing is written here\n");

            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-empty.langmaker", MANIFEST))
                + " -o " + quote(folder_of("impl-empty"))
                + " -i " + quote((scratch() / "empties" / "feature").string()));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "cannot read"))
            qb_assert(says(run.err, "index.ts"))
        })

        qb_test("an index.ts which exports no boot is refused", {
            written("silent/feature/index.ts", "export function start(): void {}\n");

            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-silent.langmaker", MANIFEST))
                + " -o " + quote(folder_of("impl-silent"))
                + " -i " + quote((scratch() / "silent" / "feature").string()));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "exports no boot"))
        })

        qb_test("a path which is no folder is refused", {
            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-nofolder.langmaker", MANIFEST))
                + " -o " + quote(folder_of("impl-nofolder"))
                + " -i " + quote((scratch() / "nowhere").string()));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "is no folder of a custom feature"))
        })

        qb_test("two folders of one name are refused", {
            written("twice-a/same/index.ts", "export function boot(api: any): void {}\n");
            written("twice-b/same/index.ts", "export function boot(api: any): void {}\n");

            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-twice.langmaker", MANIFEST))
                + " -o " + quote(folder_of("impl-twice"))
                + " -i " + quote((scratch() / "twice-a" / "same").string())
                + " " + quote((scratch() / "twice-b" / "same").string()));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "are both named same"))
        })

        qb_test("a flag of features with no folder is refused", {
            const Run run = checked(command() + " vscode " + quote(manifest_of("impl-none.langmaker", MANIFEST))
                + " -o " + quote(folder_of("impl-noarg"))
                + " --impl");

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "no folder after --impl"))
        })
    })

    qb_describe("A manifest which is not one", {

        qb_test("a manifest of no language is refused", {
            const std::string path = written("empty.langmaker", "name: Nothing\n");

            const Run run = checked(command() + " vscode " + quote(path));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "names no language"))
        })

        qb_test("a language of neither a syntax nor a styling is refused", {
            const std::string path = written("nosyntax.langmaker", "name: Zoo\nlanguages:\n\n  Zoo:\n    extensions: zoo\n");

            const Run run = checked(command() + " vscode " + quote(path));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "holds neither a syntax nor a styling"))
        })

        qb_test("a language of a semantics and no syntax is refused", {
            // a semantics is read by a syntax, and a styling is no syntax
            const std::string path = written("nosyntax-ast.langmaker",
                "name: Zoo\nlanguages:\n\n  Zoo:\n    semantics: " + example("zoo.gsf")
                + "\n    styling: " + (root() / "langs" / "peg" / "peg.lss").string() + "\n");

            const Run run = checked(command() + " vscode " + quote(path));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "holds a semantics but no syntax"))
        })

        qb_test("a manifest which is not one is refused", {
            const std::string path = written("broken.langmaker", "name\n");

            const Run run = checked(command() + " vscode " + quote(path));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "is not a manifest a project is read of"))
        })

        qb_test("a spec which is not there is refused", {
            const std::string path = written("nospec.langmaker",
                "name: Zoo\nlanguages:\n\n  Zoo:\n    syntax: " + example("zoo.peg")
                + "\n    spec: " + (scratch() / "nowhere.lspec").string() + "\n");

            const Run run = checked(command() + " vscode " + quote(path));
            qb_assert(run.code == 1)
            qb_assert(says(run.err, "cannot read"))
        })

        qb_test("a file which is not there is refused", {
            const Run run = checked(command() + " vscode " + quote((scratch() / "nowhere.langmaker").string()));

            qb_assert(run.code == 1)
            qb_assert(says(run.err, "cannot read"))
        })
    })
})
