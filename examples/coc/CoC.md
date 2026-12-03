### 1. Type Theory

#### `"term"`

A _term_ is a syntax object.

#### `"type"`

A type is a syntax object which describes common characteristics of objects.

A "type" can be thought of as a set that's NOT defined by its elements.
It exists and can be manipulated by itself, unlike sets.

#### `"sort"`

A "sort" is a type whose elements are types.

#### `"inhabit"`

Objects "inhabit" a type which describes their characteristics.

The expression `X:Y` means an object `X` inhabits the type `Y`.

#### `"judgment"`

Typing is a _judgment_ relative to a context `Γ = x₁:A₁, …, xₙ:Aₙ`:

```
Γ ⊢ X : Y

// in context Γ, term X has type Y
```

### 2. Calculus of Constructions

#### "kind"

A _kind_ is a type which inhabits a predefined _sort_ of _kinds_ called `T`.

|||
|-|-|
|README|kind|
|λ-cube|□|
|CoC|large type|

#### `"proposition"`

A _proposition_ is a type which inhabits a predefined _sort_ of _propositions_ called `P`.

|||
|-|-|
|README|proposition|
|λ-cube|⋆|
|CoC|small type|

A construction has many _propositions_, each with a name, all of them inhabit the same _sort_.

> All propositions share the same _sort_: `P`. Unlike in the Calculus of Inductive Constructions, CoC has no separate sort for data, so propositions and "small types" are literally the same thing:
> - Booleans are `∀A:P.A⇒A⇒A`
> - Naturals are `∀A:P.(A⇒A)⇒A⇒A`
>
> Both have _sort_ `P`.

#### `T` and `P`

`T` and `P` are the only existing _sorts_.

|Name|Description|Inhabited By|Inhabits|
|-|-|-|-|
|`T`|The sort of all _kinds_|Kinds (`P`, `A⇒P`, ...) |_no type_|
|`P`|The sort of all _propositions_|Propositions|`T`|

- `P:T` -> The sort of all _propositions_ inhabits the sort `T`.
- `A:P` -> An individual _proposition_ `A` inhabits sort `P`.
- `T:✗` -> `T` has no type. The sole axiom is `P:T`; since no axiom is supplied for T, the ladder terminates here.

> - Since `P : T`, the _sort_ `P` is a _kind_: sorts are degenerate kinds;
> - `T` is the name of a _sort_, never "an arbitrary type";
> - No term can even mention T as a type: ∀x:A.T is unformable;

#### `"variable"`

A variable is a name. It must be declared with a well-typed type:

- `x:A`, with `A:P`
    > `x` is a _proof_ of the proposition A, or an _element_ of data type A;
- `x:P`
    > `x` is a _proposition_, a "type stored in a variable";
- `x:(∀y:A.B)`, with `B:P`
    > `x` is a _predicate_. The non-dependent case is `x:(A→P)`.
- `x:T`
    > IMPOSSIBLE. Declaring a variable requires its type to have a sort, and `T` has none.

#### `"term"`

Everything in the syntax is a _term_.

The theory establishes "levels" of hierarchy between terms:
```
x:A // l0   -   A inhabitant has a type
A:P // l1   -   A type is a proposition
P:T // l2   -   The sort of propositions itself is a type, by CoC axiom
T:✗ // l3   -   T is given
```

The position, level and shape a _term_ assumes in relation to the `:` operator inside an expression is what links it to the concepts presented here.

#### `"proof"`

A term whose type is a _proposition_ is called a _proof_.

Thus, a variable `x:A` such that `A:P`, represents a _proof_ named `x`.

It's called a "proof" because, under the Curry-Howard reading, inhabitation of a proposition _is_ its truth: the term is a witness that the type contains at least one inhabitant.

> λ-abstraction proves ∀/→; application is modus ponens.

#### `"function"`

A _function_ is an object which maps elements from a type into another.

- `λx:A.b` -> Given `x` of type `A`, `b` is the function body.

> - b is any term;
> - If b : B then λx:A. b : ∀x:A. B.
> - Binding: x is bound in b, not in A. Body extends as far right as possible.

A _function_ inhabits a "product type" (dependent product, Π-type; CoC writes it as ∀):

- `∀x:A.B` -> The type of functions mapping `x:A` to `B`, where `B` may depend on `x`.

The sort of `∀x:A.B` is the sort of `B` (either `P` or `T`), provided A itself has a sort.

If the argument `x` is not used (`B` doesn't depend on it), a function is represented as `A → B`.
- `A → B` ≡ `∀x:A.B`, if `B` doesn't depend on `x`.

> - In the logical reading, `A → B` is implication. There is no primitive `⇒`, implication is by definition the non-dependent product.
> - Types are identified modulo β-equivalence: whenever `X : P`, the terms `(λA:P. A→A) X` and `X → X` are the same type.

#### `"application"`

A term can be built by "applying" a term to an argument. This is done by the juxtaposition of terms:

```
term arg
```

> - **β-reduction**: Given `(λx:A.b) a`, it becomes `β b[a/x]`. Applying is substituting.
> - **Typing rule**: Given `f : ∀x:A.B` and `a : A`, then `f a : B[a/x]`. Applying is eliminating ∀.
> (We write t[u/x] for the term t in which the variable x has been replaced by the term u.)


#### `"predicate"`

A _function_ which returns a _proposition_ is called a _predicate_.

```
if      B : P
then    (∀x:A.B) : P

IsEven      : ∀n:Nat.P       // the predicate
IsEven 4    : P              // "4 is even"          — a proposition
h           : IsEven 4       // a proof of it
```

> `∀` is the only proposition-forming operator of the calculus. `∧, ∨, ∃, ¬, ⊥` are not primitive; they are definable by impredicative encoding, e.g. `A ∧ B ≡ ∀C:P. (A ⇒ B ⇒ C) ⇒ C`.

A function whose codomain is a kind other than `P` (e.g. `B = Nat → P : T`) returns predicates (or _kinds_) rather than _propositions_.
In the λ-cube such a function is a type operator / higher-order type family. A codomain of T itself is impossible, since `∀x:A.T` is not well-formed.
```
if      B : T
then    (∀x:A.B) : T

Op          : ∀n:Nat.(Nat → P)   // a type operator: a function from terms to kinds
Op n        : Nat → P            // applying yields a predicate
Op n m      : P                  // ... which yields a proposition
```

> A _proposition_ is the arity-0 case of _predicates_ - a _predicate_ with no arguments.
