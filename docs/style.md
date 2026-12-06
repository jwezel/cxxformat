# Structured indentation style

The `c++format` command implements the rules from [structured-indentation.org](https://structured-indentation.org). This document records the concrete choices used by the formatter. Implementation details live in [internals.md](internals.md); rationale and scope live in [DESIGN.md](../DESIGN.md).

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
* template parameter and argument lists where the parser can identify them
  safely.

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

An empty delimited context stays closed on one line: `foo()`, `[]`, `{}`.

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

## Linkage specifications

Brace-less `extern "C"` declarations and definitions use normal declaration and
function formatting:

```cpp
extern "C" int functionWithBody() {
  return 0;
}

extern "C" int declaredFunction();

extern "C" PythonppRuntime *pythonppRuntimeCreate(
  void
) {
  ...
}
```

An empty linkage block stays inline:

```cpp
extern "C" {}
```

## Namespaces

Namespace contents are not indented. The same applies to nested namespaces.

```cpp
namespace demo {
int value = 0;

struct Widget {
  int id;
};
}
```

## Labels

A label-like construct is an inline prefix for the following content. A newline
replaces the space, so the label and its content share the same indentation.

This applies to `case`, `default`, goto/identifier labels, and access
specifiers.

```cpp
class Object {
  public:
  Object() {}
  ~Object() = default;

  private:
  int status;
};
```

```cpp
void function(int status) {
  switch (status) {
    case 0:
    ++status;
    break;

    case 1:
    status = 42;
    break;

    case 2:
    goto error;

    default:
    abort();
  }

  error:
  error(status);
}
```

Rules:

* A blank line precedes a label when it follows previous content.
* No blank line precedes the first label in a block.
* No blank line separates consecutive empty labels, so fallthrough cases stay
  adjacent.
* An attached block keeps its brace on the label line:

```cpp
case 2: {
  doSomething();
}
```

## Break priority

When an expression does not fit and offers both a structural break and an
operator break, the structural break wins.

```cpp
const std::size_t spaces =
  static_cast<std::size_t>(
    veryLongIndentName
  ) * anotherVeryLongWidthName;
```

Only when no suitable structural break exists is the expression split at an
operator.

Ordinary binary operators move to the start of continuation lines and align
with the first operand:

```cpp
condition1
&& condition2
|| condition3;
```

Stream insertion and extraction chains are the exception. They indent their
continuation lines one extra level:

```cpp
std::cout
  << "Just like "
  << this
  << "\n";
```

A `<<` or `>>` chain is treated as a stream when its result is discarded, a
known standard stream is involved, a same-file name has a standard stream type,
or an operand is a string literal or a standard manipulator. Otherwise it is a
shift.

Assignment is a single-token context. The `=` stays at the end of the opening
line and the right-hand side is indented one level. A call, brace initializer,
lambda, parenthesized expression, or other direct opener on the right-hand side
stays on the `=` line and breaks its own contents.

```cpp
std::string line = source.substr(
  position,
  ...
);
```

```cpp
result =
  firstLongOperand
  + secondLongOperand;
```

Chained assignments align their operators:

```cpp
variableA =
variableB =
  aLongExpression;
```

## Declarator lists

A declaration with multiple declarators breaks after its type or specifier
prefix. A declaration with a single declarator does not break after the type.

```cpp
int
  firstVeryLongName,
  secondVeryLongName = 0,
  thirdVeryLongName;
```

Commas stay at the end of each declarator line. The final semicolon stays on
the final declarator line. This also applies to field declarations, `typedef`
definitions, and declarations in `for`/`if` initializers.

## Comma lists

Comma-separated lists are broken one item per line, with commas as suffixes:

```cpp
std::map<
  FirstVeryLongTypeName,
  SecondVeryLongTypeName
> makeMap();
```

```cpp
auto callback = [
  firstVeryLongName,
  secondVeryLongName,
  thirdVeryLongName
](
  int first,
  int second
) {
  return first + second;
};
```

The same rule applies to template parameters, lambda captures and parameters,
structured bindings, `static_assert` arguments, attribute arguments, `requires`
parameters, and `new` placement/constructor arguments.

## Control-flow headers

A classic `for` header that does not fit puts each semicolon-separated section
on its own line:

```cpp
for (
  int firstVeryLongCounter = 0, secondVeryLongCounter = 0;
  firstVeryLongCounter < 10;
  ++firstVeryLongCounter
) {}
```

An `if` header with an initializer uses the same layout: the initializer and
condition are written on separate indented lines, with the initializer's
semicolon kept as a suffix.

```cpp
if (
  int firstVeryLongValue = g(), secondVeryLongValue = h();
  firstVeryLongValue < secondVeryLongValue
) {}
```

## Requires expressions

A `requires` expression formats its parameter list like any other delimited
context. When it breaks, each requirement is written on its own indented line.
A simple `;` requirement stays attached to the preceding requirement.

```cpp
template <typename T>
concept C = requires (
  T firstVeryLongParameterName
) {
  {firstVeryLongParameterName.foo()} -> std::same_as<int>;
  typename T::type;
};
```

## Attributes

When an attribute declaration does not fit, the outer brackets break and each
attribute is written on its own line. An attribute's arguments use the normal
comma-list layout.

```cpp
[[
  gnu::aligned(16),
  deprecated("use something else instead of this value"),
  maybe_unused
]]
int value;
```

## New expressions

`new` placement arguments and constructor or braced initializer arguments are
formatted as comma lists when they do not fit:

```cpp
auto pointer = new (
  buffer,
  alignment
) VeryLongTypeName(
  firstArgument,
  secondArgument,
  thirdArgument
);
```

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

## Braced initializers

A braced initializer keeps its `{` on the assignment line and breaks its
elements one per line:

```cpp
static const std::unordered_set<std::string_view> operators = {
  "+",
  "-",
  "*",
};
```

## Declarators

Pointer and reference operators are prefixes of the declarator name:

```cpp
std::string &name;
std::string *pointer;
std::string &&rvalue;
char **argv;
char *const *const qualified;
```

Grouped declarators keep their parentheses:

```cpp
void (*callback)(int);
void (Type::*member)(int);
int Type::*memberPointer;
```

Operator names attach directly to the declarator operator:

```cpp
A &operator=(const A &);
int *operator&();
```

## Colons

A colon attaches to the preceding token and is followed by a space when content
continues on the same line:

```cpp
struct Attribute: Expr {};
enum class Kind: unsigned char {};
int bits: 3;
for (auto &value: values) {}
Widget::Widget(int width): width_(width) {}
condition? first: second;
case 1:
default:
public:
```

## Spacing

* `Type &name`, `Type *name`, `Type &&name`, and `char **name` for declarators.
* Unary `&value`, `*pointer` without a space.
* Spaces around binary operators.
* No spaces around `::`, `.`, `->`, `++`, or `--`.
* `if (`, `for (`, `while (`, `switch (`, `catch (`, and `requires (`.
* Calls use `name(`.
* No space before `,`, `;`, `)`, `]`, or `}`.
* One space after `,` and `;`.
* Templates use `template <...>` with a space, and `vector<int>` without spaces inside the angle brackets.

## Blank lines

* `groupSeparation` blank lines between different kinds of top-level definitions.
* One blank line between function/type definitions of the same kind.
* Consecutive variable, using, include, and preprocessor declarations stay together without blank lines.
* `structSeparation` extra blank lines between class and struct groups.
* Inside functions and classes, runs of blank lines collapse to at most one.
* A blank line separates a label-like construct from preceding content in the
  same block.
* Include blocks have no blank lines between contiguous includes and one blank line before the next definition.

## Comments and preprocessing

* Comment text is preserved verbatim; comments are never reflowed.
* A trailing comment stays on its line when possible. When the host construct is broken, it may move to its own line.
* Preprocessor directives are written at column 0.
* Code inside `#if`/`#else` branches and macro bodies is preserved as-is.

## Idempotence

Formatting is idempotent: formatting an already formatted file must not change it. The test suite verifies this for every golden fixture.
