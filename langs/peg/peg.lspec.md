# PEG

Parsing Expression Grammar, a meta-grammar for declaring syntax.

Here, it's extended with [Macros](#macro).

## Comment

- a full line comment

```
// comment
grammar <- 'a'
```

- `syntax error` a block comment

```
/* comment */
```

- a comment after a rule

```
grammar <- 'a' // trailing
```

- indented comment

```
  // indented
grammar <- 'a'
```

- a lone slash '/' is not a comment

```
grammar <- '/' '/' 'x'
```

## Rule

- `syntax error` [UNEXPECTED_EOF] grammar

```
grammar
```

- `syntax error` [UNEXPECTED_EOL] grammar\n

```
grammar

```

- `syntax error` [EMPTY_RULE] grammar <-

```
grammar <-
```

- `syntax error` [EMPTY_RULE] grammar <- \n

```
grammar <- 

```

- `syntax error` [UNEXPECTED_EOF] grammar <- 'lite

```
grammar <- 'lite
```

- `syntax error` [UNEXPECTED_EOL] grammar <- 'lite\n

```
grammar <- 'lite

```

- `syntax error` [UNEXPECTED_EOF] grammar <- 'a' \nrule2 <- 'b'\n rule3 <- 

```
grammar <- 'a' 
rule2 <- 'b'
 rule3 <- '
```

- `syntax error` [UNEXPECTED_EOL] grammar <- 'a' \nrule2 <- 'b'\n rule3 <- '\n

```
grammar <- 'a' 
rule2 <- 'b'
 rule3 <- '

```

- `syntax error` [EMPTY_RULE] grammar <- 'a' \nrule2 <- \n rule3 <- 'c

```
grammar <- 'a' 
rule2 <- 
 rule3 <- 'c'
```

- grammar <- 'a' 'b' 'c'

```
grammar <- 'a' 'b' 'c'
```

- grammar <- 'a' \nrule1 <- 'b'\n rule1 <- 'c'

```
grammar <- 'a' 
rule1 <- 'b'
 rule1 <- 'c'
```

## Literal

- grammar <- 'literal'

```
grammar <- 'literal'
```

- grammar <- '\''

```
grammar <- '\''
```

- `'\0'` reads the end of the text

```
grammar <- 'a' '\0'
```

## CharMap

- grammar <- [abc]

```
grammar <- [abc]
```

- grammar <- [a-c]

```
grammar <- [a-c]
```

- grammar <- [-c]

```
grammar <- [-c]
```

- grammar <- [a-]

```
grammar <- [a-]
```

- grammar <- [\n\t\r\0]

```
grammar <- [\n\t\r\0]
```

- grammar <- [\a]

```
grammar <- [\a]
```

- grammar <- [\\]

```
grammar <- [\\]
```

- grammar <- [\[]

```
grammar <- [\[]
```

- grammar <- [\]]

```
grammar <- [\]]
```

- grammar <- [']

```
grammar <- [']
```

- grammar <- [a-c0-4]

```
grammar <- [a-c0-4]
```

- grammar <- [#x20]

```
grammar <- [#x20]
```

- grammar <- [#x20#x09]

```
grammar <- [#x20#x09]
```

## Group

- grammar <- ('a')

```
grammar <- ('a')
```

- grammar <- ('a' 'b' 'c')

```
grammar <- ('a' 'b' 'c')
```

- grammar <- ('a' 'b') 'c' 'd'

```
grammar <- ('a' 'b') 'c' 'd'
```

## Identifier

- grammar <- rule1

```
grammar <- rule1
```

- grammar <- rule1   

```
grammar <- rule1   
```

- grammar <- rule1\n

```
grammar <- rule1
```

- grammar <- rule1 rule3

```
grammar <- rule1 rule3
```

## Or

- grammar <- 'a' / 'b'

```
grammar <- 'a' / 'b'
```

## Macro

- @grammar <- [a-z]+

```
@grammar <- [a-z]+
```

- a rule written without the sign is no macro

```
grammar <- [a-z]+
```

- a macro declares its parameters inside braces

```
@op <- {'A'} [ -~] {'B'}
```

- a parameter may be inside a group

```
@op <- {'A'} ([ -~] {'B'})?
```

- a macro expansion without arguments reads a macro of that name

```
grammar <- @verb [\n]
@verb <- [a-z]+
```

- grammar <- @op{[a-z] [a-z]}

```
grammar <- @op{[a-z] [a-z]} [\n]
@op <- {'A'} [ -~] {'B'}
```

- grammar <- @op{verb verb}

```
grammar <- @op{verb verb}
@op <- {'A'} [ -~] {'B'}
```

- an expansion passes its arguments where the parameters of the macro are

```
grammar <- @op{[a-z] [a-z]} [\n]
@op <- {'A'} [ -~] {'B'}
```

## Stack

- a rule written with the sign is a stack

```
%stack <- [a-z]+
grammar <- %stack
```

- a stack written with two signs keeps its first value

```
%%stack <- [a-z]+
grammar <- %stack
```

- a term which reads a stack

```
grammar <- %stack ':' rule
rule <- %stack ':' rule?
%stack <- [a-z]+
```

- the signs which split the terms of a stack

```
%stack_left <- '#' [0-9] << [a-z]+
%stack_right <- [a-z]+ >> '#' [0-9]
grammar <- %stack_left %stack_right
```

- `syntax error` a stack with no name

```
% <- [a-z]+
grammar <- 'a'
```

## Complex

- grammar <- 'a' / [b] / ('c'/'d') / e

```
grammar <- 'a' / [b] / ('c'/'d') / e
```

## Modifier (Literal)

- rule <- 'a'?

```
rule <- 'a'?
```

- rule <- 'a'? 'b' 'c'?

```
rule <- 'a'? 'b' 'c'?
```

- rule <- 'a'*

```
rule <- 'a'*
```

- rule <- 'a'* 'b' 'c'*

```
rule <- 'a'* 'b' 'c'*
```

- rule <- 'a'+

```
rule <- 'a'+
```

- rule <- 'a'+ 'b' 'c'+

```
rule <- 'a'+ 'b' 'c'+
```

- rule <- 'a'? 'b'* 'c'+

```
rule <- 'a'? 'b'* 'c'+
```

## Modifier (CharMap)

- rule <- [abc]?

```
rule <- [abc]?
```

- rule <- [a]? [b] [c]?

```
rule <- [a]? [b] [c]?
```

- rule <- [abc]*

```
rule <- [abc]*
```

- rule <- [a]* [b] [c]*

```
rule <- [a]* [b] [c]*
```

- rule <- [abc]+

```
rule <- [abc]+
```

- rule <- [a]+ [b] [c]+

```
rule <- [a]+ [b] [c]+
```

- rule <- [a]? [b]* [c]+

```
rule <- [a]? [b]* [c]+
```

## Modifier (Identifier)

- rule0 <- grammar?

```
rule0 <- grammar?
```

- rule0 <- grammar? rule1 rule3?

```
rule0 <- grammar? rule1 rule3?
```

- rule0 <- grammar*

```
rule0 <- grammar*
```

- rule0 <- grammar* rule1 rule3*

```
rule0 <- grammar* rule1 rule3*
```

- rule0 <- grammar+

```
rule0 <- grammar+
```

- rule0 <- grammar+ rule1 rule3+

```
rule0 <- grammar+ rule1 rule3+
```

- rule0 <- grammar? rule1* rule3+

```
rule0 <- grammar? rule1* rule3+
```

## Modifier (Group)

- rule0 <- ('a')

```
rule0 <- ('a')
```

- rule0 <- ('a')?

```
rule0 <- ('a')?
```

- rule0 <- ('a')? ('b') ('c')?

```
rule0 <- ('a')? ('b') ('c')?
```

- rule0 <- ('a')*

```
rule0 <- ('a')*
```

- rule0 <- ('a')* ('b') ('c')*

```
rule0 <- ('a')* ('b') ('c')*
```

- rule0 <- ('a')+

```
rule0 <- ('a')+
```

- rule0 <- ('a')+ ('b') ('c')+

```
rule0 <- ('a')+ ('b') ('c')+
```

## Modifier (Group + Identifier)

- rule0 <- (grammar)

```
rule0 <- (grammar)
```

- rule0 <- (grammar)?

```
rule0 <- (grammar)?
```

- rule0 <- (grammar)? (rule1) (rule3)?

```
rule0 <- (grammar)? (rule1) (rule3)?
```

- rule0 <- (grammar)*

```
rule0 <- (grammar)*
```

- rule0 <- (grammar)* (rule1) (rule3)*

```
rule0 <- (grammar)* (rule1) (rule3)*
```

- rule0 <- (grammar)+

```
rule0 <- (grammar)+
```

- rule0 <- (grammar)+ (rule1) (rule3)+

```
rule0 <- (grammar)+ (rule1) (rule3)+
```

## Errors

- `syntax error` empty rule

```
grammar <- 
a <- 'x'
```

- `syntax error` unexpected end of line

```
grammar <- 'x
y <- 'z'
```

- `syntax error` a rule written with '=' after a complete rule

```
grammar <- 'x'
rule = 'y'
```

- `syntax error` unexpected end of file

```
grammar <- 'x
```
