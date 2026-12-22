## How to Use

### What does it build?

This tool generates language parsers and toolkits from a set of meta-grammars.

The output of the tool is a self-contained, zero-dependency C++ with CMake project.
The tool inlines it's thin parser implementation into an efficient parsing algorithm generated from the meta-grammars.

The resulting CMake project can be built into 5 different artifacts:
- Static C++ libraries: `lang.h` + `llang.a`
- Dynamic C++ libraries: `lang.h` + `llang.so`
- Binaries: `lang-cli`
- WASM Binaries + TypeScript wrapper: `lang.wasm` + `lang.ts`
- VSCode extension: LSP (semantic highlighting, references, tooltips): `vscode/`

### Setup

Make sure you have `GCC` and `CMake`.

Run the command below to build and test the project.

```sh
mkdir build
sh tools/test.sh
```

### Usage

> Read the [Notations](#notations) section for details on how to write the files discussed below.

After building the project, the `langmaker` binary is available on the `build` folder. You can move it around if needed.

A language project must contain a `.langmaker` file, and `langmaker` is run on the directory that holds it:
```
langmaker [PROJECT_DIR] [--on-error=fail|stop|continue]
```

```
langmaker examples/cfg
```

The optional `--on-error` flag sets how the generated parsers react to a property that does not resolve: 
- `fail` builds nothing
- `stop` stops the node at the failing property
- `continue` (the default) keeps every property that resolves.

It also decides what the generated CLI prints when the input has errors (see [CLI](#cli)).

The generated project is a `lang` folder next to the manifest, so a project keeps its manifest, its notations and its examples in one place, and everything the generator writes in another:
```
mylang/
    .langmaker
    mylang.ebnf
    mylang.gsf
    mylang.lss
    lang/
      include/
          mylang.h
          errors.h diag.h cst.h ast.h util/ syntax/ semantics/
      src/
          mylang.cpp
          wasm.cpp
          cli.cpp
      mylang.ts
      style/
          mylang.tmLanguage.json
          mylang.lss.json
      vscode/
          package.json
          extension.js
          syntaxes/
          style/
          wasm/
          README.md
      CMakeLists.txt
      build.sh
```

Every language of the manifest gets its parsers, so one project can hold several languages and one extension can support all of them. `style` and `vscode` are only generated when a language of the manifest has a styling sheet (see [Styling](#styling-langmaker-styling-sheet-lss)), and `vscode` only when the project can produce an extension.

The generated directory contains a full C++ project, pre-configured with CMake for building the various formats described above.

For building your language project, enter the `lang` folder and run:

```
sh build.sh
```

It asks which of the formats you want to build:

```
What do you want to build?
  1) Static library    include/mylang.h + libmylang.a
  2) Dynamic library   include/mylang.h + libmylang.so
  3) Binary            mylang-cli
  4) WASM + TypeScript mylang.wasm + mylang.ts
  5) VSCode extension  mylang.vsix
Choice [1-5]:
```

> Option `5` requires a [styling sheet](#styling-langmaker-styling-sheet-lss): it builds the WASM parser, assembles the extension in the `vscode` folder and packs it into `build/mylang.vsix`, which is installed with `code --install-extension build/mylang.vsix`.

The choice can also be passed as an argument, which is handy for scripts and CI:

```
sh build.sh 3
```

The artifacts are written to the `build` folder:

```
libmylang.a
libmylang.so
mylang-cli
mylang.wasm     (one module per language that has a GSF)
mylang.mjs
mylang.ts
mylang.vsix
```

### Manifest

A language project is described by a `.langmaker` file at its root, a YAML-like file with a fixed structure:

```yaml
name: Langmaker
version: 1.0.0
author: Hugo Aboud

languages:
  Langmaker Manifest:
    file_ext: langmaker
    syntax: lmnft.ebnf
    semantics: lmnft.gsf
    style: style/lmnft.lss
    spec: lmnft.lspec
  EBNF:
    file_ext: ebnf
    style: style/ebnf.lss
```

> A language with `style` but no `syntax` is highlighted by the patterns of its sheet only, which is how the [EBNF](#notations) meta grammar is styled. The language `id` is its name lowercased and dashed (`Langmaker Manifest` → `langmaker-manifest`), and `file_ext` is what activates it in the editor.
>
> Two languages cannot claim the same extension, and a `semantics` without a `syntax` fails the build with the reason.
>
> `spec` names the [lspec](#spec-langmaker-spec-lspec) of the tests of a language, which the live server of an extension built with `--live` reads as the language is written, and runs again whenever one of the files of the language changes. A `spec` which is not there fails the build with the reason.
>
> The manifest itself is parsed by generated parsers, like every other notation: [`schema/lmnft.ebnf`](schema/lmnft.ebnf), [`schema/lmnft.gsf`](schema/lmnft.gsf) and [`schema/style/lmnft.lss`](schema/style/lmnft.lss), built by the `make-lmnft-syntax` and `make-lmnft-semantics` CMake targets into `src/manifest/`.

### CLI

`langmaker` reads a language out of the notation it is written in, and does one thing with
it: every command takes the peg of a language, the gsf of it when its ast is asked for, and
writes, or tests, or says what it was asked for.

```
langmaker header <lang.peg> [lang.gsf] [-o <path>] [-e]
langmaker wasm   <lang.peg> [lang.gsf] [-o <path>] [-e]
langmaker vscode <path/.langmaker> [-o <path>] [--live] [-i <folder>...]
langmaker test   <lang.peg> [lang.gsf] <lang.lspec>
langmaker parse  <lang.peg> [lang.gsf] [--json] <input>
```

| Command | What it does |
| --- | --- |
| `header` | Writes the parser of a language as one header, which holds its tables, and the ast of its gsf when one is given. |
| `wasm` | Writes the parser of a language as the module a wasm host reads, `<lang>.wasm.cpp`, which includes `<lang>.h`, and the typings of the ast it says of a document, `<lang>.ts`. `-e` writes the header inside the module, so one file holds the language whole. |
| `vscode` | Writes a VS Code extension for the languages a manifest lists, beside the manifest: the TextMate grammar of each notation, its style as semantic tokens, the modules which read them, an inspector of their trees, and an output channel which says what it loaded and what it could not read. `--live` adds the live language server, which is a tool for writing a language and is off by default. `-i, --impl` writes the custom features the folders it names hold into the extension. |
| `test` | Runs the tests of an lspec with the tables of the language, and says what they found of it. |
| `parse` | Reads a text, and says the tree of it: the ast of the gsf, or the cst of a language which holds none. A text which is not one of the language answers with `-1`. |

A language with no gsf is a language of syntax only, which every command reads: the second
word of a command line names the gsf when the command reads one word more than the least it
reads, so `langmaker parse zoo.peg zoo.gsf catdog` says the ast of `catdog`, and
`langmaker parse zoo.peg catdog` says the cst of it.

What a command writes is written beside the peg of the language, and `-o, --output` says
where that is: a folder, or the file itself. `-e, --embed` writes what a parser reads inside of
what it writes, so what is written needs nothing beside it: the core for `header`, and the
header of the language for `wasm`.

The `vscode` command reads the manifest of a project, which is a document of the
[CFGT](langs/cfgt/cfgt.peg) notation: a language holds a `syntax`, and may hold a `semantics`
and a `style`. Of it, the extension it writes holds a folder of sources, of which the `src/`
and `wasm/` are not bundled:

```
vscode/
    package.json      what the editor reads of the extension, and what it contributes
    README.md         what it is, and how it is built
    tsconfig.json     how its sources are compiled
    src/              the sources of the extension, and the typings of each language
    src/impl/         with `-i, --impl`: the sources of each custom feature of the extension,
                      which `src/boot.ts` boots when it activates
    syntaxes/         the TextMate grammar of each language, and its configuration
    style/            the style sheet of each language, as json
    wasm/             the project which builds the module of each language
    wasm/live/        with `--live`: the core of langmaker, and the parsers of the notations,
                      which the live server compiles a language of the workspace with
```

The extension reads a document of a language of the project with the module of it, and its
`Show Output` command opens the channel which says what it activated, which module and style
sheet it loaded for each language, how many tokens a document was drawn with, and what it
could not read.

An extension built with `--live` also reads a language which is being written with the live
server of it: the server compiles the language out of the notations of the workspace, so a
language is read as it is written, and the documents of it are read as `Langmaker Live` while
it is selected. A document of a language the extension itself holds is read by the module of
it, and the live language takes none of them. A generated extension holds no live server
unless `--live` asks for it, since it is a tool for writing the language, not a feature of a
language which is read by an extension.

A document of a language is drawn in the colors of the style sheet of it, and not in the colors
of the theme: a token of a document is a token of the language it is of, which the extension
names by that language, so the editor holds no token of it which a theme colors, and the sheet
which is read where the language is written draws the document as it says.

What a language does not say of a document — a check of its own, a definition of a text its
semantics does not resolve, a completion of it — is written in TypeScript, in folders which
`-i, --impl` names: each is copied into `src/impl/` of the extension, and the `boot` of its
`index.ts` is called when the extension activates, which registers what the feature offers of
the editor. See [EXTENDING.md](EXTENDING.md).