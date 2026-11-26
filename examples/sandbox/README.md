# Sandbox

A small **key/value configuration language**, used as the reference example for `langmaker`.

It is intentionally tiny, but it is written to exercise every feature of [GSF](../../README.md#semantics-general-semantics-form-gsf): selectors, transformers, variants, shapers and rulesets.

| File | Contents |
| --- | --- |
| [`syntax.ebnf`](syntax.ebnf) | The text format, as an EBNF grammar. |
| [`semantics.gsf`](semantics.gsf) | The AST built from that grammar's CST, as a GSF definition. |
| [`example.sandbox`](example.sandbox) | A sample input file. |

## Usage

From the repository root, after building the project (see [Setup](../../README.md#setup)):

```sh
./build/langmaker sandbox examples/sandbox/syntax.ebnf examples/sandbox/semantics.gsf
sh sandbox/build.sh 3
./sandbox/build/sandbox-cli "$(cat examples/sandbox/example.sandbox)"
```

The first command generates a `sandbox/` project (parser library, CLI, CMake and build script), the second compiles it, and the third parses the sample input and prints the AST.

`build.sh` asks what to build, and accepts the answer as an argument too:

| Choice | Artifacts |
| --- | --- |
| `1` | `include/sandbox.h` + `build/libsandbox.a` |
| `2` | `include/sandbox.h` + `build/libsandbox.so` |
| `3` | `build/sandbox-cli` |
| `4` | `build/sandbox.wasm` + `build/sandbox.ts` (requires `em++` on the `PATH`) |

The CLI prints the AST as a string, or as JSON with `--json`:

```sh
./sandbox/build/sandbox-cli --json "$(cat examples/sandbox/example.sandbox)"
```

It exits with a non-zero code when the input has errors, which are printed to `stderr`. Under `OnError::STOP` (the default) the partially built AST is still printed; under `OnError::FAIL` nothing is printed.

## WASM

Building choice `4` emits `sandbox.ts`, which types the module and every node:

```ts
import load from "./sandbox";

const sandbox = await load();

const ast = sandbox.parse(input);    // AST root
const cst = sandbox.parseCst(input); // CST root

console.log(ast.toJson());           // same JSON the CLI prints
console.log(ast.allErrors().size());
console.log(cst.toJson(input));

ast.delete();
cst.delete();
```

## The input language

```
[server]
host : localhost
port : 8080
debug : off
names : bob, alice, carol

[client]
host : localhost
retries : 3
debug : on
names : carol
```

A file is a list of `[section]` headers, each followed by `key : value` entries. A value is one of three things, which is what makes the AST interesting:

| Value | Rule | AST node |
| --- | --- | --- |
| `8080` | `number ::= [0-9]+` | `Number` |
| `on`, `off` | `flag ::= 'on' \| 'off'` | `Flag` |
| `bob, alice, carol` | `words ::= word (ws? ',' ws? word)*` | `Words` |

Because `value ::= number | flag | words` has three alternatives, the GSF uses a [ruleset](../../README.md#rulesets) (`Value<Number, Flag, Words>`) to turn that union into a single AST type.

## Walking through `semantics.gsf`

Every property in the definition demonstrates one feature of the notation:

| In `semantics.gsf` | Feature |
| --- | --- |
| `[Config]:` | the [root rule](../../README.md#rules), parsing the root CST node |
| `sections[] = #Section(section)` | list property + [rule transformer](../../README.md#rule) |
| `bykey{} = {word} #Section(section)` | map property, keyed by a selector (`{word}`) |
| `hastwo = exists(section[1])` | [`exists`](../../README.md#exists) transformer, n-th occurrence selector |
| `name = text_of(2)` | [`text_of`](../../README.md#text-of) with a [term index](../../README.md#term-index) selector |
| `text_of(key)`, `text_of(number)` | [rule name](../../README.md#rule-name) selector |
| `pick = #Entry(entry[1]) \| #Entry(entry)` | [variant](../../README.md#variants): the first transformer that resolves wins |
| `pair = #Pair({ name: key  inner: { raw: value } })` | [shaper](../../README.md#shapers), including a nested one |
| `raw = text_of(inner.raw)` | [nested terms](../../README.md#nested-terms) selector path |
| `value = #Value(value)` | ruleset reference |
| `digits = text_of()` | [parent](../../README.md#parent) (empty) selector |
| `value = value_of(number)` | [`value_of`](../../README.md#value-of) transformer |
| `state = choice({ on: flag.0  off: flag.2 })` | [`choice`](../../README.md#choice) transformer, generating an enum |
| `second? = text_of(words.1.3)` | optional property (`?`) |

The `//` comments in the file are line comments; they are dropped from the AST.

## The AST

Parsing `example.sandbox` prints (trimmed for brevity; `--json` prints the same tree as JSON):

```
Config{
  hastwo: true
  bykey: {client: Section{
    pick: Entry{
      pair: Pair{
        raw: '3'
        name: 'retries'
      }
      value: Number{
        value: 3
        digits: '3'
      }
      key: 'retries'
    }
    entries: [Entry{
      pair: Pair{
        raw: 'localhost'
        name: 'host'
      }
      value: Words{
        second: ''
        raw: 'localhost'
      }
      key: 'host'
    },Entry{
      ...
    },]
    name: 'client'
  },
  server: Section{
    ...
  }}
  sections: [Section{...},Section{...}]
}
```

A few things worth noticing:

- `bykey` and `sections` hold the same sections twice, once keyed by name and once in CST order.
- `pick` is the *second* entry of each section, or the first one when there is only one, because of the `#Entry(entry[1]) | #Entry(entry)` variant.
- `second` is only filled when a value has more than one word (`bob, alice`), which is what the optional `second?` property is for.
- `hastwo` is `true` because the input has more than one section.
