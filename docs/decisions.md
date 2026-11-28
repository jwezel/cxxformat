# Design decisions

This file records decisions that shape the formatter and the project. Each
entry states the context, the decision, and the consequences contributors
should keep in mind. User-facing rules are documented in [style.md](style.md).

## D001: Token-preserving tree-sitter formatting

**Status:** accepted

**Context:** The formatter needs to understand C++ structure without becoming a
compiler or losing source text.

**Decision:** Parse with `tree-sitter-cpp`, build a token stream from the tree,
and render output from those tokens. Never build a compiler AST, reorder
declarations, rewrite expressions, or rewrite literals.

**Consequences:** Formatting can only move tokens and whitespace. Comments,
strings, preprocessor lines, and unusual constructs are preserved verbatim.
Semantic errors are out of scope.

## D002: One Context created in main

**Status:** accepted

**Context:** The CLI, configuration, discovery, formatting, and output stages
need shared state and diagnostics.

**Decision:** Create a single `Context` in `main` and pass it by reference
through the pipeline. Avoid global runtime state.

**Consequences:** Parallel file processing can share configuration and report
diagnostics safely. Tests can call `formatSource` with only `Options` and a
source buffer.

## D003: Non-assignment binary operators lead continuation lines

**Status:** accepted

**Context:** Broken binary expressions need a consistent operator position.

**Decision:** Put non-assignment binary operators at the start of continuation
lines. This applies to every non-assignment operator, including `<<`, `>>`,
bit shifts, comparisons, and logical operators.

**Consequences:** There is no stream-specific special case. Code such as
`stream << value` follows the same rule as arithmetic and shift expressions.

## D004: Assignment operators remain suffixes

**Status:** accepted

**Context:** Assignments have a strong left-to-right shape and read better when
the operator stays with the left-hand side.

**Decision:** Keep assignment operators at the end of the opening line and
indent the right-hand side.

**Consequences:** Initializers and assignments use:

```cpp
result =
  firstLongOperand + secondLongOperand;
```

This differs from the leading style used for non-assignment operators.

## D005: Structural breaks outrank operator breaks

**Status:** accepted

**Context:** An expression may offer both a break inside a call, cast, or list
and a break at a binary operator.

**Decision:** Prefer the structural break. Only split at an operator when no
suitable structural break exists.

**Consequences:** Calls, casts, parenthesized expressions, initializer lists,
template lists, and similar contexts are the first place to look when a line is
too long. Operator splitting is the fallback.

## D006: Only multiple declarators break after the type

**Status:** accepted

**Context:** Breaking after the type makes multi-declarator declarations
readable, but applying it to every declaration would add noise.

**Decision:** `formatDeclaratorList` activates only when a declaration contains
a comma and at least two declarators.

**Consequences:** A single declarator keeps the normal type/declarator layout.
This rule applies to declarations, fields, `typedef` definitions, and `for`/`if`
initializers.

## D007: Labels and access specifiers share indentation with content

**Status:** accepted

**Context:** `case`, `default`, goto labels, and access specifiers are inline
prefixes for the content that follows them.

**Decision:** Write the label and its content at the same indentation. Insert a
blank line before a label that follows content, but not before the first label
or between consecutive empty labels. Keep an attached block's brace on the
label line.

**Consequences:** Labels read like block headers rather than nested scopes.
Switch fallthrough and access sections stay compact.

## D008: Namespace contents are not indented

**Status:** accepted

**Context:** Indenting namespace bodies adds a level without improving
readability, especially in nested namespaces.

**Decision:** Write namespace contents at the namespace's own indentation.

**Consequences:** The opening and closing braces still delimit the namespace,
but the body does not gain an indentation level.

## D009: Comma-list scope

**Status:** accepted

**Context:** Comma-separated lists appear in many C++ constructs. Formatting all
of them, including `asm` operands and comma-operator expressions, would require
special cases that are not yet justified.

**Decision:** Format these contexts as one-item-per-line comma lists when they
do not fit:

| Context | Status |
|---|---|
| Function call arguments and parameter lists | In scope |
| Parenthesized expressions and initializer lists | In scope |
| Template parameter and argument lists | In scope |
| Lambda capture and parameter lists | In scope |
| Structured bindings | In scope |
| `static_assert` condition and message | In scope |
| `typedef`, field, `for`, and `if` declarator lists | In scope |
| Attribute arguments | In scope |
| `requires` parameters | In scope |
| `new` placement and constructor arguments | In scope |
| `asm` operand lists | Deferred |
| Comma-operator expressions | Deferred |

The earlier informal "high" and "medium" scope labels are replaced by this
table.

**Consequences:** In-scope lists follow the same layout: the opening structure
stays last on the line, each item is written on its own indented line, commas
remain suffixes, and the closer is dedented. Some contexts use
`formatDelimited` directly; others use specialized helpers with the same shape.

## D010: Defer asm operands and the comma operator

**Status:** deferred

**Context:** `asm` operand lists and comma-operator expressions have unusual
grammar and formatting expectations.

**Decision:** Do not format them as comma lists yet. Preserve their existing
text.

**Consequences:** They are documented as out of scope and can be added later
without changing the general comma-list contract.

## D011: Self-format src, clang-format headers and tests

**Status:** accepted

**Context:** The formatter should be able to format its own implementation, but
some headers and test fixtures use constructs that the current tree-sitter
grammar handles conservatively.

**Decision:** Format `src` with `c++format` through `make format`. Format
headers and tests with `clang-format` until `c++format` parses them reliably.

**Consequences:** CI and the pre-commit hook check `src` formatting. Headers and
tests are not currently format-checked in CI; see [ci.md](ci.md).

## D012: Third-party headers are system includes

**Status:** accepted

**Context:** Conan dependencies can emit warnings that are unrelated to project
code.

**Decision:** Declare Conan dependencies with `include_type: 'system'` in the
Meson dependency lookups.

**Consequences:** Third-party warnings are suppressed while project warnings
remain visible. New dependencies should follow the same pattern.

## D013: Defer README badges

**Status:** deferred

**Context:** Badges would point at unpublished packages or releases.

**Decision:** Add badges only with the first stable release, once every link
resolves to real project infrastructure.

**Consequences:** The README has a project-status note instead of a badge row.
The prerequisites and snippets live in [release.md](release.md).

## D014: Atomic in-place writes

**Status:** accepted

**Context:** A formatter that writes files must not leave a truncated or
partially written source file if something fails.

**Decision:** Write in-place output to a temporary file in the same directory,
preserve permissions, and rename it over the original. On Windows, remove the
destination before the rename.

**Consequences:** Failed writes clean up the temporary file. The original file
is replaced only after the new content is complete.
