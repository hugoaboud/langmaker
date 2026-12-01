# Langmaker

A C++ tool for building language parsers from metasyntax notations.

> This tool allows you to easily generate C++ code that parses formal languages into Abstract Syntax Trees.

<!-- TOC -->

- [Langmaker](#langmaker)
  - [How to Use](#how-to-use)
    - [What does it build?](#what-does-it-build)
    - [Setup](#setup)
    - [Usage](#usage)
    - [CLI](#cli)
    - [AST Errors](#ast-errors)
    - [WASM and TypeScript](#wasm-and-typescript)
  - [Notations](#notations)
    - [Syntax: Extended Backus-Naur Form (EBNF)](#syntax-extended-backus-naur-form-ebnf)
      - [Example](#example)
    - [Semantics: General Semantics Form (GSF)](#semantics-general-semantics-form-gsf)
      - [Rules](#rules)
      - [Properties](#properties)
      - [Selectors](#selectors)
        - [Rule Name](#rule-name)
        - [Term Index](#term-index)
        - [N-th Occurrence](#n-th-occurrence)
        - [Nested Terms](#nested-terms)
        - [Parent](#parent)
      - [Comments](#comments)
      - [Transformers](#transformers)
        - [Text Of](#text-of)
        - [Value Of](#value-of)
        - [Exists](#exists)
        - [Choice](#choice)
        - [Rule](#rule)
      - [Variants](#variants)
      - [Shapers](#shapers)
      - [Rulesets](#rulesets)
      - [Example](#example)
    - [Styling: Langmaker Styling Sheet (LSS)](#styling-langmaker-styling-sheet-lss)
      - [Declarations](#declarations)
      - [Output](#output)
  - [Examples](#examples)

<!-- /TOC -->

## How to Use

### What does it build?

Generated code is self-contained: the headers it needs (`cst.h`, `ast.h`, `util/string.h`, `syntax/impl.h`, `semantics/impl.h`) are inlined into `inline.h`, which CMake generates into `build/include/` from the very headers langmaker is built with (see `INLINE_ASSETS` in `CMakeLists.txt`), so it cannot drift from them.

The generated CST and AST parsers are both macro driven: `_STX_*` macros describe how text becomes a CST, `_SMT_*` macros describe how a CST becomes an AST, and the implementation of every macro lives in the two `impl.h` headers.

Parsers can be built as:
- Static C++ libraries: `lang.h` + `llang.a`
- Dynamic C++ libraries: `lang.h` + `llang.so`
- Binaries: `lang-cli`
- WASM Binaries + TypeScript wrapper: `lang.wasm` + `lang.ts`
- VSCode extension: `lang` highlighting and semantic highlighting (`vscode/`)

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

A language project is described by a `.langmaker` file, and `langmaker` is run on the directory that holds it:
```
langmaker [PROJECT_DIR] [--on-error=fail|stop|continue]
```

```
langmaker examples/cfg
```

The optional `--on-error` flag sets how the generated parsers react to a property that does not resolve: `fail` builds nothing, `stop` stops the node at the failing property, and `continue` (the default) keeps every property that resolves. It also decides what the generated CLI prints when the input has errors (see [CLI](#cli)).

The project is generated in place, next to the files the manifest names:
```
mylang/
    .langmaker
    mylang.ebnf
    mylang.gsf
    mylang.lss
    include/
        cst.h ast.h util/ syntax/ semantics/
        mylang.h
    src/
        runtime.cpp
        mylang.cpp
        wasm_mylang.cpp
        cli.cpp
    mylang.ts
    style/
        mylang.tmLanguage.json
        mylang.lss.json
    vscode/
        package.json
        extension.js
        syntaxes/ style/ wasm/ README.md
    CMakeLists.txt
    build.sh
```

Every language of the manifest gets its parsers, so one project can hold several languages and one extension can support all of them. `style` and `vscode` are only generated when a language of the manifest has a styling sheet (see [Styling](#styling-langmaker-styling-sheet-lss)), and `vscode` only when the project can produce an extension.

This directory contains a full C++ project, pre-configured with CMake for building the various formats described above.

For building your language project, enter the project folder and run:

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

Option `5` requires a [styling sheet](#styling-langmaker-styling-sheet-lss): it builds the WASM parser, assembles the extension in the `vscode` folder and packs it into `build/mylang.vsix`, which is installed with `code --install-extension build/mylang.vsix`.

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
  EBNF:
    file_ext: ebnf
    style: style/ebnf.lss
```

`name`, `version` and `author` are required, and are what the generated extension is published as. Every language needs a `file_ext`, and what it declares decides what is generated for it:

| Field | Generated |
| --- | --- |
| `syntax` | a syntax parser, from the EBNF |
| `semantics` | a semantics parser, from the GSF (and a WASM module); it needs a `syntax` |
| `style` | a TextMate grammar, a style JSON and the extension providers, from the LSS |

A language with `style` but no `syntax` is highlighted by the patterns of its sheet only, which is how the [EBNF](#notations) meta grammar is styled. The language `id` is its name lowercased and dashed (`Langmaker Manifest` → `langmaker-manifest`), and `file_ext` is what activates it in the editor.

Two languages cannot claim the same extension, and a `semantics` without a `syntax` fails the build with the reason.

The manifest itself is parsed by generated parsers, like every other notation: [`schema/lmnft.ebnf`](schema/lmnft.ebnf), [`schema/lmnft.gsf`](schema/lmnft.gsf) and [`schema/style/lmnft.lss`](schema/style/lmnft.lss), built by the `make-lmnft-syntax` and `make-lmnft-semantics` CMake targets into `src/manifest/`.

### CLI

`mylang-cli` asks for the language to parse, by id, name or file extension, and prints its tree, either as a string (`to_str`) or as JSON (`to_json`):

```
./build/mylang-cli mylang "$(cat example.txt)"
./build/mylang-cli --json mylang "$(cat example.txt)"
```

When the input has errors, they are printed to `stderr` and the exit code is non-zero. What is printed to `stdout` on error depends on the `on_error` mode the parser was generated with:

| `OnError` | On error |
| --- | --- |
| `FAIL` | nothing is built, nothing is printed |
| `STOP` | the partially built AST is printed |
| `CONTINUE` | the fully attempted AST is printed |

### AST Errors

An error belongs to the node where it happened, and to that node only: `all_errors()` walks the tree breadth first and gathers the errors of every node once, so an error is never reported by the parents of the node that failed.

```cpp
auto ast = mylang::build(input);

for (const auto& it : ast.all_errors()) {
    std::cerr << it.to_str() << std::endl;
}
```

An `ASTError` has a `kind` (`SYNTAX` or `SEMANTICS`), the position in the input, and a message.

### WASM and TypeScript

The WASM module requires [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) (`em++` on the `PATH`). `mylang.ts` declares the module and every CST and AST structure:

```ts
import load from "./mylang";

const mylang = await load();

const ast = mylang.parse(input);    // AST root
const cst = mylang.parseCst(input); // CST root

console.log(ast.toJson());
console.log(cst.toJson(input));

ast.delete(); // objects returned by the module own C++ memory
cst.delete();
```

AST nodes inherit from `ASTNode`: `toStr()`, `toJson()`, `hasErrors()`, `errors()`, `allErrors()`, `rule()`, `cst()` (the CST range the node was built from) and `nodes()` (the node and all of its children). CST nodes expose `kind`, `rule`, `term`, `start`, `end`, `children()`, `errors()` and `text(input)`.

Properties are exposed as properties when they hold a single value, and as accessors when they hold a node or a collection: `pick()`, `entries()`, `bykeyKeys()` and `bykeyAt(key)`. Rulesets expose `kind()` plus one `as<Rule>()` per alternative.

### VSCode Extension

When a [styling sheet](#styling-langmaker-styling-sheet-lss) is given, the generated project also contains a VSCode extension:

```
vscode/
    package.json
    extension.js
```

The extension is named after the project, published as its manifest says (`version` and `author`), includes the `README.md` of the project when there is one, and covers every language of the manifest: each one claims its `file_ext`, and offers:

- semantic highlighting for everything the language can name. `semantics` assignments style AST nodes, `syntax` assignments style CST nodes, and both accept a selector with parents;
- syntax highlighting before the WASM module is ready, from the TextMate grammar the `regex` assignments produce;
- the types and modifiers of the LSS declared as semantic token types (`semanticTokenTypes` and `semanticTokenModifiers`), so a theme can color them, and `editor.semanticHighlighting.enabled` for each parsed language;
- the colors of the types and modifiers as defaults of `editor.semanticTokenColorCustomizations`. No theme is exported: a color of the LSS is used only where the theme of the user does not define that type or modifier.

```sh
sh build.sh 5
code --install-extension build/mylang.vsix
```

Option `5` builds `mylang.wasm`, copies the grammar, the styling sheet JSON and the WASM module into the `vscode` folder, and packs it into an installable `build/mylang.vsix`:

```
vscode/
    package.json
    extension.js
    extension.vsixmanifest
    [Content_Types].xml
    syntaxes/mylang.tmLanguage.json
    style/mylang.lss.json
    wasm/mylang.mjs
    wasm/mylang.wasm
```

The `vsix` is a plain ZIP of that folder (`extension.vsixmanifest` + `[Content_Types].xml` at the root, the rest under `extension/`), so no npm package is needed: `python3` packs it, or `zip` when `python3` is missing. To try it without installing, use `code --extensionDevelopmentPath=vscode`.

`extension.js` loads `style/mylang.lss.json` to build the semantic tokens legend (one token type per LSS type, one token modifier per LSS modifier) and calls `parse()` from the WASM module on every change. Both trees are kept in memory and both are styled:

- an AST node styled by a `semantics` assignment takes its type and modifiers there, and its CST node is not styled again by `syntax`;
- every other CST node is styled by `syntax`, which is what colors the parts of a document the AST does not name, and what colors a language that has no semantics at all;
- the longest selector wins, so `key: property` styles every `key` node and `entry.key: property` only the ones inside an `entry`;
- tokens of the same range are merged (the first type wins, modifiers are combined) and a token nested in another one wins over it, so a `name` inside a `Type` keeps its own color.

#### Errors

When `langmaker` cannot read one of its inputs it prints every error it found, with the position in the file, the offending line and a caret. Errors are tagged `CST` when they come from the parser and `AST` when they come from validating what was parsed:

```
ERROR: Failed parsing GSF.
 - Parser error code:1
 - GSF error code:1
 - Errors:
     mylang.gsf:4:1 (CST) eol contains errors
       Broken line
       ^
     mylang.gsf:4:1 (CST) Parsing stopped here, the GSF is incomplete
       Broken line
       ^
```

```
ERROR: Failed parsing LSS.
 - LSS error code:5
 - Errors:
     mylang.lss (AST) Missing LSS type '#missing' referenced by 'syntax flag: missing'
```

Errors that only make sense for the whole file, like a rule that references a rule that does not exist or a missing root rule, are printed without a position:

```
ERROR: Failed parsing EBNF.
 - Parser error code:3
 - EBNF error code:0
 - Errors:
     mylang.ebnf (AST) Invalid CST rule 'letter' referenced by 'a'
```

#### Diagnosing highlighting

Semantic tokens are drawn *over* the TextMate ones and arrive a moment after a document is opened, so a file is first colored by the grammar and then re-colored by the parser. A semantic token whose type the active theme does not color is painted with the color the LSS declares, since the extension contributes those colors as defaults.

To see what is going on, open the **Output** panel and pick the channel named after the language (`mylang`). The extension logs, for each activation:

- the paths it loaded, and whether they were found;
- the semantic tokens legend, the number of syntax/semantics assignments, and the types that have no color;
- `editor.semanticHighlighting.enabled`, and the effective `editor.semanticTokenColorCustomizations` (the contributed defaults and your own values) — if the defaults are missing, the extension was not installed correctly;

and, for each parsed document: its size, node count, AST errors, number of tokens emitted and the time it took. Failures and exceptions are reported there instead of silently leaving the file unhighlighted.


## Notations

In order to create a parser, you must specify both the syntax and the semantics of the language you're parsing. This is done through two different notations, described below.

### Syntax: Extended Backus-Naur Form (EBNF)

[EBNF](https://en.wikipedia.org/wiki/Extended_Backus%E2%80%93Naur_form) is metasyntax notation used to express a context-free grammar.

It defines how characters will be grouped into a `Concrete Syntax Tree` (CST).

#### Example

```ebnf
grammar ::= animal+
animal ::= 'cat'|'dog'
```

The syntax above allows parsing the following string:

```
catdog
```

Into the following CST:

```
[grammar]
    [animal] cat
    [animal] dog
```

### Semantics: General Semantics Form (GSF)

The CST is very closely related to the syntax structure of the grammar, which often differs from the _abstract_ representation which emerges from that structure.

Thus, an `Abstract Syntax Tree` (AST) can be created by parsing nodes of the `CST` into structured nodes.

In order to do that, this repository presents `GSF`, a notation for transforming CSTs into ASTs, through semantic rules.

#### Rules

On GSF, you declare Rules:

```gsf
ASTNode2:
    prop1 = selector1
    prop2[] = selector2
    ...
ASTNode3:
    prop1 = selector1
    prop2[] = selector2
    ...
```

Exactly one rule must be marked as the root, by wrapping its name in brackets. It receives the root CST node, and is the one built by `LANGUAGE_NAME::build`:

```gsf
[ASTNode1]:
    prop1 = selector1
```

Rules without brackets are built from whatever CST node they are given by a [rule transformer](#rule).

#### Properties

Properties can either be single, list or map (cardinality).

```
single = ...
list[] = ...
map{} = {...} ...
```

When a ast node is created, it's properties start empty.
Then, the parser attempts to fill them by running queries on the cst node children.

- If the property is **single**, it stops on the **first** result
- If the property is **list** or **map**, it reads **all** results and adds them to a list or map
- If the property is **map**, it must specify the selector for the map key. It's applied to each result of the selector used by the transformer

Properties can be either required (default) or optional:
```
required = ...
optional? = ...
```

This applies to lists and maps as well. Required lists/maps must have at least 1 element:
```
required_list[] = ...
optional_list[]? = ...
required_map{} = ...
optional_map{}? = ...
```

#### Selectors

Selectors specify a rule for selecting CST nodes when traversing the children of a given CST node.
Their output depends on the property cardinality, described above.

##### Rule Name

A selector can specify the name of a cst rule:

```
animal
```

Rule names start with a letter or `_` and may contain digits and `_`, e.g. `body_0`.

A selector can also name a group the EBNF parser generates for a `( ... )` term: `rule_3` is the group node of the fourth term of rule `rule`. This is how a repeated block is reached, since groups are children of their rule and not of each other:

```
grammar ::= (entry | eol)+
```

```
[Config]:
  entries[] = #Entry(grammar_0)
```

##### Term Index

A selector can specify the index of a cst term:

```
2
```

##### N-th Occurrence

When using Rule Name selectors, it's possible to specify the occurrence index of that selector:

```
animal[0] -> default, first occurrence
animal[2] -> third occurrence of animal on cst
```

##### Nested Terms

A selector can specify nested terms inside of groups, through a _selector path_, separated by `.`:

```
2.animal
animal.1.word
```

##### Parent

A term can be `^`: the parent cst node of the node the property is read from. It composes like any other term, so a rule can read what encloses it:

```gsf
Entry:
  // the entry itself
  key = text_of(key)
  // the name of the section this entry belongs to
  section = text_of(^.name)
  // the section's parent, then its third term
  outer = text_of(^.^.2)
```

`^` works on a complete tree: langmaker links every cst node to its parent once parsing is over, before the AST is built.

#### Comments

Lines can be commented out with `//`. Comments, and lines that only contain whitespace, are dropped from the AST:

```gsf
// Sandbox configuration
[Zoo]:           // the root rule
    // a list of animals
    animals[] = #Animal(animal)  // in CST order
```

#### Transformers

Transformers specify how one or more cst nodes resulting from the selector will be processed.

```
transformer(selector)
```

##### Text Of

The `text_of` transformer can be used to extract the text of a cst node and store it as a string property.

```
text_of(animal)
text_of()
```

##### Value Of

The `value_of` transformer can be used to extract the integer value of a cst node and store it.

```
value_of(index)
```

##### Exists

The `exists` transformer can be used to make a boolean flag true if something exists.

```
exists(mod)
```

##### Choice

The `choice` transformer can be used to make a enum from the first node that exists at a shaper:

```
choice({
  A: 0
  B: 1
})
```

##### Rule

The name of a rule can be used as a transformer, to instantiate a ast node from the given cst node.

```
#Animal(animal)
#Animal()`
```

#### Variants

A prop can have variants:

```
shape = #Square(0) | #Circle(1)
```

When building a variant AST node, the first transformer that returns without errors is taken.

#### Shapers

Shapers create "virtual" CST nodes whose children are the results of multiple selectors:

```
{
    type: 2
    color: hex
}
```

Shapers are used in place of selectors, and can only be passed to AST Node transformers:

```
#Animal({
    ...
})
```

#### Rulesets

A ruleset groups rules together, and can be referenced in a AST Node transformer:

```gsf
Cat:
  name = text_of()
Dog:
  name = text_of()

# one line per alternative, picked by its selector
Animal<
    Cat: 1.cat_decl
    Dog: 1.dog_decl
>

[Zoo]:
  animals[] = #Animal(animal)
```

The AST node is the rule itself, a Ruleset is only an alias for a union type. Every
alternative is written on its own line between `<` and `>`, and the selector after
the `:` is applied to the node passed to the ruleset. Alternatives are tried in
declaration order: the first whose selector is found in that node is built, and the
rule is built from that same node.

A rule without a selector has an empty selector, which picks the node itself and
makes the alternative a default. Put it last, since nothing below it is ever
reached.

#### Example

```gsf
[Zoo]:
  animals[] = #Animal(animal)
Animal:
  type = text_of()
```

The semantics above transforms the following CST:

```
[grammar]
    [animal] cat
    [animal] dog
```

Into the following AST:

```
Zoo{
  animals: [
    Animal{
      type: 'cat',
    },
    Animal{
      type: 'dog',
    },
  ]
}
```

Which can be output as a JSON:

```json
{
  "$": "Zoo",
  "animals": [
    {
      "$": "Animal",
      "type": "cat",
    },
    {
      "$": "Animal",
      "type": "dog",
    },
  ]
}
```

### Styling: Langmaker Styling Sheet (LSS)

LSS allows declaring how a given language is styled. Like every other notation, langmaker parses it with generated parsers: [`schema/lss.ebnf`](schema/lss.ebnf) describes its concrete syntax and [`schema/lss.gsf`](schema/lss.gsf) its tree, both built by the `make-lss` and `make-lss-ast` CMake targets. `src/styling/parser.cpp` only validates the resulting tree and maps it onto `lss::Schema`.

LSS references syntax and semantic terms, and controls their color. There are three scopes: `syntax` styles CST nodes, `semantics` styles AST nodes, and `regex` produces TextMate patterns for what no parser names.

```lss
#comment {
  color: #bbbbbb
}

#declaration {
  color: #0099bb
}

@deprecated {
  color: #ff7700
}

syntax {
  single_line_comment: comment
  multi_line_comment: comment
}

semantics {
  Recipe: [deprecated]
  Procedure: declaration
}

regex {
  "#[0-9A-Fa-f]+": hexcode
}
```

There are 3 types of terms:

- `types (#)`: What type of token the term is.
- `modifiers (@)`: Additional characteristics of a token.
- `assignments`: Assignment of token types and modifiers to syntax, semantic or regex terms

Lines that start with `//` are comments.

#### Declarations

A type or a modifier declares how a token looks. Both take a list of parameters, `color` (`#rgb` or `#rrggbb`) and font styles (`italic`, `bold`, `underline`, `strikethrough`):

```lss
#keyword {
  color: #c678dd
}

@deprecated {
  color: #e06c75
  strikethrough: true
}
```

An `syntax` assignment links a term of the EBNF (`flag`, `number`, `word`, ...) to a type and, optionally, to modifiers. A `semantics` assignment does the same for the rules and rulesets of the GSF (`Config`, `Entry`, `Value`, ...). Either the type or the modifiers (or both) can be given:

```lss
syntax {
  flag: keyword
  word: keyword [deprecated]
}
```

Both scopes accept a selector, a run of terms from the outermost parent to the styled node. `assign.key` styles the `key` nodes that are inside an `assign`, `Declaration.name` the `name` nodes inside a `Declaration`:

```lss
syntax {
  assign.key: property
}

semantics {
  Declaration.name: property
}
```

`regex` assignments are patterns of the TextMate grammar, tried in declaration order. A key between quotes is a regular expression, a key that names a syntax term is turned into one from the EBNF, so `number: number` and `"[0-9]+": number` say the same thing when `number` is `[0-9]+`:

```lss
regex {
  "/\*[^*]*\*+(?:[^/*][^*]*\*+)*/": comment
  number: number
}
```

Every syntax and semantics term referenced by an assignment must exist in the EBNF and GSF of the language, and every type and modifier must be declared, otherwise `langmaker` fails with the reason. A `regex` key that cannot become a pattern, because the term is recursive or the language has no syntax at all, is skipped with a warning.

#### Output

The styling sheet produces the `style` folder of the generated project:

```
style/
    mylang.tmLanguage.json
    mylang.lss.json
```

- `mylang.tmLanguage.json` is a [TextMate grammar](https://macromates.com/manual/en/language_grammars). Each `regex` assignment becomes a `pattern`, whose `match` is the pattern as written or the one derived from the EBNF rule, and whose `name` is the LSS type. Patterns are tried in declaration order, so a comment comes before the operator inside it.
- `mylang.lss.json` is the JSON representation of the styling sheet: its `types`, `modifiers`, and the `syntax`, `semantics` and `regex` `assignments`, keyed by selector.

```json
{
  "types": {
    "keyword": {"color": "#c678dd"}
  },
  "modifiers": {
    "deprecated": {"color": "#e06c75", "strikethrough": "true"}
  },
  "assignments": {
    "syntax": {
      "entry.key": {"type": "property", "modifiers": []}
    },
    "semantics": {
      "Pair": {"type": "", "modifiers": ["deprecated"]}
    },
    "regex": {
      "[0-9]+": {"type": "number", "modifiers": []}
    }
  }
}
```

#### Meta grammar extension

`make_vscode_extension` generates the VSCode extension of the meta grammars, in [`tools/vscode`](tools/vscode), from the manifest of [`schema/`](schema/.langmaker):

```sh
./build/make-vscode-extension
sh tools/vscode/build.sh
```

It reads the same manifest as any project, then writes a single extension with one language per meta grammar:

- `lss` is parsed (CST and AST), so it is styled by its `semantics` and `syntax` assignments, gets diagnostics from its AST errors, and a hover tooltip with the kind of the AST node under the cursor.
- `gsf` is parsed into a CST only, so it is styled by its `syntax` assignments, gets diagnostics from its CST errors, and a tooltip with its CST kind.
- `ebnf` has no parser: it is highlighted by the `regex` patterns of [`schema/style/ebnf.lss`](schema/style/ebnf.lss).
- `langmaker-manifest` is parsed too, so the `.langmaker` file of a project is highlighted like the notations it names.

For every language it keeps the tree of an open document in memory, applies the text changes the editor sends (a diff, not the whole file) after a short debounce, and re-parses once.

## Examples

The [`examples/sandbox`](examples/sandbox) folder contains a small configuration language used as the reference example. It exercises every GSF feature described above, and is documented step by step:

```sh
./build/langmaker sandbox examples/sandbox/syntax.ebnf examples/sandbox/semantics.gsf
sh sandbox/build.sh
./sandbox/build/sandbox-cli "$(cat examples/sandbox/example.sandbox)"
```
