# Formatter internals

This document explains how the formatter turns a tree-sitter syntax tree into
token-preserving output. It is intended for contributors adding or changing
formatting support. The resulting rules are documented in [style.md](style.md).

## Source of truth: tokens

The parser provides the structure, but the token stream provides the text.
`TokenStream::build` walks the tree, collects leaf tokens, sorts and
deduplicates them, and then marks syntactic flags on each token.

Each `Token` records:

* its kind (`Identifier`, `Keyword`, `Number`, `String`, `Punctuation`,
  `Operator`, comments, preprocessor tokens, and so on),
* the original text as a view into the source buffer,
* byte offsets and line/column positions,
* syntactic flags used for spacing and classification.

Opaque tokens are comments, preprocessor directives, string literals, and
character literals. They are copied verbatim. `renderTokens` refuses to build
an inline representation when it sees an opaque token or embedded newline, so
callers fall back to a specialized formatter or to raw source text.

Important token flags:

| Flag | Meaning |
|---|---|
| `TokenFlagUnaryPrefix`, `TokenFlagUnaryPostfix` | Distinguishes unary `&`, `*`, `++`, and `--` from binary or declarator uses. |
| `TokenFlagDeclaratorOp` | Pointer/reference operator in a declarator. |
| `TokenFlagDeclaratorParen` | Parentheses around a grouped declarator such as `(*name)`. |
| `TokenFlagTemplateAngle` | `<` or `>` belonging to a template list. |
| `TokenFlagTernaryQuestion`, `TokenFlagTernaryColon` | Ternary punctuation. |
| `TokenFlagRangeColon`, `TokenFlagInitColon`, `TokenFlagLabelColon`, `TokenFlagBitfieldColon` | Colon roles that need different spacing. |
| `TokenFlagOperatorName` | `operator` followed by an operator symbol. |
| `TokenFlagSpacedColon` | Colon that keeps a following space. |
| `TokenFlagTrailingArrow` | Trailing return arrow. |

## Pipeline

```text
formatSource
  -> Parser::parse
  -> reject syntax errors unless allowParseErrors
  -> TokenStream::build
  -> Formatter::run
       -> formatUnits(root)
       -> formatStatement / formatExpression
       -> Writer
```

`Formatter::run` formats the root's children as top-level units and ends with a
single trailing newline. `formatUnits` groups statements, comments, and labels,
then decides blank-line separation. Block bodies use the same function with
`topLevel` set to false.

## Writer

`Writer` owns the output buffer and the current layout state:

* indentation level and indent width,
* current column,
* whether the output is at the start of a line,
* the buffer itself.

`write` inserts indentation when it writes the first text on a line. `newline`,
`ensureNewline`, and `blankLines` manage vertical spacing. `startLine` and
`writeRaw` are used for opaque text that must not be re-indented or re-spaced.

`effectiveColumn` reports the column where the next text would start.
`Formatter::fits` uses it together with `maxLineLength` to decide whether an
inline representation is acceptable. When no safe break exists, output may
exceed the configured width rather than changing tokens.

## Rendering inline text

`renderInline(node)` and `renderRange(begin, end)` reconstruct source text from
tokens. `needsSpace` decides whether two adjacent tokens need a space, using
token kinds and flags. This is what keeps declarations, operators, and template
angles readable without storing original whitespace.

`writeInlineOrRaw` is the fallback: it writes inline text when possible;
otherwise it writes the original source range through `Writer::writeRaw`.

## Statement dispatch

`formatStatement` handles:

* comments and preprocessor directives,
* function definitions, declarations, and field declarations,
* `static_assert` and `concept` definitions,
* type definitions, namespaces, and linkage specifications,
* class, struct, and enum specifiers,
* templates,
* access specifiers, `if`, `for`, range-`for`, `while`, `do`, `switch`,
  `try`, `case`, and labeled statements,
* compound statements, returns, throws, and expression statements.

If no specialized path applies, it tries an inline rendering and then falls
back to raw text.

`formatLinkageSpecification` handles both braced declaration lists and
brace-less single declarations or function definitions. Brace-less bodies go
through normal statement/function formatting; empty braced blocks stay inline.

## Expression dispatch

`formatExpression` handles:

* string and character literals (raw, verbatim),
* lambdas,
* inline text that fits,
* ternaries,
* binary and assignment expressions,
* calls,
* parenthesized expressions, argument lists, parameter lists, initializer
  lists, and template parameter/argument lists,
* compound literals and field initializers,
* `new` expressions,
* `requires` expressions,
* subscript expressions.

Everything else is emitted inline or raw.

## Structural breaks

A structural break is a break inside a context that has a natural opener and
closer. `hasStructuralBreak` recognizes calls, parenthesized expressions,
initializer lists, template lists, compound literals, binary/assignment
expressions, unary and pointer expressions, ternaries, lambdas, `new` and
`requires` expressions, field expressions, and subscripts.

When a binary expression contains a structural break, `formatBinaryStructural`
formats that operand structurally. Structural breaks take priority over
splitting at the operator.

`formatBinary` then classifies non-assignment operators into two styles:

* ordinary operators (`+`, `&&`, `||`, comparisons, shifts) start continuation
  lines at the same indentation as the first operand;
* stream insertions and extractions (`<<`, `>>`) start continuation lines one
  level deeper.

The stream style is chosen by `classifyBinaryStyle`:

* a discarded `<<`/`>>` result, as in an expression statement or `for` update;
* a known standard stream object;
* a same-file identifier declared with a standard stream type, or a simple
  `auto` alias;
* a string literal or standard manipulator operand.

Otherwise the operator is treated as a shift. Stream aliases and symbols are
collected in the formatter constructor by `collectStreamAliases` and
`collectSymbols`. Symbol lookup is scope-aware; later `collectSymbols(true)`
passes resolve `auto` aliases such as `auto &out = std::cout`.

Assignments are handled separately by `formatAssignmentChain`:

* every assignment operator in a chain aligns at the same indentation;
* the final right-hand side is indented one level;
* a direct call, brace initializer, lambda, parenthesized expression, compound
  literal, or `new` expression with arguments keeps its opener on the `=` line;
* other right-hand sides break after `=` first.

`formatInitializer` applies the same `=` rule to declaration initializers.

## Delimited contexts

`formatDelimited` is the common path for `()`, `[]`, `{}`, and `<>`:

* if it fits and the caller did not force a break, it stays inline;
* an empty list stays inline as `()`, `[]`, or `{}`;
* otherwise the opener ends the line, each item is written on its own indented
  line, commas remain suffixes, and the closer is dedented;
* an existing trailing comma is preserved;
* comments inside the list keep their own lines.

The caller decides when a break is required. For example, call arguments and
initializer lists force a break once the whole expression does not fit.

## Declarator lists

`formatDeclaratorList` is used by declarations, field declarations, `typedef`
definitions, and `for`/`if` initializers. It only activates when the
declaration has a comma and at least two declarators:

```text
prefix
  firstDeclarator,
  secondDeclarator,
  thirdDeclarator;
```

A single declarator is left to the normal initializer/function-declarator
paths. `formatDeclaratorItem` applies the assignment rule to long initializers
inside a declarator list.

## Control-flow headers

`if` and classic `for` headers need special handling because the grammar wraps
initializers in a `condition_clause`.

* `conditionValue` extracts the actual condition value.
* `formatIf` preserves a `condition_clause` initializer and formats the
  initializer and condition on separate indented lines when the header does not
  fit. Earlier code rendered the whole header as text and could drop the
  initializer; keep the field-based path when changing this function.
* `formatFor` uses the `initializer`, `condition`, `update`, and `body` fields.
  A broken header puts each semicolon-separated section on its own indented
  line and keeps the closing `)` dedented.
* `formatForInit` formats a declaration or expression initializer and ensures
  the trailing semicolon.
* Range-`for` headers currently use the raw header text and are not broken.

## Attributes, requires, and new

* `formatAttributeDeclaration` breaks `[[...]]` with one attribute per line
  when the whole declaration does not fit. `formatAttribute` handles a single
  attribute and its argument list.
* `formatRequiresExpression` formats the optional parameter list, then writes
  each requirement on its own indented line. Simple `;` requirements are
  attached to the preceding requirement.
* `formatConceptDefinition` renders the concept prefix, then the trailing
  `requires` expression.
* `formatNewExpression` formats the optional placement argument list, the type,
  and the constructor/initializer list. Braced initialization is handled as an
  initializer list.

## Adding a new construct

1. Inspect the tree with `--dump-ast` and the token stream with
   `--dump-tokens`.
2. Add a dispatch branch in `formatStatement` or `formatExpression`.
3. Preserve any prefix, separator, and suffix tokens with `renderRange`.
4. Add structural-break support in `hasStructuralBreak` and
   `formatOperandStructural` if the construct can open a context.
5. Add a fixture under `tests/fixtures/<name>/` and a focused unit test.
6. Verify token preservation and idempotence.
7. Run `c++format -i src` and the full test suite.

## Debugging

```sh
# Show the tree-sitter syntax tree for one file.
build/meson/src/c++format --no-config --dump-ast file.cpp

# Show token kinds, text, positions, and flags.
build/meson/src/c++format --no-config --dump-tokens file.cpp

# Format a scratch file at a narrow width.
build/meson/src/c++format --no-config -m 40 file.cpp
```

`--dump-ast` and `--dump-tokens` require exactly one input and do not write
files.

## Grammar quirks

* `if` initializers and conditions are wrapped in `condition_clause`; do not
  render the whole `if` header blindly or the initializer can be lost.
* `for` conditions can also be wrapped in `condition_clause`.
* `tree-sitter-cpp` 0.23.4 rejects `= {}` default arguments. Use `= ""` or
  `= Type{}` in project code.
* Template angle brackets are ambiguous. Prefix formatting only breaks a
  `template_argument_list` that the parser identifies safely.
* Lambda formatting must preserve the tokens between the capture list,
  declarator, and body; they carry specifiers such as `mutable`, `constexpr`,
  and exception specifications.
* Attributes are `attribute_declaration` nodes containing one or more
  attributes; each attribute may own a nested `argument_list`.

## Current boundaries

* `asm` operand lists and comma-operator expressions are deferred and are not
  formatted as comma lists.
* Unrecognized constructs fall back to inline or raw text and may remain long.
* Formatting is not checked against a compiler AST. Review changes in version
  control.
