# Calculus of Inductive Constructions

The Calculus of Inductive Constructions (CIC, also written CiC) is an extension of CoC.
It includes primitive inductive definitions: a declaration form that adds a new type together with its constructors, two new term formers (`match` and `fix`) that consume such a type, two new computation rules, and a restriction on which eliminations are permitted.

Every concept of CoC exists in CiC.

Data types can already be encoded in pure CoC, but the article states the drawback: this encoding has "some drawbacks: efficiency of computation of functions over these data-types and some natural properties that cannot be proven", so extending the formalism with primitive inductive definitions "was consequently a natural choice".
The notions CoC encoded are then re-introduced, one definition each:
- **absurdity**: `∀C : Prop, C`
- **existential**: `∃x : A, B ≡ ∀C : Prop, (∀x : A, B → C) → C`
- **Leibniz equality**: `x = y ≡ ∀P : A → Prop, P x → P y` become `False`
    > Böhm–Berarducci and Pfenning–Paulin-Mohring are the encoding references; Dybjer's general scheme is the Martin-Löf-side counterpart.

Because the chapter's base language differs slightly from §2's two-sort presentation — it is CoC over an infinite universe hierarchy — the section starts by fixing sorts and notation.

#### `Prop` and `Type_u`

|CoC|CiC|
|-|-|
|`P`|`Prop`|
|`T`, `T:✗`|`Type_i` (i ≥ 1), `Type_i : Type_{i+1}`|

CiC introduces infinite type levels. This way, all types have a sort:

```
A : Prop        // l0
Prop : Type_1   // l1
Type_1 : Type_2 // l2
Type_2 : Type_3 // l3
...             // ...
```

#### Notation

|Symbol|Concept|Description|CoC Equivalence|
|-|-|-|-|
|`Γ ⊢ t : A`|judgment|In context `Γ`, term `t` has type `A`|`Γ ⊢ t : A`|
|`Γ ⊢`|judgment|The context `Γ` is well formed|`Γ ⊢`|
|`Πx : A, B`|dependent product|`B` may use `x`|`∀x : A. B`|
|`A → B`|implication|Abbreviation for `Πx : A, B` with `x` not free in B|`A → B`|
|`∀x : A, B`|predicate|CiC notation for `Πx : A, B` when `B:Prop`|`∀x : A, B`, when `B:P`|
|`fun x : A ⇒ t`|function||`λx:A. t`|
|`t u`|application||`t u`|
|`t[u/x]`|substitution|`t` with `u` substituted for every free `x`|`t[u/x]`|
|`Prop`|sort of propositions||`P`|
|`Type_i`|sort of kinds of level _i_||`T`, when `i=1`|
|`S`|set of all sorts|||
|`s`, `s′`|"a sort"|Either `Prop` or some `Type_i`||
|`≃`|conversion|The symmetric–transitive closure of `β`, `ι` and fixpoint reduction||
|`≼`|convertibility and cumulativity| A preorder on types; used by the conversion rule||
|`β`|abstraction-application|Reduction rule introduced by CiC||
|`ι`|match-on-constructor|Reduction rule introduced by CiC||
|`Inductive`||Environment-extending declaration||
|`Definition`||Environment-extending declaration||
|`Fixpoint`||Environment-extending declaration||
|`match … with … end`||Primitive type former introduced by CiC||
|`fix`||Primitive type former introduced by CiC||
|`{struct x_n}`||Annotation naming the recursive argument of a Fixpoint||
|`⊥`|False|`⊥ := False`||
|`⊤`|True|`⊤ := True`||
|`¬`|Not|`¬A := A → ⊥`||
|`t : ⊤`|proof|`t` is the sole proof of `T`||
|`_`|pattern wildcard|The argument is not bound||