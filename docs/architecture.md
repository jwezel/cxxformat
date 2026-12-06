# Architecture

`cxxformat` is a token-preserving formatter for C++ source. This document
describes how the program is organized and how a source file moves through it.
It is aimed at contributors. User-facing formatting rules live in
[style.md](style.md); configuration lives in [config.md](config.md).

## Design constraints

* `cxxformat` is a formatter, not a compiler, type checker, or refactoring
  tool. It never builds a compiler AST or validates semantics.
* Parsing uses `tree-sitter-cpp`. Tree-sitter can recover from some invalid
  input, so the formatter checks for parse errors and refuses to write unless
  `--force` is used.
* Formatting is token-preserving. Tokens may move to different lines and gain
  or lose surrounding whitespace, but their text and order must not change.
* C++23 is required because Glaze's YAML support needs it.
* Runtime state lives in one `Context` created in `main`. There is no global
  formatter state, which keeps parallel file processing straightforward.

## Technology

| Concern | Choice |
|---|---|
| Language | C++23 |
| Build | Meson, Conan, Ninja, `pkg-config` |
| Command line | [clipp](https://github.com/muellan/clipp) |
| Parsing | [tree-sitter](https://tree-sitter.github.io/tree-sitter/) and [tree-sitter-cpp](https://github.com/tree-sitter/tree-sitter-cpp) |
| Configuration | [Glaze](https://github.com/stephenberry/glaze) YAML |
| Unit tests | [doctest](https://github.com/doctest/doctest) |
| Fixture tests | Python runner in `tests/run_fixtures.py` |

Conan provides the dependencies; Meson consumes them through the generated
native file and `pkg-config`.

## Data flow

```text
main
  -> Context
  -> parseCli
  -> run
       -> resolveOptions
       -> collect inputs
       -> readSourceFile
       -> formatSource
            -> Parser::parse
            -> TokenStream::build
            -> Formatter::run
                 -> Writer
       -> diff, check, stdout, or atomic write
```

## Module responsibilities

| File | Responsibility |
|---|---|
| `src/main.cpp` | Entry point. Sets binary stdio on Windows, creates `Context`, assigns `std::cout`/`std::cerr`, and calls `parseCli` then `run`. |
| `src/cli.cpp` | clipp definitions, help and version output, option validation, exit codes. |
| `src/options.cpp` | Default `Options` values. |
| `src/config.cpp` | YAML discovery, parsing, validation, merging, and `--dump-config` output. |
| `src/context.cpp` | `Context::report`, including diagnostic formatting and exit-code promotion. |
| `src/diagnostic.cpp` | Severity names. |
| `src/filesystem.cpp` | Input discovery, include/exclude globs, source-extension checks, terminal detection, and atomic writes. |
| `src/source.cpp` | Source reading, BOM handling, line-ending detection, stdin reading, and final output normalization. |
| `src/parser.cpp` | RAII wrapper around tree-sitter, parse-error detection, and S-expression output. |
| `src/token.cpp` | Leaf-token collection, token classification, syntactic flags, and token-stream lookup. |
| `src/formatter.cpp` | `Writer` and `Formatter`: AST traversal, token-preserving rendering, and formatting rules. |
| `src/diff.cpp` | Unified diff generation for `--diff`. |
| `src/app.cpp` | Orchestration: input modes, parallel processing, output modes, statistics, and final exit status. |

## Startup and context

`main` owns the `Context`. It installs the output streams and passes the same
context through command-line parsing, configuration resolution, file
discovery, formatting, diagnostics, and output.

The context contains:

* parsed CLI options and effective `Options`,
* the input paths,
* output and error streams,
* statistics and collected diagnostics,
* color and cancellation state,
* the final exit code,
* the optional configuration path.

A diagnostic with `Severity::Error` promotes `exitCode` to `2` unless a more
specific status was already set.

## Configuration and input discovery

`resolveOptions` starts with built-in defaults, applies YAML configuration, and
then applies command-line overrides. Configuration discovery walks from the
current directory toward the filesystem root and stops at the nearest
repository root, recognized by a `.git` directory.

Input discovery differs by mode:

* `--code` uses the supplied string.
* `--stdin` reads standard input.
* explicit file arguments are always accepted, regardless of extension.
* directories are walked recursively unless `--no-recursive` is used.
* directory contents are filtered by `files.include` and `files.exclude`.
* directory symlinks are only followed with `--follow-symlinks`.

Discovered paths are sorted and deduplicated before processing.

## Per-file pipeline

`formatSource` is the reusable formatting entry point. It:

1. parses the buffer with `Parser`,
2. rejects syntax errors unless `allowParseErrors` is set,
3. builds a `TokenStream` from the tree,
4. runs `Formatter`, which writes to an internal `Writer`,
5. returns the formatted text in `FormatOutput`.

The function does not perform file I/O. That makes it usable from unit tests
and from the parallel worker pool.

## Output modes

`run` supports these modes:

* **stdout** (default): one input is printed to standard output.
* **in place** (`-i`): changed files are replaced through a temporary file and
  a rename. File permissions are preserved. On Windows the destination is
  removed before the rename.
* **check** (`--check`): no writes; exits `1` if any file would change.
* **diff** (`--diff`): no writes; prints a unified diff.
* **output** (`-o`): one input is written to a named file or to stdout for
  `-`.

BOM and line-ending normalization happen in `source.cpp` after formatting.
`preserve` keeps the detected line ending; `lf` and `crlf` convert the whole
file, including raw string literals.

## Parallelism

Files are processed through a per-file `process` function. When there is more
than one input and the selected mode is safe for parallel work (`--in-place`,
`--check`, or `--diff`), worker threads claim indices from an atomic counter.
Results are stored by index, so diagnostics and output remain in input order.
`-j 0` uses `std::thread::hardware_concurrency()`.

## Error handling

Diagnostics are reported through `Context::report`, which writes to the error
stream and records the diagnostic. Parse failures, I/O failures, configuration
errors, and usage errors all use the same path. The final status is:

* `0` for success or no changes,
* `1` for changes found by `--check` or `--diff`,
* `2` for usage, configuration, I/O, or parse errors.

## Platform support

Linux and macOS are built and tested in CI. Windows/MSVC support is intended
but is not yet covered by the CI matrix. See [ci.md](ci.md) for the current
workflow and known gaps.
