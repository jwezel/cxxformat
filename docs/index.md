---
layout: default
title: cxxformat
---

# cxxformat

A structured-indentation formatter for C++ source code.

The command is `c++format`. It is not a clang-format replacement; it is an
alternative for codebases that want a structure-first formatting model.

> **Project status:** early development. Review formatted changes before
> adopting it in a production codebase.

## What it does

When a context does not fit on a line, the opening token stays last on the
line, the contents are indented, and the closing token is dedented. Items in
the context are written below one another.

```cpp
auto result = min(
  firstVeryLongOperand,
  secondVeryLongOperand
);
```

Structural breaks take priority over operator breaks. Ordinary binary operators
lead continuation lines aligned with the first operand; stream `<<`/`>>` chains
are the exception and indent one extra level.

```cpp
auto result =
  firstVeryLongOperandName
  + secondVeryLongOperandName
  + thirdVeryLongOperandName;
```

Assignments are single-token contexts, and chained assignment operators align:

```cpp
variableA =
variableB =
  aLongExpression;
```

## Workflow

The command line follows the useful parts of `clang-format`:

```sh
c++format --check src include
c++format --diff src/main.cpp
c++format -i src include
```

Configuration is YAML, and the formatter preserves every token. It does not
reorder declarations, rewrite expressions, or change string literals.

## Documentation

* [README](https://github.com/jwezel/cxxformat#readme)
* [Structured indentation style](https://github.com/jwezel/cxxformat/blob/main/docs/style.md)
* [Configuration](https://github.com/jwezel/cxxformat/blob/main/docs/config.md)
* [Architecture](https://github.com/jwezel/cxxformat/blob/main/docs/architecture.md)
* [Design and decisions](https://github.com/jwezel/cxxformat/blob/main/DESIGN.md)
* [Roadmap](https://github.com/jwezel/cxxformat/blob/main/ROADMAP.md)
* [Memory](https://github.com/jwezel/cxxformat/blob/main/MEMORY.md)

## Install

```sh
brew install jwezel/cxxformat/cxxformat
```

Release archives for Linux and macOS are on the
[releases](https://github.com/jwezel/cxxformat/releases) page. See the
[README](https://github.com/jwezel/cxxformat#readme) for build instructions.
