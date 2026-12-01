# CFG

A small **key/value configuration language**, used as the reference example for `langmaker`.

It is intentionally tiny, but it is written to exercise every feature of [GSF](../../README.md#semantics-general-semantics-form-gsf): selectors, transformers, variants, shapers and rulesets.

| File | Contents |
| --- | --- |
| [`syntax.ebnf`](syntax.ebnf) | The text format, as an EBNF grammar. |
| [`semantics.gsf`](semantics.gsf) | The AST built from that grammar's CST, as a GSF definition. |
| [`style.lss`](style.lss) | How the language is styled, as an [LSS](../../README.md#styling-langmaker-styling-sheet-lss) sheet. |
| [`simple.cfg`](simple.cfg) | A sample input file. |

## Usage

From the repository root, after building the project (see [Setup](../../README.md#setup)):

```sh
./build/langmaker examples/cfg
cd examples/cfg/lang
sh build.sh 3
./build/nesoi-cli cfg ../examples/simple.cfg
```

The first command generates the project into `examples/cfg/lang/` (parser library, CLI, CMake and build script), the second compiles it, and the third parses the sample input and prints the AST.

`build.sh` asks what to build, and accepts the answer as an argument too:

| Choice | Artifacts |
| --- | --- |
| `1` | `include/cfg.h` + `build/libnesoi.a` |
| `2` | `include/cfg.h` + `build/libnesoi.so` |
| `3` | `build/nesoi-cli` |
| `4` | `build/cfg.wasm` + `build/cfg.ts` (requires `em++` on the `PATH`) |
| `5` | the VSCode extension in `vscode/` and `build/nesoi.vsix` (requires `em++` on the `PATH`) |

The artifacts are named after the project the manifest declares (`name: Nesoi`), and the CLI takes the language to parse, by id, name or file extension.

The CLI prints the AST as a string, or as JSON with `--json`:

```sh
./build/nesoi-cli --json cfg ../examples/simple.cfg
```

It exits with a non-zero code when the input has errors, which are printed to `stderr`. Under `OnError::CONTINUE` (the default) the partially built AST is still printed; under `OnError::FAIL` nothing is printed.

## Style

`style.lss` assigns a type to the AST nodes of the language — `Flag` becomes `keyword`, `Number` becomes `number`, `Words` becomes `string` — and marks `Pair` as `deprecated`; what the AST does not name, like the plain words of a list, is found by a `regex` pattern.

Generating with `--lss` adds three things to the project:

```
cfg/style/
    cfg.tmLanguage.json
    cfg.lss.json
cfg/vscode/
    package.json
    extension.js
    themes/cfg.json
```

The TextMate grammar matches `on|off`, `[0-9]+`, comma separated words and plain words, in that order, so keywords win over identifiers:

```json
{
  "name": "cfg",
  "scopeName": "source.cfg",
  "patterns": [
    { "name": "keyword", "match": "on|off" },
    { "name": "number", "match": "[0-9]+" },
    { "name": "string", "match": "[a-zA-Z]+(?:(?:[ \\t]+)?,(?:[ \\t]+)?[a-zA-Z]+)*" },
    { "name": "property", "match": "[a-zA-Z]+" }
  ]
}
```

## VSCode

`sh cfg/build.sh 5` builds the WASM parser, copies the grammar, the style JSON and the module into `cfg/vscode/`, and packs the whole thing into `cfg/build/cfg.vsix`:

```sh
code --install-extension cfg/build/cfg.vsix
```

Or run it without installing:

```sh
code --extensionDevelopmentPath=cfg/vscode
```

Open any `.cfg` file to get the generated colors. The extension does not stop at the TextMate grammar: it parses the document with the WASM parser and colors every AST node that has a `semantics` assignment, so `Flag` nodes are colored as keywords and `Pair` nodes are struck through.

If the colors look wrong, open the **Output** panel and select the `cfg` channel: it logs the loaded files, the semantic tokens legend, the editor settings that decide how semantic tokens are colored, the types without a color, and a summary of every parse.

## WASM

Building choice `4` emits `cfg.ts`, which types the module and every node:

```ts
import load from "./cfg";

const cfg = await load();

const ast = cfg.parse(input);    // AST root
const cst = cfg.parseCst(input); // CST root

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

Because `value ::= number | flag | words` has three alternatives, the GSF uses a [ruleset](../../README.md#rulesets) (`Value<Number: number, Flag: flag, Words: words>`, one per line) to turn that union into a single AST type.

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

Parsing `simple.cfg` prints (trimmed for brevity; `--json` prints the same tree as JSON):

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
