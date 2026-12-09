# GSF

General Semantics Form, a meta-grammar for declaring semantics.

A document of GSF says what a rule of a grammar holds, and what of it the ast of a document
is read from: every test below is a document of the notation, and says what reading it says.

## Rule

- a rule of no prop

```
Grammar:

```

- a rule of one prop

```
Grammar:
  name = text_of()

```

- two rules, one after the other

```
Grammar:
  name = text_of()
Rule:
  name = text_of()

```

## Root

- the rule of the brackets is the root of the ast

```
[Grammar]:
  name = text_of()

```

- a root rule among the rules of a document

```
[Grammar]:
  rules[] = #Rule(rule)
Rule:
  name = text_of(ast.name)

```

## Prop

- a prop of one node

```
Grammar:
  rule = #Rule(rule)

```

- a prop of a list of nodes

```
Grammar:
  rules[] = #Rule(rule)

```

- a prop of a map of nodes, by the selector of its keys

```
Grammar:
  rules{name} = #Rule(rule)

```

- a prop of a map of no key, written with empty braces

```
Grammar:
  rules{} = #Rule(rule)

```

- a prop which may hold nothing

```
Grammar:
  name? = text_of()

```

- a prop filled by the first transform which reads something

```
Grammar:
  name = text_of(ast.name) | text_of(name)

```

## Transform

- text_of of the node its selector reads

```
Grammar:
  name = text_of(ast.name)

```

- text_of of the node it is written in, which reads no selector

```
Grammar:
  name = text_of()

```

- value_of of a number

```
Grammar:
  index = value_of(0)

```

- exists of what a selector reads

```
Grammar:
  is_root = exists(ast.root)

```

- an enum of the name of a shaper

```
Grammar:
  kind = enum({literal: literal charmap: charmap})

```

- an enum of the branch a node is of

```
Grammar:
  kind = enum({
    literal: literal
    charmap: charmap
    word: word
  })

```

- a node of the rule it names

```
Grammar:
  content = #Content()

```

- a node of the rule it names, out of what a selector reads

```
Grammar:
  content = #Content(term.content)

```

- a reference to the ast of another node

```
Grammar:
  type? = ref<^* == TypeDecl>(5)

```

- a reference whose ast expression is only a path

```
Grammar:
  type? = ref<TypeDecl>(5)

```

## Selector

- the steps of a selector, joined by dots

```
Grammar:
  name = text_of(a.b.c)

```

- the parent of the node it is read from

```
Grammar:
  name = text_of(^)

```

- the n-th child of a node

```
Grammar:
  name = text_of(0)

```

- an occurrence of a rule

```
Grammar:
  name = text_of(rule[1])

```

- a parent among the steps

```
Grammar:
  name = text_of(a.^.b)

```

- the node it is read from

```
Grammar:
  name = text_of($)

```

- the alternatives of a selector, of which the first which reads something is read

```
Grammar:
  name = text_of(name / id)

```

- the node it is read from as the last alternative of a selector

```
Grammar:
  name = text_of(name / id / $)

```

- alternatives of steps

```
Grammar:
  name = text_of(a.b / c.^)

```

## Shaper

- a shaper of two entries

```
Grammar:
  kind = enum({literal: literal charmap: charmap})

```

- a shaper written of several lines

```
Grammar:
  kind = enum({
    literal: literal
    charmap: charmap
  })

```

- an entry of a shaper which reads no selector

```
Grammar:
  name = enum({none: absent})

```

## Ruleset

- a ruleset of the cases of a node

```
Entry<
  Section: 0.section
  Test: 0.test
>

```

- a case which maps a node of the cst before reading it

```
Entry<
  Section: 0.section
  Test(test): 0.test
>

```

- a case of no read, which is a node of the cst only

```
Entry<
  Section: 0.section
  Test
>

```

- a ruleset after the rules of a document

```
Grammar:
  entries[] = #Entry(line)
Entry<
  Section: 0.section
  Test: 0.test
>

```

## Semantic Ruleset

- a semantic ruleset of the cases of an ast

```
Identifier{
  Cat: ^ == Cat
  Dog: ^ == Dog
}

```

- a case which maps a node of the cst before building it

```
Identifier{
  Cat(cat): ^ == Cat
}

```

- a case which reads a prop of the node it is called on

```
Identifier{
  Cat: name == 'cat'
}

```

- a case which reads any parent of the node it is called on

```
Identifier{
  Cat: ^* == Animal
}

```

- a case which reads the node it is called on

```
Identifier{
  Cat: $ == Animal
}

```

- a case which reads a prop of a parent

```
Identifier{
  Cat: ^.name == 'cat'
}

```

- a case which reads a parent after a prop

```
Identifier{
  Cat: set_val.^.name == 'cat'
}

```

- a case which reads any parent after a prop

```
Identifier{
  Cat: set_val.^*.name == 'cat'
}

```

- a case which holds when a path reads anything

```
Identifier{
  Cat: set_val.name
}

```

- comparisons combined by `and` and `or`

```
Identifier{
  Cat: ^ == Cat and name != 'dog' or $ == Animal
}

```

- comparisons grouped by parentheses

```
Identifier{
  Cat: (^ == Cat or ^ == Dog) and name == 'cat'
}

```

- a comparison to a cst selector, read from the cst node the expression is for

```
Identifier{
  Cat: name == $.name
  Dog: ^*.Animal.name == $.name
}

```

- a reference to the first identifier whose cst name matches the selected one

```
ref<^*.Identifier.name == $.name>(identifier)
```

- a semantic ruleset after the rules of a document

```
Grammar:
  entries[] = #Identifier(line)
Identifier{
  Cat: ^ == Cat
}

```

## Comment

- a comment of a line of its own

```
// the root of the ast
[Grammar]:
  name = text_of()

```

- a comment after a rule and after a prop

```
[Grammar]: // the root of the ast
  name = text_of() // the name of it

```

- a comment inside a ruleset

```
Entry< // the cases of an entry
  Section: 0.section
>

```

## Errors

- `syntax error` a rule which holds no colon

```
Grammar
  name = text_of()

```

- `syntax error` a prop which holds no variant

```
Grammar:
  name =

```

- `syntax error` a transform which is no op, no node and no reference

```
Grammar:
  name = unknown()

```

- `syntax error` a transform written without its parentheses

```
Grammar:
  name = text_of

```

- `syntax error` an alternative which is no selector

```
Grammar:
  name = text_of(name /)

```

- `syntax error` a selector which holds a number and a name

```
Grammar:
  name = text_of(1a)

```

- `syntax error` a ruleset which is not closed

```
Entry<
  Section: 0.section

```

- `syntax error` a root rule which is not closed

```
[Grammar:
  name = text_of()

```

- `syntax error` a semantic ruleset which is not closed

```
Entry{
  Section: ^ == Cat

```

- `syntax error` a case of a semantic ruleset which holds no expression

```
Entry{
  Section:
}

```

- `syntax error` an ast expression written on two lines

```
Entry{
  Section: ^ == Cat
    and $ == Dog
}

```
