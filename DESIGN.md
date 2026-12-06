# Design and decisions

This file records the architecture and design decisions that shape the
formatter and the project. Each entry states the context, the decision, and the
consequences contributors should keep in mind. User-facing rules are documented
in [docs/style.md](docs/style.md).

## Architecture

`cxxformat` is a token-preserving formatter built on `tree-sitter-cpp`. The
pipeline is:

```text
main -> Context -> CLI -> configuration -> input discovery
     -> parser -> token stream -> formatter -> output
```

See [docs/architecture.md](docs/architecture.md) for module responsibilities and
data flow, and [docs/internals.md](docs/internals.md) for implementation details.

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

## D003: Ordinary binary operators lead continuation lines

**Status:** accepted

**Context:** Broken binary expressions need a consistent operator position.

**Decision:** Put ordinary non-assignment binary operators at the start of
continuation lines, aligned with the first operand. Stream insertion and
extraction chains (`<<` and `>>`) are the exception: they indent continuation
lines one extra level.

**Consequences:** Logical, arithmetic, comparison, and bit-shift operators
align with the first operand. Stream chains read as indented insertion lists.

## D004: Assignment is a single-token context

**Status:** accepted

**Context:** Assignments read best when the operator stays with the left-hand
side and the value is visibly separate.

**Decision:** Keep assignment operators at the end of the opening line and
indent the right-hand side. A direct call, brace initializer, lambda,
parenthesized expression, or other opener on the right-hand side stays on the
`=` line and breaks its own contents. Chained assignment operators align at the
same indentation; only the final right-hand side is indented.

**Consequences:** Assignments use:

```cpp
std::string line = source.substr(
  position,
  ...
);

result =
  firstLongOperand
  + secondLongOperand;

variableA =
variableB =
  aLongExpression;
```

The `=` rule applies only to assignment expressions and variable
initialization, not to default arguments, aliases, enum values, or other uses
of `=`.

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
tests are not currently format-checked in CI; see [docs/ci.md](docs/ci.md).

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
The prerequisites and snippets live in [docs/release.md](docs/release.md).

## D014: Atomic in-place writes

**Status:** accepted

**Context:** A formatter that writes files must not leave a truncated or
partially written source file if something fails.

**Decision:** Write in-place output to a temporary file in the same directory,
preserve permissions, and rename it over the original. On Windows, remove the
destination before the rename.

**Consequences:** Failed writes clean up the temporary file. The original file
is replaced only after the new content is complete.

## D015: Stream detection is syntactic

**Status:** accepted

**Context:** The formatter uses tree-sitter and has no compiler type
information, so it cannot reliably distinguish every stream insertion from
every shift.

**Decision:** Classify a `<<` or `>>` chain as a stream when any of these hold:

* the result is discarded, as in an expression statement or `for` update;
* the leftmost operand is a known standard stream object;
* the leftmost operand is a same-file name declared with a standard stream
  type, or a simple `auto` alias of one;
* an operand is a string literal or a standard manipulator.

Otherwise, treat the operator as an ordinary shift.

**Consequences:** Discarded streaming and ordinary standard streams are
handled without type information. Custom stream types from headers, aliases
from headers, and `auto` values deduced from function returns may still be
formatted as shifts when their result is used.

## D016: Direct RHS openers outrank the `=` break

**Status:** accepted

**Context:** Assignments with a direct delimited right-hand side already have a
natural context opener.

**Decision:** Break after `=` only when the top-level right-hand side is not a
call, parenthesized expression, initializer list, compound literal, lambda, or
`new` expression with placement/arguments. Binary, ternary, unary, and other
non-delimited right-hand sides break after `=` first.

**Consequences:** Calls, braces, and lambdas keep their opener on the assignment
line. Nested delimiters inside a binary right-hand side do not override the
`=` break.

## D017: Pointer and reference declarators are prefixes

**Status:** accepted

**Context:** A declaration such as `std::string & name` treats `&` like a
separate token between the type and the name. In C++ grammar it is a prefix
operator on the declarator.

**Decision:** Put a space before the first declarator operator, but none after
it. Keep consecutive declarator operators compact. Grouped declarators keep
their parentheses, and operator names attach to the declarator operator.

**Consequences:** Declarations use:

```cpp
std::string &name;
std::string *pointer;
std::string &&rvalue;
char **argv;
char *const *const qualified;

void (*callback)(int);
void (Type::*member)(int);
int Type::*memberPointer;

A &operator=(const A &);
int *operator&();
```

## D018: Colons attach to the preceding token

**Status:** accepted

**Context:** Colons introduce base classes, enum underlying types, bitfields,
range-based for clauses, constructor initializers, ternaries, labels, and access
specifiers. Spacing them like separate punctuation makes the output inconsistent
with the other punctuation tokens.

**Decision:** Never write a space before `:`. Write a space after it when
content continues on the same line. The scope operator `::` is unaffected.

**Consequences:** Declarations use `struct Attribute: Expr`,
`enum class Kind: unsigned char`, `int bits: 3`, `for (auto &value: values)`,
and `condition? first: second`.
