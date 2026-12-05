![banner](docs/banner.png)

A C++ tool for building language toolkits.

<!-- TOC -->

- [How to Use](#how-to-use)
  - [What does it build?](#what-does-it-build)
  - [Setup](#setup)
  - [Usage](#usage)
  - [Manifest](#manifest)
  - [CLI](#cli)
- [Notations](#notations)
  - [Syntax: Extended Backus-Naur Form (EBNF)](#syntax-extended-backus-naur-form-ebnf)
    - [Example](#example)
    - [Macros](#macros)
      - [Macro Parameters](#macro-parameters)
      - [Ordering and External Macros](#ordering-and-external-macros)
    - [Stacks](#stacks)
      - [Stack Expanders](#stack-expanders)
      - [Root Permanence](#root-permanence)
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
      - [Ref](#ref)
    - [Variants](#variants)
    - [Shapers](#shapers)
    - [Rulesets](#rulesets)
    - [Example](#example)
  - [Styling: Langmaker Styling Sheet (LSS)](#styling-langmaker-styling-sheet-lss)
  - [Spec: Langmaker Spec (LSPEC)](#spec-langmaker-spec-lspec)
    - [Declarations](#declarations)
    - [Output](#output)
    - [Meta grammar extension](#meta-grammar-extension)
- [Examples](#examples)
- [Description](#description)
  - [AST Errors](#ast-errors)
  - [WASM and TypeScript](#wasm-and-typescript)
  - [VSCode Extension](#vscode-extension)
    - [Errors](#errors)
    - [Diagnosing highlighting](#diagnosing-highlighting)

<!-- /TOC -->

## How to Use

### What does it build?

This tool generates language parsers, checkers, and toolkits (such as TextMate grammars and LSPs) from a set of meta-grammars.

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
  EBNF:
    file_ext: ebnf
    style: style/ebnf.lss
```

> A language with `style` but no `syntax` is highlighted by the patterns of its sheet only, which is how the [EBNF](#notations) meta grammar is styled. The language `id` is its name lowercased and dashed (`Langmaker Manifest` → `langmaker-manifest`), and `file_ext` is what activates it in the editor.
>
> Two languages cannot claim the same extension, and a `semantics` without a `syntax` fails the build with the reason.
>
> The manifest itself is parsed by generated parsers, like every other notation: [`schema/lmnft.ebnf`](schema/lmnft.ebnf), [`schema/lmnft.gsf`](schema/lmnft.gsf) and [`schema/style/lmnft.lss`](schema/style/lmnft.lss), built by the `make-lmnft-syntax` and `make-lmnft-semantics` CMake targets into `src/manifest/`.

### CLI

`langmaker` reads a language out of the notation it is written in, and does one thing with
it: every command takes the peg of a language, the gsf of it when its ast is asked for, and
writes, or tests, or says what it was asked for.

```
langmaker header <lang.peg> [lang.gsf] [-o <path>] [-e]
langmaker wasm   <lang.peg> [lang.gsf] [-o <path>] [-e]
langmaker vscode <path/.langmaker> [-o <path>]
langmaker test   <lang.peg> [lang.gsf] <lang.lspec>
langmaker parse  <lang.peg> [lang.gsf] [--json] <input>
```

| Command | What it does |
| --- | --- |
| `header` | Writes the parser of a language as one header, which holds its tables, and the ast of its gsf when one is given. |
| `wasm` | Writes the parser of a language as the module a wasm host reads, `<lang>.wasm.cpp`, which includes `<lang>.h`, and the typings of the ast it says of a document, `<lang>.ts`. `-e` writes the header inside the module, so one file holds the language whole. |
| `vscode` | Writes a VS Code extension for the languages a manifest lists, beside the manifest: the TextMate grammar of each notation, its style as semantic tokens, the modules which read them, and an inspector of their trees. |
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
    syntaxes/         the TextMate grammar of each language, and its configuration
    style/            the style sheet of each language, as json
    wasm/             the project which builds the module of each language
```

## Notations

Langmaker offers support for 3 types of meta-grammar, one for each aspect of the language;

### Syntax: Extended Backus-Naur Form (EBNF)

[EBNF](https://en.wikipedia.org/wiki/Extended_Backus%E2%80%93Naur_form) is metasyntax notation used to express a context-free grammar.

It defines how characters will be grouped into a `Concrete Syntax Tree` (CST).

#### Example

```ebnf
grammar <- animal+
animal <- 'cat'|'dog'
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

#### The end of the text

A text ends with the byte `0`, which is no part of it. A literal of that byte is how a grammar reads the end of the text, so a rule may require the text to end where it stopped:

```ebnf
grammar <- 'cat'|'dog' '\0'
```

A literal which holds any other byte reads that text, and a charmap reads the bytes it writes: `[\0]` reads a byte `0` of the text, which a document may hold, and `[#x00]` is no escape of this notation.

#### Macros

Langmaker support a non-standard EBNF feature: macros.

Macros allow defining meta-syntax, which parses text from production rules established while parsing the text.

A rule can be a `macro`, by adding a `@` before it's name
```
@macro <- [a-z]+
```

A _macro_ still acts as a normal production rule, and can be used by other production rules.

```
macro_decl <- '#macro ' macro
```

The parser keeps a map of _macro_ nodes by rule name inside a `Context` object created before parsing starts.
When a _macro_ is parsed, it's added to the map.

A macro can be "expanded" with the `@` operator.
When the parser reaches this rule, it attempts to match any of the previously parsed _macros_ for that rule name.

For example:
```
grammar <- (verb_decl / method)+

@verb <- [a-z]+
verb_decl <- '#verb ' verb [\n]

method <- @verb ' ' [a-z]+ [\n]
```

Which parses:
```
#verb post
#verb get
post card
get card
```

##### Macro Parameters

A _macro_ can declare parameters:
```
@macro <- '<' {'A'} [ -~] {'B'} '>'

// parses: <A+B>
```

Parameter rules, inside `{}`, parse as group rules.
This means a parameter is effectively a group of terms inside the rule, like one defined with `()`.

When a macro with parameters is stored on the map, the text is split so the arguments can be easily filled (they are not stored).

When a macro with parameters is _expanded_, it's arguments must be passed.
The parser uses these arguments to fill the macros stored on the map for that rule name, and attempts to match it.

```
grammar <- (op_decl / expr)+

@op <- {'A'} [ -~] {'B'}
op_decl <- '#op ' op [\n]

expr <- @op{[a-z] [a-z]} [\n]
```

Which parses:
```
#op A+B
#op A*B
q+i
a*z
```

A macro expansion replaces the terms with the macro and it's arguments, so in the example above, the resulting CST children would be:
```
expr <- @op{[a-z] [a-z]} [\n]

expr:
  0 [a-z]
  1 [ -~]
  2 [a-z]
  3 [\n]
```

##### Ordering and External Macros

Macros are resolved in a single-pass parse.
This means that a macro expansion can only use macros declared before it.

The parse function allows receiving a `Context` object, with pre-defined macros.
It's not used for now, but must be implemented as an optional argument to the parse function.

#### Stacks

Langmaker support another non-standard PEG feature: stacks.

A rule can be a `stack`, by adding a `%` before it's name:
```
%stack <- [a-z]+
```

A term can reference a stack, by adding a `%` before it's name:
```
rule <- %stack
```

The parser keeps a stack of the captured value for this term name.
The next time it parses the term, it uses the latest capture from the stack.

So on the following PEG:

```
grammar <- rule+
rule <- %stack ':'
%stack <- [a-z]+
```

It matches anything, since it's acting as a normal term at every depth 0 term:
```
a:bc:def:
```

Now, if `rule` recurses on itself:
```
grammar <- rule
rule <- %stack ':' rule?
%stack <- [a-z]+
```

It matches:
```
a:ab:abc:
``` 
First as <empty>, then as "a", then as "ab".

But not:
```
a:ab:bab:
```

Because bab doesn't match "ab".

##### Stack Expanders

Stack rules can specify "expanders", using `<<` or `>>`:

```
%stack_left <- '#' [0-9] << [a-z]+
%stack_right <- [a-z]+ >> '#' [0-9]
```

The first capture occurs with the terms to the right of `<<`, and to the left of `>>`, which are the stack terms. The other side contains the "expander terms".
The (n>1) capture is performed with `(expander terms) 'stack top as literal'` if `<<` or `'stack top as literal' (expander terms)` if `>>`.

This allows the stack term to grow each time it's captured.

##### Root Permanence

When a stack with expanders is applied to multiple children:

```
grammar <- rule+
rule <- %stack '(' rule* ')'
%stack <- [a-z]+ >> [0-9]
```

It expands the term for each new child, which means the matched term might differ for each child:

```
a(a0()a1())b(b0()b1())
```

A stack rule can be flagged as _root permanent_ by using `%%` instead of `%`:
```
grammar <- rule+
rule <- %stack '(' rule* ')'
%%stack <- [a-z]+ >> [0-9]
```

Which causes two things:
- Once the stack gets it's first element, this element is never removed. And it's used to match all terms of that stack at depth 0.
- Expanders are never recalculated for the same depth.

Which means the example above wouldn't match at "a1" (which differs from "a0") and "b1" and "b" (which differs from "a").

Forcing the syntax to be:
```
a(a0()a0())b(b0()b0())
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
grammar <- (entry | eol)+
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
#Animal()
```

##### Ref

A `ref` transformer puts a reference in the tree instead of a copy: the prop holds
the text it was written with, and the ast selector of the node it names.

```
ref<Type.prop>(selector)
ref<Type.prop>(0)
```

The ast selector starts at a rule and walks the props that lead to the text it
compares with — it has to end on a `text_of` prop, whatever its depth. Once the
cst has become an ast, every reference is resolved to the node its selector names
with that text, so following it is a pointer:

```gsf
[Config]:
  entries[] = #Entry(entry)

Entry:
  key = text_of(key)
  type = ref<Entry.key>(value)
```

`Entry.type` is a reference to the entry whose `key` is the text written in
`value`. A prop that holds a list holds as many references, in the order of the
cst:

```gsf
Group:
  name = text_of(word)

Member:
  modifiers[] = ref<Group.name>(word[1])
  modifier? = ref<Group.name>(word[1])
```

The selector of a reference names a rule and, below it, a `text_of` prop
(`ref<Entry>` alone is an error): a reference is matched by a text, and a rule
without a text prop has none to match.

A reference that names nothing stays unresolved, and the linking reports it as an
error of the tree (`Unresolved reference 'zzz', no Entry.key is named that`), so
a document whose names do not resolve is not silently wrong:

```cpp
auto ast = mylang::build(input);

for (const auto& it : ast.all_errors()) {
    std::cerr << it.to_str() << std::endl;
}
```

A tree can also be linked against others (`ast::link_refs(root, { &other })`),
which is how a file refers to a name declared elsewhere. Each selector is
resolved once per linking, so a document with many references walks its nodes
once per reference transformer.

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

The AST node is the rule itself: a Ruleset is only an alias for a union type, and
no node of its own. Every alternative is written on its own line between `<` and
`>`, and the selector after the `:` is applied to the node passed to the ruleset.
Alternatives are tried in declaration order: the first whose selector is found in
that node is built, and the rule is built from the node that selector maps, so the
selectors of the rule start at that node.

A rule without a selector has an empty selector, which picks the node itself and
makes the alternative a default. Put it last, since nothing below it is ever
reached.

An alternative may map the node it is given with a cst selector of its own, in
parentheses after the rule name: it is applied to the node the ruleset received,
before the selector after the `:` reads that node:

```gsf
Value<
    // the `type_expr` of the node the ruleset was given, then its first term
    TypeExpr(type_expr): 0
    TypeDef: type_def
>
```

The parentheses may be empty, `TypeDef()`, which maps nothing and so changes
nothing: the selector after the `:` then reads the node the ruleset received, the
way it does without any parentheses.

An alternative may also name another ruleset, as `TypeDef` does above: the node is
handed to it, and the case it builds is the case of this ruleset. The rules of that
ruleset are alternatives of this one as well, so there is no union of unions: a
ruleset is always a union of rules, and each rule is one alternative.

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

LSS allows declaring how a given language is styled.

> Like every other notation, langmaker parses it with generated parsers: [`schema/lss.ebnf`](schema/lss.ebnf) describes its concrete syntax and [`schema/lss.gsf`](schema/lss.gsf) its tree, both built by the `make-lss` and `make-lss-ast` CMake targets. `src/styling/parser.cpp` only validates the resulting tree and maps it onto `lss::Schema`.

LSS controls the color of what a language is made of. There are two scopes: `semantics` styles the nodes of the AST, and `regex` produces TextMate patterns for what no parser names.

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

semantics {
  Recipe: [deprecated]
  Procedure: declaration
  Procedure.name: declaration
}

regex {
  "#[0-9A-Fa-f]+": hexcode
}
```

There are 3 types of terms:

- `types (#)`: What type of token the term is.
- `modifiers (@)`: Additional characteristics of a token.
- `assignments`: Assignment of token types and modifiers to ast or regex selectors

Lines that start with `//` are comments.

### Spec: Langmaker Spec (LSPEC)

LSPEC allows declaring unit tests which validate a syntax.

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

A `semantics` assignment links a node of the GSF to a type and, optionally, to modifiers. Either the type or the modifiers (or both) can be given:

```lss
semantics {
  Flag: keyword
  Pair: [deprecated]
}
```

Its selector starts at a rule (or a ruleset) and walks the props that lead to the styled part: `Type` styles the node itself, `Type.name` its `name` prop, and `Type.value.name` the `name` of the node its `value` holds.

```lss
semantics {
  TypeDecl: declaration
  TypeDecl.name: property
  Pair: [deprecated]
}
```

A selector written `ref<Type>` styles the references that resolved to a `Type`, whatever prop holds them, so what a name points at is colored like the name itself:

```lss
semantics {
  TypeDecl.name: declaration
  ref<TypeDecl>: property
}
```

A selector the GSF cannot resolve — an unknown rule, a prop the rule does not declare, or a prop taken past a text — fails the build with the reason. A `ref` selector of a `regex` block is an error too: only an ast holds references.

`regex` assignments are patterns of the TextMate grammar, tried in declaration order. A key between quotes is a regular expression, a key that names a syntax term is turned into one from the EBNF, so `number: number` and `"[0-9]+": number` say the same thing when `number` is `[0-9]+`:

```lss
regex {
  "/\*[^*]*\*+(?:[^/*][^*]*\*+)*/": comment
  number: number
}
```

Every term of a `semantics` selector must exist in the GSF, every `regex` key must be a pattern or a syntax term of the EBNF, and every type and modifier must be declared, otherwise `langmaker` fails with the reason. A `regex` key that cannot become a pattern, because the term is recursive or the language has no syntax at all, is skipped with a warning.

#### Output

The styling sheet produces the `style` folder of the generated project:

```
style/
    mylang.tmLanguage.json
    mylang.lss.json
```

- `mylang.tmLanguage.json` is a [TextMate grammar](https://macromates.com/manual/en/language_grammars). Each `regex` assignment becomes a `pattern`, whose `match` is the pattern as written or the one derived from the EBNF rule, and whose `name` is the LSS type. Patterns are tried in declaration order, so a comment comes before the operator inside it.
- `mylang.lss.json` is the JSON representation of the styling sheet: its `types`, `modifiers`, and the `semantics` and `regex` `assignments`, keyed by selector.

```json
{
  "types": {
    "keyword": {"color": "#c678dd"}
  },
  "modifiers": {
    "deprecated": {"color": "#e06c75", "strikethrough": "true"}
  },
  "assignments": {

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

- `lss` is parsed (CST and AST), so it is styled by its `semantics` assignments, gets diagnostics from its AST errors, and a hover tooltip with the kind of the AST node under the cursor, and what it refers to when it is a reference.
- `gsf` is parsed into a CST only, so it is styled by the `regex` patterns of its sheet, gets diagnostics from its CST errors, and a tooltip with its CST kind.
- `ebnf` has no parser: it is highlighted by the `regex` patterns of [`schema/style/ebnf.lss`](schema/style/ebnf.lss).
- `langmaker-manifest` is parsed too, so the `.langmaker` file of a project is highlighted like the notations it names.

For every language it keeps the tree of an open document in memory, applies the text changes the editor sends (a diff, not the whole file) after a short debounce, and re-parses once.

## Examples

The [`examples/cfg`](examples/cfg) folder contains a small configuration language used as the reference example. It exercises every GSF feature described above, and is documented step by step:

```sh
./build/langmaker examples/cfg
cd examples/cfg/lang
sh build.sh 3
./build/nesoi-cli cfg ../examples/simple.cfg
```

## Description


### AST Errors

An error belongs to the node where it happened, and to that node only: `all_errors()` walks the tree breadth first and gathers the errors of every node once, so an error is never reported by the parents of the node that failed.

```cpp
auto ast = mylang::build(input);

for (const auto& it : ast.all_errors()) {
    std::cerr << it.to_str() << std::endl;
}
```

An `ASTError` holds a code of [`include/errors.h`](include/errors.h) and where it happened (a line and a column). The text of the message is written from the template the code declares when the error is reported, so a tree never stores an error string, and no parser builds error text of its own:

```cpp
const auto errors = ast.all_errors();

for (const auto& it : errors) {
    std::cerr << it.line << ':' << it.column << ' ' << it.code_str() << ' ' << it.message() << std::endl;
}
```

The same header declares the codes of every notation — the ones a generated parser reports (`CST_*` and `AST_*`), and the ones `langmaker` reports while it reads an EBNF, a GSF, an LSS or a manifest (`EBNF_*`, `GSF_*`, `LSS_*`, `LMNFT_*`) — with the refs each message interpolates:

```cpp
errors.push_back(diag::ast_error(err::Code::LSS_MISSING_TYPE, { "cat", "semantics cat: bad" }));
std::cout << errors.back().message() << std::endl; // Missing LSS type '#cat' referenced by 'semantics cat: bad'
```

The tree keeps its errors in one list, and a node holds the range it owns, so a node without errors pays 8 bytes for it instead of a vector.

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

AST nodes inherit from `ASTNode`: `toStr()`, `toJson()`, `hasErrors()`, `errors()`, `allErrors()`, `rule()`, `start()`/`end()`/`text()` (where the node is, read from the text of the tree), `props()` (its props, with the names the GSF gives them), `nodes()` (the node and all of its children) and — for a `ref` prop — `isRef()`, `refValue()`, `refPath()` and `refTarget()` (the node it resolved to). The tree keeps no CST: it holds the text it was parsed from, and a node knows its range in it. CST nodes expose `kind`, `rule`, `term`, `start`, `end`, `children()`, `errors()` and `text(input)`.

Properties are exposed as properties when they hold a single value, and as accessors when they hold a node or a collection: `pick()`, `entries()`, `bykeyKeys()` and `bykeyAt(key)`. Rulesets expose `kind()` plus one `as<Rule>()` per alternative.

### VSCode Extension

When a [styling sheet](#styling-langmaker-styling-sheet-lss) is given, the generated project also contains a VSCode extension:

```
vscode/
    package.json
    extension.js
```

The extension is named after the project, published as its manifest says (`version`, and `author` as it is, not as an id), includes the `README.md` of the project when there is one, and covers every language of the manifest: each one claims its `file_ext`, and offers:

- semantic highlighting for everything the language can name, from the `semantics` assignments of its style sheet: a selector starts at a rule and walks the props below it, so `Type.name` colors the `name` of every `Type`, and `ref<Type>` the references that resolved to one;
- **go to definition**: a reference points at the node it resolved to, so `Ctrl`-clicking (or `F12`) on it jumps to the declaration it names;
- a tooltip with the node under the cursor: its kind, the node it refers to (`TypeDecl{name:'keyword'}`) when it is a reference, and the tree below it — the AST when the language has one, the CST when it does not;
- syntax highlighting before the WASM module is ready, from the TextMate grammar the `regex` assignments produce;
- the types and modifiers of the LSS declared as semantic token types (`semanticTokenTypes` and `semanticTokenModifiers`), so a theme can color them, and `editor.semanticHighlighting.enabled` for each parsed language;
- the colors of the types and modifiers as defaults, each in the place where the LSS uses it: a type or a modifier that a `regex` assignment names becomes a rule of `editor.tokenColorCustomizations.textMateRules`, scoped by its name, and a type or a modifier that a `semantics` assignment names becomes a rule of `editor.semanticTokenColorCustomizations.rules`. A type that no assignment uses is declared but not colored. No theme is exported: a color of the LSS is used only where the theme of the user does not define that scope, type or modifier.
- **Inspect Grammar**, a command that opens a panel beside the editor with both trees of the open document — the CST it was parsed from and the AST built from it — as a tree that folds, filters and follows the file as it changes: a node of the AST is named by the prop that holds it, the way the GSF names it, so a child reads `name: TypeDecl`, and an item of a list or a map prop is named by its index or its key, so it reads `entries[0]: Entry` or `bykey[client]: Section`; the panel opens on the AST when the language has one, and a click on a node reveals the text it holds;
- **Restart Language Support**, a command that loads the WASM modules again and parses every open document with what came back;

```json
"editor.tokenColorCustomizations": {
  "textMateRules": [
    { "scope": "operator", "settings": { "foreground": "#c678dd" } }
  ]
},
"editor.semanticTokenColorCustomizations": {
  "rules": { "property": "#d19a66", "*.deprecated": { "strikethrough": true } }
}
```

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

- an AST node, or one of its props, styled by a `semantics` assignment takes its type and modifiers there;
- the parts of a document the AST does not name are colored by the TextMate patterns of the `regex` assignments, which is also what colors a language that has no AST at all;
- the longest selector wins, so `key: property` styles every `key` node and `entry.key: property` only the ones inside an `entry`;
- tokens of the same range are merged (the first type wins, modifiers are combined) and a token nested in another one wins over it, so a `name` inside a `Type` keeps its own color.

#### Errors

When `langmaker` cannot read one of its inputs it prints every error it found, with the position in the file, the offending line and a caret. Errors are tagged `CST` when they come from the parser and `AST` when they come from validating what was parsed:

```
ERROR: Failed parsing EBNF.
 - Parser error code:EBNF_SYNTAX_ERROR
 - EBNF error code:EBNF_UNEXPECTED_EOL
 - Errors:
     mylang.ebnf:2:14 (CST) Unexpected end of line, expected a rule
       word <- 'abc
                    ^
```

An error belongs to the node where the innermost term could not be read, and a node never repeats what one of its children already said: the rule that needed a whole line stays quiet when the literal inside it is what failed. A parser in `continue` mode reads the whole input anyway, so a mistake only costs the text it covers — what no rule can read is reported as `Unexpected text`, once, where the unreadable run starts.

```
ERROR: Failed parsing LSS.
 - LSS error code:LSS_MISSING_TYPE
 - Errors:
     mylang.lss (AST) Missing LSS type '#missing' referenced by 'regex flag: missing'
```

Errors that only make sense for the whole file, like a rule that references a rule that does not exist or a missing root rule, are printed without a position:

```
ERROR: Failed parsing GSF.
 - Parser error code:GSF_SEMANTICS_ERROR
 - GSF error code:GSF_MISSING_RULE
 - Errors:
     mylang.gsf (AST) Missing AST rule 'Missing'
```

#### Diagnosing highlighting

Semantic tokens are drawn *over* the TextMate ones and arrive a moment after a document is opened, so a file is first colored by the grammar and then re-colored by the parser. A semantic token whose type the active theme does not color is painted with the color the LSS declares, since the extension contributes those colors as defaults.

To see what is going on, open the **Output** panel and pick the channel named after the language (`mylang`). The extension logs, for each activation:

- the paths it loaded, and whether they were found;
- the semantic tokens legend, the number of semantics and regex assignments, and the types that have no color;
- `editor.semanticHighlighting.enabled`, and the effective `editor.semanticTokenColorCustomizations` (the contributed defaults and your own values) — if the defaults are missing, the extension was not installed correctly;

and, for each parsed document: its size, node count, AST errors, number of tokens emitted and the time it took. Failures and exceptions are reported there instead of silently leaving the file unhighlighted.

