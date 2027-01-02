<!--
SPDX-FileCopyrightText: 2025 Daniel Aimé Valcour <fosssweeper@gmail.com>

SPDX-License-Identifier: MIT
-->

# requitec

__NOTICE: This repository contains a compiler front-end that is in the early stages of development. Its buggy, incomplete, and hard to work with. Use it at your own risk!__

Requite is a statically typed systems programming langauge with an isomorphic syntax. It has been in development since June 2024. Look in the [test_sources](test_sources) folder for example source code files.

```
[import "std", std];

mangle::main
[proc , () result:FSInt32,
    std.print(line="hello, world!");
    result <:= 0;
];
```

## How it Works

The requitec compiler is an LLVM front-end application written in C++. All source code for the front-end is contained within this repository. While language specific functionality is handled within this project, all back-end functionality related to generating machine code for specific target machines is handled by LLVM.

The requitec front-end compiles source files in 3 stages. Each stage has multiple substages.

1. Loading - Load source files in 4 sequential stages.
    1. Validation - Validate source file text
    2. Tokenization - Create a token stream from lexemes of source file text
    3. Parser - Construct AST using recursive descent parsing algorithm on tokens.
    4. Situator - Check expression situations and normalize the loaded AST in place.
2. Generation - Manipulate the situated AST using 6 recursive components.
    1. Surveyor
    2. Deducer
    3. Reducer
    4. Evaluator
    5. Resolver
3. Building - Convert AST into LLVM represenntation and optimize before sending to backend.
    1. Convert AST to MLIR.
    2. Lower MLIR to LLVM IR.
    3. Compile target using LLVM IR.

## How to Use

To try requitec for yourself, you need to compile this project. The only dependency required is LLVM. LLVM development builds are not distributed for Windows, so you must either use a release build or compile LLVM yourself. [This repository](https://github.com/jmandevel/requitec-windows-release) is designed to help with setup, but some skill with CMake and package management is required.

The requitec compiler can be controlled from the command line. It is easy to set up a project using Makefiles. You can see an example [here](test_sources/Makefile).

### Options

| Option / Flag         | Description                                                    | Required | Default   |
|---------------------- |----------------------------------------------------------------|----------|-----------|
| `<input file>`        | Path to the input source file (positional argument)            | Yes      |           |
| `--no-comment`        | Do not add comments to output files                            | No       | false     |
| `-o <output file>`    | Path to the output build file                                  | Yes      |           |
| `-I <dir>`            | Import directories (can be specified multiple times)           | No       |           |
| `--emit <mode>`       | Choose the compilation stage or output format to emit (see below) | No       | object    |

### Emit Modes

The `--emit` option supports the following modes:

* `tokens`    : Output CSV token data
* `parsed`    : Output the AST as Requite source code after parsing
* `generated` : Output the AST as Requite source code after generating
* `ir`        : Output an LLVM IR source file
* `assembly`  : Output an assembly source file
* `object`    : Output an object file (default)

---
