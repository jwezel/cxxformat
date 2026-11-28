# Structured indentation style

`c++format` implements the rules from [structured-indentation.org](https://structured-indentation.org). This document records the concrete choices used by the formatter.

## Core rule

When a context does not fit on the current line:

1. Write the token that opens the context last on the line.
2. Indent the contents one level.
3. Write the closing token on its own dedented line.
4. Write items in the context below one another.

Expression and initializer contexts that fit stay on one line. Braced statement blocks are always multiline unless they are empty. If no safe break exists, the line is allowed to exceed the configured maximum rather than changing tokens.

## Delimited contexts

This applies to:

* function parameters and arguments,
* parenthesized expressions,
* `{}` initializer lists,
* template argument lists where the parser can identify them safely.

```cpp
min(
  expandTo == VectorMax?
    terminalSize_:
    expandTo,
  screen == Screen::alternate?
    terminalSize_:
    Vector{toDim(terminalSize_.x() - position_.x()), terminalSize_.y()}
)
```

Trailing commas and semicolons stay with the closing token: `),`, `};`, `},`.

## Braces

A brace is a context opener. If syntax precedes it on the current line, the brace stays on that line:

```cpp
struct Point {
  int x;
  int y;
};

void draw() {
  if (ready) {
    render();
  } else {
    wait();
  }
}
```

If the header breaks, the brace stays with the closing header token:

```cpp
void draw(
  int width,
  int height
) {
  ...
}
```

After a broken constructor initializer list there is no header syntax immediately before the brace, so the brace starts a dedented line:

```cpp
Widget::Widget(
  int width,
  int height
):
  width_(width),
  height_(height)
{
  ...
}
```

The same rule applies to a broken base-class clause.

## Ternary expressions

Inline ternaries use no space before `?` or `:`:

```cpp
int value = size == VectorMin? Vector{1, 1}: min(size, maxSize_);
```

A broken ternary puts the condition and `?` on one line, indents the then-branch, appends `:` to it, and puts the else-branch at the same indentation:

```cpp
position_{
  screen == Screen::alternate?
    Vector{0, 0}:
    position == VectorMin?
      cursor_:
      position
}
```

## Constructor initializer lists

If the header and initializer list fit, they stay together:

```cpp
Widget::Widget(int width, int height): width_(width), height_(height) {}
```

Otherwise the signature breaks, the colon stays attached to the closing `)`, and members are written one per line.

## Spacing

* `Type & name`, `Type * name`, `Type && name` for declarators.
* Unary `&value`, `*pointer` without a space.
* Spaces around binary operators.
* No spaces around `::`, `.`, `->`, `++`, or `--`.
* `if (`, `for (`, `while (`, `switch (`, `catch (`, and `requires (`.
* Calls use `name(`.
* No space before `,`, `;`, `)`, `]`, or `}`.
* One space after `,` and `;`.
* Access specifiers are dedented to the class indentation.
* `case` and `default` align with the enclosing `switch`.
* Templates use `template <...>` with a space, and `vector<int>` without spaces inside the angle brackets.

## Blank lines

* `groupSeparation` blank lines between different kinds of top-level definitions.
* One blank line between function/type definitions of the same kind.
* Consecutive variable, using, include, and preprocessor declarations stay together without blank lines.
* `structSeparation` extra blank lines between class and struct groups.
* Inside functions and classes, runs of blank lines collapse to at most one.
* Include blocks have no blank lines between contiguous includes and one blank line before the next definition.

## Comments and preprocessing

* Comment text is preserved verbatim; comments are never reflowed.
* A trailing comment stays on its line when possible. When the host construct is broken, it may move to its own line.
* Preprocessor directives are written at column 0.
* Code inside `#if`/`#else` branches and macro bodies is preserved as-is.

## Idempotence

Formatting is idempotent: formatting an already formatted file must not change it. The test suite verifies this for every golden fixture.
