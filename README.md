![banner](docs/banner.png)

A C++ tool for building language toolkits.

<!-- TOC -->

- [Notations](#notations)
  - [Syntax: Parsing Expression Grammar (PEG)](#syntax-parsing-expression-grammar-peg)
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
      - [Self](#self)
      - [Alternatives](#alternatives)
    - [Comments](#comments)
    - [Transformers](#transformers)
      - [Text Of](#text-of)
      - [Value Of](#value-of)
      - [Exists](#exists)
      - [Enum](#enum)
      - [Rule](#rule)
      - [Ref](#ref)
    - [Variants](#variants)
    - [Shapers](#shapers)
    - [Rulesets](#rulesets)
    - [Semantic Rulesets](#semantic-rulesets)
    - [Example](#example)
  - [Spec: Langmaker Spec (LSPEC)](#spec-langmaker-spec-lspec)
  - [Styling: Langmaker Styling Sheet (LSS)](#styling-langmaker-styling-sheet-lss)

<!-- /TOC -->

> This document describes the meta-grammars used by Langmaker to declare a language toolkit. Usage details are better found in [docs/CLI.md] and [docs/ENVIRONMENT.md].

## Notations`

Langmaker offers 5 grammars, each for a different goal:

- **PEG**: Parsing Expression Grammar
  > Used for declaring a language _syntax_ (how a text becomes a CST).
- **GSF**: General Semantics Form
  > Used for declaring a language _semantics_ (how a CST becomes a AST).
- **LSPEC**: Language Specification
  > Used for declaring _tests_ for a language.
- **LSS**: Language Style Sheet
  > Used for declaring the _styling_ of a language (how an editor colors each token).
- **CFGT**: Configuration Tree
  > Used for declaring a _project_ containing one or more languages.

### Syntax: Parsing Expression Grammar (PEG)

[PEG](https://en.wikipedia.org/wiki/Parsing_expression_grammar) is a grammar for describing formal languages. 

It defines how characters will be grouped into a `Concrete Syntax Tree` (CST).

#### Example

```ebnf
grammar <- animal+
animal <- 'cat' / 'dog'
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

#### Macros

Langmaker support a non-standard EBNF feature: macros.

Macros allow defining meta-syntax, which parses text from production rules established while parsing the text.

A rule can be a `macro`, by adding a `@` before it's name
```peg
@macro <- [a-z]+
```

A _macro_ still acts as a normal production rule, and can be used by other production rules.

```peg
macro_decl <- '#macro ' macro
```

The parser keeps a map of _macro_ nodes by rule name inside a `Context` object created before parsing starts.
When a _macro_ is parsed, it's added to the map.

A macro can be "expanded" with the `@` operator.
When the parser reaches this rule, it attempts to match any of the previously parsed _macros_ for that rule name.

For example:
```peg
grammar <- (verb_decl / method)+

@verb <- [a-z]+
verb_decl <- '#verb ' verb [\n]

method <- @verb ' ' [a-z]+ [\n]
```

Which parses:
```peg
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

#### Terminal Rules

A rule can hold its text and no node below it, by adding a `#` before its name:
```
#name <- (letter / digit / '_')+
```

The rule is used as any other rule, without the `#`:
```
reference <- name
```

The node of a terminal rule covers the text the rule read, and no node of the terms of it
is a node of the tree. A rule which is read for its text, which is what `text_of` reads,
is a text of the tree, and a text of the tree is one node.

```
#literal <- ['] [^']* [']
```

A macro rule (`@name`) and a stack rule (`%name`) are no terminal rules: what they read is
the terms of them.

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

##### Self

A term can be `$`, which is the node the selector started at: a walk which steps to it stays where it is. It composes like any other term, so a rule reads the node it was given as well as the children of it:

```gsf
Entry:
  // the entry itself, which is what the rule was given
  text = text_of($)
  // the name of the entry, or the entry itself when it holds no such child
  name = text_of(name / $)
```

A selector of no term reads the node it is given as well, so `text_of()` and `text_of($)` read the same text: `$` is written where a selector would otherwise read nothing, or where the node itself is one of the alternatives.

##### Alternatives

A selector can be written as more than one _alternative_, separated by `/`. The alternatives are read in the order they are written, and the first one which reads something is the one the property is filled with:

```gsf
Identifier:
  // the `name` child of the identifier, then its `id` child, and then the identifier itself
  name = text_of(name / id / $)
```

An alternative is a selector of its own, so each one is a path of terms of any length:

```gsf
Assign:
  // the name of the second term of the node, or the name of the declaration it is in
  type = text_of(1.name / ^.decl.name)
```

A property of one node is filled with the first alternative which reads something, and a list or a map is filled with every alternative which does: each one reads the nodes of the rule it names wherever they are, so what they read is held in the order the cst holds it:

```gsf
PremiseType:
  // the premise values of the node, and the ones the promise blocks of it hold
  data[] = #PremiseValue(premise_val / promise_block.premise_val)
```

A property which no alternative of the selector reads is a property nothing filled: it is required unless the gsf says it is optional, as any property is.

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

##### Enum

The `enum` transformer names the branch of a shaper which reads something first: what it holds is the name of that branch, and not what the branch reads.

```
enum({
  literal: literal
  charmap: charmap
})
```

A property of an `enum` is held as an `enum` of the branches it names, which the parser of an ast writes for it: a node of the gsf above holds `Kind::LITERAL` for a cst node of a `literal`, `Kind::CHARMAP` for one of a `charmap`, and its `kind_str` says the branch the node is of as the gsf writes it (`"literal"`).

The branches are read in the order they are written, so a branch whose selector reads something hides the ones below it: a branch is written as the case it is, and the one which holds for anything is written last.

An `enum` which is given one selector is an `enum` of one branch, which is named `value`.

##### Rule

The name of a rule can be used as a transformer, to instantiate a ast node from the given cst node.

```
#Animal(animal)
#Animal()
```

##### Ref

A `ref` transformer puts a reference in the tree instead of a copy: the prop holds
the text it was written with, and the AST expression which resolves it.

```
ref<AST expression>(selector)
ref<Type>(0)
ref<^* == Identifier>(identifier)
```

The expression starts on the node built for the rule which contains the reference.
The nodes it reads are what the reference names: `ref<^* == Identifier>(identifier)`
names the `Identifier` ancestors of the node, and `ref<Type>(value)` names the node
of the `Type` prop of it. A prop that holds a list holds as many references as the
cst selector reads, in the order of the cst.

A right value which starts with `$` is a cst selector read from the cst node the
reference selects: `ref<^*.Identifier.name == $.name>(identifier)` names the first
`Identifier` ancestor whose name is the name of the selected cst node.

A reference whose expression reads no node stays unresolved, and the checks of the
ast report it (`Unresolved reference 'zzz', no node matches '^* == Identifier'`), so
a document whose references do not resolve is not silently wrong:

```cpp
auto ast = mylang::build(input);

// what the semantics of the language cannot read of the document, which is a reference to a
// node no rule of the ast built: a name written, and never declared
semantics::Checker checker(input);
const semantics::Checked checked = checker.check(*ast);

for (const auto& it : checked.errors) {
    std::cerr << it.message() << std::endl;
}
```

The checks are the ones of `include/core/semantics/checker.h`, and each of them is a
method of its own, so what a document is checked for is one method more: `check()`
reads the ast of a document which was read at run time, with the tables of the
language, and the ast a generated parser built, which walks itself.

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

Shapers are used in place of selectors, so they are passed to the transformers which read a cst node: a rule names what it builds, and an [enum](#enum) names the branch of each entry of it:

```
#Animal({
    ...
})
```

```
enum({
    type: 2
    color: hex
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

A parser of a gsf holds a ruleset in a `std::variant` of the nodes of its rules, so a
node of one is told at run time with `std::holds_alternative` and `std::get_if`, and
no node carries a kind of its own:

```cpp
for (const auto& one : ast->declarations) {
    if (const auto* held = std::get_if<lss::TypeDecl*>(&one)) { /* a type */ }
}
```

#### Semantic Rulesets

A semantic ruleset is a ruleset which selects an option based on a _AST Expression_, instead of a CST one (as a Ruleset does).

```gsf
DogIdentifier:
  value = text_of()

CatIdentifier:
  value = text_of()

Identifier{
  CatIdentifier: ^ == Cat 
  DogIdentifier: ^ == Dog 
}

Animal:
  name = #Identifier()
```

The first case for which the AST Expressions evaluates to true is used.

> cat
> Dog {}
> Dog { name: ? }
> ? -> ^ -> Dog -> Cat == Dog -> false -> Dog == Dog -> true
> Dog { name: DogIdentifier }

Each case of a semantic ruleset can declare a CST selector for the node which will be used to create the AST node:
```gsf
SemanticRuleset{
  Option1(cst.selector): ast_path == AstRule/'text'
  Option2(cst.selector): ast_path != AstRule/'text'
}
```

An AST expression is either a comparison of an AST Path to an AST rule or a text,
or only an AST Path. A path with no comparison holds when it reads anything at all:

```
Option1(cst.selector): ast_path
Option2(cst.selector): ast_path == AstRule
Option3(cst.selector): ast_path == 'text'
Option3(cst.selector): ast_path == $.cst.path
```

An `AST Path` starts on the node assigned to the rule which contains the expression,
and its terms are either:
  - `^`: the immediate parent node
  - `^*`: any parent node
  - `$`: the node itself
  - prop: some property of the node

The `^` and `^*` terms may appear at any point in a path, not only at its start:
`set_val.^.name` reads the `name` of the parent of the `set_val` node, and
`set_val.^*.name` reads the name of every parent of it.

If the path lands on a node, the right term must be an AST rule (ex: Animal). If it
lands on a text, it must be a text (ex: 'hello'). A right value which starts with
`$` is a cst selector read from the cst node the expression is read for: `$.name`
reads the `name` of that node, and `$.cst.path` reads a path below it. A right value
which starts with `#` is the option of an enum: `type == #A` holds when the `type`
prop of the node is the option `A`.

Multiple expressions can be combined with operators `and` and `or`:
```
ast_path_1 == AstRule1 and ast_path_2 != AstRule2 or ast_path_2 != AstRule2
```

Expression terms are left-associative by default, but can be grouped with `()`:
```
(ast_path_1 == AstRule1 and ast_path_2 != AstRule2) or ast_path_2 != AstRule2
```

> No linebreaks are allowed in a AST expression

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

### Spec: Langmaker Spec (LSPEC)

LSPEC allows declaring unit tests which validate a syntax.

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
  keyword: declaration
}
```

The key of a `regex` assignment is a pattern of the text, written between quotes, or the name of a rule of the language, which is the pattern the terms of that rule expand into: the literals it reads, the characters of its charmaps, the alternatives of its choices, and the groups of what it reads more than once. The rule above is the one a language writes as:

```peg
keyword <- 'recipe' / 'procedure'
```

> A rule which is not a pattern of a text is refused, and says what of it is not one: a macro reads the text of a document at run time, a predicate reads ahead of it, a stack is read with what the terms before it read, and a rule which reads itself is a text of no end.

There are 3 types of terms:

- `types (#)`: What type of token the term is.
- `modifiers (@)`: Additional characteristics of a token.
- `assignments`: Assignment of token types and modifiers to ast or regex selectors

Lines that start with `//` are comments.
