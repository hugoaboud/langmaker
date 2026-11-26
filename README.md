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
  - [Examples](#examples)

<!-- /TOC -->

## How to Use

### What does it build?

Parsers can be built as:
- Static C++ libraries: `lang.h` + `llang.a`
- Dynamic C++ libraries: `lang.h` + `llang.so`
- Binaries: `lang-cli`
- WASM Binaries + TypeScript wrapper: `lang.wasm` + `lang.ts`
- Rust crates: `lang.crate`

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

Create a `.ebnf` and a `.gsf` file with the language definitions, then run:
```
langmaker LANGUAGE_NAME EBNF_PATH GSF_PATH [--on-error=fail|stop|continue]
```

The optional `--on-error` flag sets how the generated parser reacts to a property that does not resolve: `fail` builds nothing, `stop` (the default) stops the node at the failing property, and `continue` keeps every property that resolves. It also decides what the generated CLI prints when the input has errors (see [CLI](#cli)).

This will create a new `LANGUAGE_NAME` directory on the current working dir.
```
mylang/
    include/
        mylang.h
    src/
        mylang.cpp
        wasm.cpp
        cli.cpp
    mylang.ts
    CMakeLists.txt
    build.sh
```

This directory contains a full C++ project, pre-configured with CMake for building the various formats described above.

For building your language project, enter the language folder and run:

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
Choice [1-4]:
```

The choice can also be passed as an argument, which is handy for scripts and CI:

```
sh build.sh 3
```

The artifacts are written to the `build` folder:

```
libmylang.a
libmylang.so
mylang-cli
mylang.wasm
mylang.mjs
mylang.ts
```

### CLI

`mylang-cli` parses the text passed as argument and prints the AST, either as a string (`to_str`) or as JSON (`to_json`):

```
./build/mylang-cli "$(cat example.txt)"
./build/mylang-cli --json "$(cat example.txt)"
```

When the input has errors, they are printed to `stderr` and the exit code is non-zero. What is printed to `stdout` on error depends on the `on_error` mode the parser was generated with:

| `OnError` | On error |
| --- | --- |
| `FAIL` | nothing is built, nothing is printed |
| `STOP` | the partially built AST is printed |
| `CONTINUE` | the fully attempted AST is printed |

### AST Errors

Every AST node carries the errors of the CST node it was built from, plus the errors of the semantics parsing (a required property that did not resolve). `all_errors()` gathers the errors of a node and of all of its children:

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

AST nodes inherit from `ASTNode`: `toStr()`, `toJson()`, `hasErrors()`, `errors()` and `allErrors()`. CST nodes expose `kind`, `rule`, `term`, `start`, `end`, `children()`, `errors()` and `text(input)`.

Properties are exposed as properties when they hold a single value, and as accessors when they hold a node or a collection: `pick()`, `entries()`, `bykeyKeys()` and `bykeyAt(key)`. Rulesets expose `kind()` plus one `as<Rule>()` per alternative.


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

A empty selector refers to the parent cst, not one of it's children:

```

```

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
Animal<Cat, Dog>

[Zoo]:
  animals[] = #Animal()
```

The AST node is the rule itself, a Ruleset is only an alias for a union type.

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

## Examples

The [`examples/sandbox`](examples/sandbox) folder contains a small configuration language used as the reference example. It exercises every GSF feature described above, and is documented step by step:

```sh
./build/langmaker sandbox examples/sandbox/syntax.ebnf examples/sandbox/semantics.gsf
sh sandbox/build.sh
./sandbox/build/sandbox-cli "$(cat examples/sandbox/example.sandbox)"
```
