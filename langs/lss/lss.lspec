# LSS

Langmaker Stylesheets

A document of LSS names the styles of a language: a type declares how a node of it looks, a
modifier declares what a node may write beside it, and a scope declares what a node, a prop
or a pattern of text is styled with. Every test below is a document of the notation, and
says what reading it says of it.

## Type

- a type of no param

```
#number {
}

```

- a type of one param

```
#number {
  color: #4296b5
}

```

- a type of two params

```
#comment {
  color: #7f848e
  italic: true
}

```

- a type of several, one after the other

```
#identifier {
  color: #d19a66
}

#operator {
  color: #c678dd
}

```

## Modifier

- a modifier of one param

```
@modifier {
  italic: true
}

```

- a modifier of a text quoted

```
@modifier {
  description: "any text, between quotes"
}

```

## Scope

- a scope of semantics, of one param

```
semantics {
  TypeDecl: identifier
}

```

- a scope of regex, of a pattern quoted

```
regex {
  "#[0-9a-f]+": constant
}

```

## Param

- a param whose key is a selector of a prop

```
semantics {
  TypeParam.key: property
}

```

- a param whose key is a selector of a node

```
semantics {
  AssignDecl.scope: operator
}

```

- a param whose key is a reference to a type

```
semantics {
  ref<TypeDecl>: identifier
}

```

- a param whose key is a reference to a modifier

```
semantics {
  ref<ModifierDecl>: identifier
}

```

- a param of a type and a modifier

```
semantics {
  ModifierDecl: identifier [modifier]
}

```

- a param of two modifiers

```
semantics {
  AssignParam.key: regex [modifier] [italic]
}

```

- a param of no type, which holds a modifier

```
semantics {
  AssignDecl: [modifier]
}

```

## Comment

- a comment of a line of its own

```
// the color of a number
#number {
  color: #4296b5
}

```

- a comment after a param

```
#number {
  color: #4296b5 // the color of a hex number
}

```

- a comment between two declarations

```
#number {
  color: #4296b5
}
// and then the modifiers
@modifier {
  italic: true
}

```

- a blank line between two declarations

```
#number {
  color: #4296b5
}

@modifier {
  italic: true
}

```

## Errors

- `syntax error` a type which is not closed

```
#number {
  color: #4296b5

```

- `syntax error` a param which holds no value

```
#number {
  color:
}

```

- `syntax error` a declaration which holds no braces

```
#number

```

- `syntax error` a declaration which holds no sign

```
number {
  color: #4296b5
}

```

- `syntax error` a scope which is not one

```
styles {
  TypeDecl: identifier
}

```

- `syntax error` a modifier which is not closed

```
semantics {
  ModifierDecl: identifier [modifier
}

```
