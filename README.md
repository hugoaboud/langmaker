# Langmaker

A C++ tool for building language parsers from metasyntax notations.

> This tool allows you to easily generate a C++ application that parses formal languages into Abstract Syntax Trees.


## How to Use

### What does it build?

Parsers can be built as:
- Static C++ libraries: `lang.h` + `llang.a`
- Dynamic C++ libraries: `lang.h` + `llang.so`
- Binaries: `lang-cli`
- WASM Binaries + TypeScript wrapper: `lang.wasm` + `lang.ts`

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
langmaker LANGUAGE_NAME EBNF_PATH GSF_PATH
```

This will create a new `LANGUAGE_NAME` directory on the current working dir.
```
mylang/
    include/
        mylang.h
    src/
        mylang.cpp
        cli.cpp
    CMakeLists.txt
    build.sh
```

This directory contains a full C++ project, pre-configured with CMake for building the various formats described above.

For building your language project, enter the language folder and run:

```
sh build.sh
```

This will generate a new folder `LANGUAGE_NAME/build`, where your parser libraries and binaries will be located:

```
lmylang.a
lmylang.so
mylang-cli
mylang.wasm
mylang.ts
```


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

#### Basics

The general syntax of GSF is:

```gsf
ASTNode1:
    prop1 = selector1
    prop2[] = selector2
    ...
ASTNode2:
    prop1 = selector1
    prop2[] = selector2
    ...
```

#### Properties

Properties can either be single or multi (cardinality).

```
single: ...
multi[]: ...
```

When a ast node is created, it's properties start empty.
Then, the parser attempts to fill them by running queries on the cst node children.

- If the property is **single**, it stops on the **first** result
- If the property is **multi**, it reads **all** results (even if it's just 1, or even 0) and adds them to a list

#### Selectors

Selectors specify a rule for selecting CST nodes when traversing the children of a given CST node.
Their output depends on the property cardinality, described below.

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

#### Transformers

Transformers specify how one or more cst nodes resulting from the selector will be processed.

```
shaper(selector)
```

##### Text Of

The `#` shaper can be used to extract the text of a cst node and store it as a string property.

```
#(animal)
#()
```

##### AST Node

The name of a AST Node can be used as a shaper, to instantiate a ast node from the given cst node.

```
Animal(animal)
Animal()
```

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
Animal({
    ...
})
```

#### Example

```gsf
Zoo:
  animals[] = Animal(animal)
Animal:
  type = #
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