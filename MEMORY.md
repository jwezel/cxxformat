# Memory

Learned limitations, workarounds, and operational notes. This file is a
developer memory, not a user manual.

## tree-sitter-cpp 0.23.4

* `= {}` default arguments are rejected. Use `= ""` or `= Type{}` in project
  code.
* Grouped declarators at block scope, pointer-to-array declarations such as
  `int (*pointer)[10]`, and parenthesized block-scope declarations may be parsed
  as expressions. Review those constructs manually.
* Macros such as `TEST_CASE(...)` are not parsed reliably by `c++format`.
  Headers and tests therefore use `clang-format`.
* Template angle brackets and highly ambiguous declarators are handled
  conservatively.
* Inactive preprocessor branches and macro bodies are preserved rather than
  formatted.
* Comments are preserved verbatim; they are never reflowed.

## Formatter behavior

* Stream detection for `<<` and `>>` is syntactic. A discarded result,
  standard stream object, same-file stream type, string literal, or manipulator
  marks a stream chain. Custom stream types from headers may be formatted as
  shifts when their result is used.
* `clang-format` has no setting for `condition? then: else` spacing. Headers
  and tests may retain `condition ? then : else` while `src` and fixtures use
  the `c++format` style.
* `clang-format` is a development tool for headers and tests only. It is not
  involved in `c++format` runtime behavior.

## Release and distribution

* GitHub release assets require `Accept: application/octet-stream` when fetched
  directly. The Homebrew formula sets that header.
* Homebrew 7 may require `brew trust jwezel/cxxformat` before installing from
  the tap.
* macOS release builds use `macos-latest` for arm64 and `macos-15-intel` for
  x86_64. Linux uses `ubuntu-latest` and `ubuntu-24.04-arm`.
* `v0.3.0` publishes the colon-attachment rule. `v0.2.0` introduced the
  operator, assignment, declarator, 128-column, and documentation changes. New
  releases require fresh archives and Homebrew checksums.

## Project source

* Project sources use a 128-column limit and two-space indentation via
  `c++format.yaml`.
* `src` is formatted by `c++format`; `include` and `tests` use `clang-format`.
* A few raw fallbacks can exceed the configured width, notably the large
  `clipp` option declaration in `src/cli.cpp`.
