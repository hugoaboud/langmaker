# Langmaker

This file contains context for Agents.

> [Agent] When modifying this project, follow this context strictly on every prompt. Only change it with the user explicit permission, through the `ask` tool. It must be as short as possible, while still human readable.

## Project Structure

### Core

#### Syntax

```mermaid
graph LR
    schema.h --> cst.h
    compiler.h --> schema.h
    parser.h --> schema.h
```

- `schema.h`: Schemas, the "configuration" of a _parser_.
- `compiler.h`: Schema compiler, transforms a PEG into a schema. Only available in runtime mode.
- `parser.h`: Squirrel Parser, transforms text into CST.
- `bundler.h`: Bundler, which generates a C++ header containing a schema.
- `tree.h`: CST Nodes, the output of a _parser_.

#### Semantics

```mermaid
graph LR
    schema.h --> ast.h
    compiler.h --> schema.h
    parser.h --> schema.h
```

- `schema.h`: Schemas, the "configuration" of a _parser_.
- `compiler.h`: Schema compiler, transforms a GSF into a schema. Only available in runtime mode.
- `parser.h`: Spider Parser, transforms CST into AST.
- `bundler.h`: Bundler, which generates a C++ header containing a schema.
- `tree.h`: AST Nodes, the output of a _parser_.
