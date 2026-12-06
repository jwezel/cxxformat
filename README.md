# cxxformat

A structured-indentation formatter for C++ source code. The command is `c++format`.

The formatter has a clang-format-like CLI and YAML configuration.

> **Project status:** early development. README badges are intentionally
> deferred until the first stable release. See [docs/release.md](docs/release.md)
> for the badge snippets and prerequisites.

<!--
Badges are deferred until the project is stable enough to avoid placeholder
links, unpublished package links, and stale release information. See
docs/release.md when preparing the first stable release.
-->

## Table of contents

* [Introduction](#introduction)
* [Installation](#installation)
* [Quick start](#quick-start)
* [Usage](#usage)
  * [Basic operation](#basic-operation)
  * [Input and output modes](#input-and-output-modes)
  * [Command-line options](#command-line-options)
  * [Configuration](#configuration)
  * [Structured indentation rules](#structured-indentation-rules)
  * [Editor and CI integration](#editor-and-ci-integration)
* [Documentation](#documentation)
* [Known issues and limitations](#known-issues-and-limitations)
* [Getting help](#getting-help)
* [Contributing](#contributing)
* [License](#license)
* [Acknowledgments](#acknowledgments)

## Introduction

`cxxformat` is a formatter, not a compiler or refactoring tool. The command is `c++format`. It rewrites whitespace so that the structure of C++ code becomes visible: every context that does not fit on a line opens with its opening token last on the line, indents its contents, and closes with a dedented closing token. The rules come from [Structured Indentation](https://structured-indentation.org).

Runtime state lives in a single `Context` struct created in `main` and passed through command-line parsing, configuration, file discovery, formatting, and output.

The formatter preserves all tokens. It does not reorder declarations, rewrite expressions, or change string literals. Its command line borrows the most useful ideas from `clang-format`, `black`, `gofmt`, and `rustfmt`: stdout by default, safe in-place writes with `-i`, `--check` and `--diff` for CI, stdin support, directory discovery, YAML configuration, and a `--dump-config` escape hatch.

## Installation

### Prerequisites

* A C++23 compiler:
  * GCC 13 or newer
  * Clang 19 or newer
  * MSVC 2026 / the newest MSVC toolset (expected to work; not yet covered by CI)
  * The latest Apple Clang
* [Conan](https://conan.io) 2.x
* [Meson](https://mesonbuild.com) 1.2 or newer
* Ninja and `pkg-config`
* Python 3 (Meson dependency)

C++23 is required because `cxxformat` uses [Glaze](https://github.com/stephenberry/glaze) for YAML configuration.

CI currently builds and tests on Ubuntu and macOS. Windows/MSVC support is intended but not yet part of the CI matrix; see [docs/ci.md](docs/ci.md).

### Build from source

```sh
git clone https://github.com/jwezel/cxxformat.git
cd cxxformat

conan profile detect --force
conan install . --output-folder=build -s build_type=Release \
  -s compiler.cppstd=23 --build=missing

meson setup build/meson \
  --native-file build/build-release/conan/conan_meson_native.ini
meson compile -C build/meson
meson test -C build/meson --print-errorlogs

./build/meson/src/c++format --version
```

The `Makefile` wraps the same steps:

```sh
make configure
make build
make test
```

### Install with Homebrew

```sh
brew install jwezel/cxxformat/cxxformat
```

The tap provides prebuilt binaries for macOS arm64, macOS x86_64, Linux
x86_64, and Linux arm64. If Homebrew asks you to trust the tap, run
`brew trust jwezel/cxxformat` first.

### Install with Conan

```sh
conan create . --build=missing -s compiler.cppstd=23
```

## Quick start

```sh
# Check a tree without modifying it; exits 1 if changes are needed.
c++format --check src include

# Inspect the proposed changes.
c++format --diff src/main.cpp

# Format files in place.
c++format -i src include

# Format standard input and write the result to stdout.
cat src/main.cpp | c++format --stdin --stdin-filename src/main.cpp

# Create a documented configuration file.
c++format --dump-config > c++format.yaml
```

The examples assume `c++format` is on your `PATH`. When building from source, use `./build/meson/src/c++format`.

By default, a single input is written to stdout. Use `-i` / `--in-place` to modify files.

## Usage

### Basic operation

`c++format` discovers C++ files by extension when given a directory. Explicit file arguments are always formatted, even if their extension is unusual.

```sh
c++format src/main.cpp
c++format --check src
c++format -i include src
```

The formatter refuses to modify a file when tree-sitter reports a syntax error. This avoids corrupting code that the parser does not understand. `--force` enables best-effort formatting anyway.

### Input and output modes

```sh
# One file to stdout (default).
c++format src/main.cpp

# One file in place.
c++format -i src/main.cpp

# Standard input.
c++format --stdin --stdin-filename src/main.cpp < src/main.cpp

# A string.
c++format --code 'int main(){return 0;}'

# A single output file.
c++format -o build/main.cpp src/main.cpp

# CI modes: never write, exit 1 on changes.
c++format --check src include
c++format --diff src include
```

`--check` and `--diff` can be combined with each other, but not with `-i`. `--output` requires exactly one input. Multiple inputs require `-i`, `--check`, `--diff`, or `--output`.

### Command-line options

```text
Usage:
  c++format [options] [path...]
  c++format --stdin [--stdin-filename name]
  c++format --code text

Input:
  path...                     Files or directories (use - for stdin)
  --stdin                     Read source from stdin
  --stdin-filename name       Name used for diagnostics when reading stdin
  -c, --code text             Format a string instead of a file
  -r, --recursive             Recurse into directories (default)
  --no-recursive              Do not recurse into directories
  --follow-symlinks           Follow directory symlinks
  --include glob              Only format matching files (repeatable)
  --exclude glob              Skip matching files (repeatable)
  --extend-exclude glob       Add to the default excludes (repeatable)

Output:
  -i, -w, --in-place, --write Write the result back to the input file
  -o, --output file           Write one result to this file
  --stdout                    Force stdout
  --check                     Do not write; exit 1 if changes are needed
  --diff                      Print a unified diff instead of the result
  --color auto|always|never   Colorize diagnostics and diffs
  --no-color                  Disable color
  --line-ending preserve|lf|crlf
                              Line-ending policy (default: preserve)

Style:
  -m, --max-line-length n     Maximum line length (default: 80)
  -t, --indent-width n        Spaces per indentation level (default: 2)
  -g, --group-separation n    Blank lines between definition groups (default: 1)
  -s, --struct-separation n   Additional blank lines around class/struct groups
      --class-separation n    Alias for --struct-separation
  --config file               Use this YAML configuration file
  --no-config                 Ignore configuration files
  --dump-config               Print the effective YAML configuration and exit

Behavior:
  -j, --jobs n                Parallel workers (0 = automatic)
  -q, --quiet                 Only print errors
  -v, --verbose               Print per-file details
  --force                     Format despite parse errors
  --dump-tokens               Print the token stream for one input
  --dump-ast                  Print the tree-sitter syntax tree for one input
  -h, --help                  Show help
  -V, --version               Show version

Exit codes:
  0  success, or no changes needed
  1  --check/--diff found changes
  2  usage, configuration, I/O, or parse error
```

### Configuration

Configuration is YAML. `c++format` looks for `c++format.yaml` and then `c++format.yml` in the current directory and its parents, stopping at the repository root (a directory containing `.git`) or the filesystem root. Use `--config` to select a file explicitly, or `--no-config` to ignore configuration.

```yaml
# c++format.yaml
format:
  maxLineLength: 80
  indentWidth: 2
  groupSeparation: 1
  structSeparation: 1
  lineEnding: preserve

files:
  include:
    - "*.h"
    - "*.hh"
    - "*.hpp"
    - "*.hxx"
    - "*.c"
    - "*.cc"
    - "*.cpp"
    - "*.cxx"
    - "*.ipp"
    - "*.tpp"
    - "*.ixx"
    - "*.cppm"
  exclude:
    - ".git/**"
    - "build/**"
    - "cmake-build-*/**"
    - "third_party/**"
```

Keys use lower camel case. Missing keys keep their defaults; unknown keys are errors. CLI options override configuration values. `--dump-config` prints the effective configuration after all overrides:

```sh
c++format -t 4 --dump-config
```

TOML configuration is not supported. `--config` rejects `.toml` files with a clear message.

### Structured indentation rules

The formatter applies the core Structured Indentation rules:

1. A context that does not fit opens with its opening token last on the line, followed by indentation.
2. A context closes with a dedented closing token.
3. Single-token contexts — the `:` after a function signature and the `?` in a ternary — indent and dedent in the same way.
4. Items in an indented block are written below each other.

Additional conventions:

* Braces are context openers. If there is header syntax before the brace, it stays on the line: `if (condition) {`, `void f() {`, `struct Point {`.
* If a header breaks, the brace stays with the closing header token: `) {`.
* Brace-less `extern "C"` declarations and definitions use normal declaration and function formatting. Empty linkage blocks stay inline: `extern "C" {}`.
* After a broken constructor initializer list, the brace starts its own dedented line.
* Ternary operators use `condition? then: else`, both inline and broken.
* Pointer and reference declarators are prefixes of the name: `Type &name`, `Type *name`, `Type &&name`, and `char **name`.
* Grouped declarators and operator names use `Type (*name)(...)`, `Type (Type::*name)(...)`, `A &operator=`, and `int *operator&()`.
* Namespace contents are not indented, including nested namespaces.
* Label-like constructs — `case`, `default`, goto labels, and access specifiers — share the indentation of their following content.
* A blank line precedes a label when it follows content; consecutive empty labels stay adjacent.
* A block attached to a label keeps its brace on the label line.
* Colons attach to the preceding token: `struct A: B`, `enum E: int`, `int bits: 3`, `for (auto x: values)`, and `condition? first: second`.
* A braced initializer keeps its `{` on the assignment line and breaks its elements one per line.
* Structural breaks inside calls, casts, parenthesized expressions, initializer lists, template lists, and other comma lists take priority over operator breaks.
* Ordinary binary operators start continuation lines aligned with the first operand. Stream `<<`/`>>` chains are the exception and indent one extra level.
* A `<<`/`>>` chain is treated as a stream when its result is discarded, a known standard stream or same-file stream-typed name is involved, or a string literal or manipulator operand is present; otherwise it is a shift.
* `=` is a single-token assignment context: the operator stays on the line, the right-hand side is indented, and chained assignments align. A call, brace initializer, lambda, or other direct opener stays on the `=` line and breaks its own contents.
* Multiple declarators break after the declaration type, with commas and the final semicolon kept as suffixes.
* Template parameters/arguments, lambda captures/parameters, structured bindings, `static_assert` messages, attribute arguments, `requires` parameters, and `new` expression arguments are formatted as comma lists.
* A long classic `for` header puts each semicolon-separated section on its own line; an `if` header with an initializer splits the initializer and condition the same way.
* Broken `requires` expressions put each requirement on its own line. Broken attribute declarations put each attribute on its own line.
* Empty `()`, `[]`, and `{}` contexts stay closed on one line.
* Comment text is preserved verbatim and is never reflowed; a trailing
  comment may move when its host construct is broken.
* Preprocessor directives are preserved at column 0. Code inside conditional preprocessing branches is not reformatted.

See [docs/style.md](docs/style.md) for the full rule set and [docs/config.md](docs/config.md) for the configuration schema.

### Editor and CI integration

For an editor that sends the buffer on stdin:

```sh
c++format --stdin --stdin-filename "$FILE"
```

For CI:

```yaml
- name: Check formatting
  run: c++format --check --diff src include
```

For a pre-commit-style hook:

```sh
c++format --check src include
```

## Documentation

User documentation:

* [Structured indentation style](docs/style.md)
* [Configuration](docs/config.md)

Developer documentation:

* [Architecture](docs/architecture.md)
* [Formatter internals](docs/internals.md)
* [Design and decisions](DESIGN.md)
* [Testing](docs/testing.md)
* [Continuous integration](docs/ci.md)
* [Roadmap](ROADMAP.md)
* [Memory](MEMORY.md)
* [Release checklist](docs/release.md)

## Known issues and limitations

* Code inside `#if` / `#else` branches and macro bodies is preserved rather than formatted.
* Comments are not reflowed. A trailing comment may move to its own line when its host construct is reformatted.
* Macros that expand to syntax can confuse the parser. Such files are left unchanged unless `--force` is used.
* `tree-sitter-cpp` 0.23.4 rejects `= {}` default arguments. Use a concrete default such as `= ""`, or write `= Type{}`.
* Template angle brackets and highly ambiguous declarators are handled conservatively; unusual constructs may remain on one long line.
* Long range-`for` headers are left inline; only classic `for` headers break into sections.
* Stream detection for `<<`/`>>` is syntactic. Custom stream types from headers may be formatted as shifts when their result is used.
* `asm` operand lists and comma-operator expressions are not formatted as comma lists; support is deferred.
* Formatting is token-preserving but is not verified against a compiler AST. Review changes in version control.
* `--line-ranges`, include sorting, and gitignore integration are not implemented yet.
* `--line-ending` converts line endings across the whole file, including raw string literals; use `preserve` when that matters.
* YAML merge keys, multi-document streams, and custom tags are not supported by the configuration reader.

## Getting help

Please use the issue tracker at <https://github.com/jwezel/cxxformat/issues> for bug reports and feature requests. Include the input snippet, the command you ran, and the output you expected.

## Contributing

Contributions are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) for build instructions, the code style, and the test workflow. In particular:

* Use lower camel case for variables, functions, and members.
* Use upper camel case (Pascal case) for types and type-like names.
* Preprocessor constants may use SCREAMING_SNAKE_CASE.
* Add golden fixtures for formatting changes.
* Keep formatting idempotent.

## License

`cxxformat` is distributed under the GNU General Public License, version 2
only. See [LICENSE](LICENSE).

## Acknowledgments

* The [Structured Indentation](https://structured-indentation.org) specification, which defines the formatting rules.
* [clang-format](https://clang.llvm.org/docs/ClangFormat.html) and [black](https://black.readthedocs.io) for command-line and workflow ideas.
* [gofmt](https://pkg.go.dev/cmd/gofmt) and [rustfmt](https://rust-lang.github.io/rustfmt/) for check/write and configuration patterns.
* [clipp](https://github.com/muellan/clipp) for command-line parsing.
* [tree-sitter](https://tree-sitter.github.io/tree-sitter/) and [tree-sitter-cpp](https://github.com/tree-sitter/tree-sitter-cpp) for syntax parsing.
* [Glaze](https://github.com/stephenberry/glaze) for YAML configuration.
* [Meson](https://mesonbuild.com) and [Conan](https://conan.io) for the build.
* [READMINE](https://github.com/mhucka/readmine) by Michael Hucka for the README structure.
