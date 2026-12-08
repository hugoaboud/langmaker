# CFGT

Configuration Tree Grammar

A document of CFGT is a tree of keys, written one key to a line: a key is a name, a colon,
and the value written after it, or the keys written below it, indented one level more than
the key. The indent of a key is what says the level it sits at, so a key of a level is read
again after the keys written below it.

Every test below is a document of the notation, and says what reading it says of it.

## Key

- a key of a value

```
name: Langmaker
```

- a key of the keys written below it

```
languages:
  GSF:
    syntax: gsf/gsf.peg
```

- the keys of a level, one to a line

```
name: Langmaker
version: 1.0.0
author: Hugo Aboud
```

## Name

- a name of letters, digits, underscores and dashes

```
file_ext: langmaker
syntax-2: peg/peg.peg
```

- a name which starts with an underscore

```
_hidden: 1
```

## Value

- a value of several words

```
author: Hugo Aboud
```

- a value of a path

```
syntax: langs/peg/peg.peg
```

## Level

- the keys one level below a key

```
languages:
  PEG:
    syntax: peg/peg.peg
```

- the keys of three levels

```
a:
  b:
    c: 1
```

- a level read again after the keys below it

```
languages:
  PEG:
    syntax: peg/peg.peg
  GSF:
    syntax: gsf/gsf.peg
```

- a key of a level after the keys below it

```
a:
  b:
    c: 1
  d: 2
e: 3
```

## Blank line

- a blank line between keys

```
name: Langmaker

version: 1.0.0
```

- a blank line between a key and the keys below it

```
languages:

  PEG:
    syntax: peg/peg.peg
```

- a blank line between the keys of a level

```
languages:
  PEG:
    syntax: peg/peg.peg

  GSF:
    syntax: gsf/gsf.peg
```

- a blank line after the last key

```
name: Langmaker

```

## Comment

- a comment between keys

```
name: Langmaker
// the name of the project
version: 1.0.0
```

- a comment after the value of a key

```
name: Langmaker // the name of the project
```

## Errors

- `syntax error` a key of no colon

```
name Langmaker
```

- `syntax error` a key indented as no key above it is

```
a:
  b: 1
 c: 2
```

- `syntax error` a name which starts with a digit

```
2name: Langmaker
```

- `semantics error` a document of no key

```

```
