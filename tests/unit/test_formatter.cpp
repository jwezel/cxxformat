#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "cxxfmt/formatter.hpp"
#include "cxxfmt/parser.hpp"
#include "cxxfmt/token.hpp"

using namespace cxxfmt;

namespace {

std::vector<std::string> tokenTexts(std::string_view source) {
  Parser parser;
  REQUIRE(parser.parse(source));
  const TokenStream tokens = TokenStream::build(parser.root(), source);
  std::vector<std::string> result;
  for (const auto &token: tokens.all()) {
    result.emplace_back(token.text);
  }
  return result;
}

const char *const kSiInput =
    R"(Display::Display(Keyboard &keyboard, int output, const Vector &position,
                 const Vector &size, const Vector &expandTo, Screen screen)
    : keyboard_(keyboard), output_{output}, screen_{screen},
      cursor_(enter(position)), terminalSize_{terminalSize()},
      foreground_{RgbWhite}, background_{RgbNone}, attributes_{},
      position_{screen == Screen::alternate? Vector{0, 0}
                : position == VectorMin    ? cursor_
                                            : position},
      maxSize_{min(expandTo == VectorMax? terminalSize_ : expandTo,
                   screen == Screen::alternate
                       ? terminalSize_
                       : Vector{toDim(terminalSize_.x() - position_.x()),
                                terminalSize_.y()})},
      text_(Null, size == VectorMin ? Vector{1, 1} : min(size, maxSize_)) {
  cursor(false);
  makeRoom(text_.height());
  keyboard.displayOffset(position_);
}
)";

const char *const kSiExpected = R"(Display::Display(
  Keyboard &keyboard,
  int output,
  const Vector &position,
  const Vector &size,
  const Vector &expandTo,
  Screen screen
):
  keyboard_(keyboard),
  output_{output},
  screen_{screen},
  cursor_(enter(position)),
  terminalSize_{terminalSize()},
  foreground_{RgbWhite},
  background_{RgbNone},
  attributes_{},
  position_{
    screen == Screen::alternate?
      Vector{0, 0}:
      position == VectorMin?
        cursor_:
        position
  },
  maxSize_{
    min(
      expandTo == VectorMax?
        terminalSize_:
        expandTo,
      screen == Screen::alternate?
        terminalSize_:
        Vector{toDim(terminalSize_.x() - position_.x()), terminalSize_.y()}
    )
  },
  text_(Null, size == VectorMin? Vector{1, 1}: min(size, maxSize_))
{
  cursor(false);
  makeRoom(text_.height());
  keyboard.displayOffset(position_);
}
)";

} // namespace

TEST_CASE("structured indentation example") {
  Options options = defaultOptions();
  const auto result = formatSource(options, kSiInput, "si.cpp");
  REQUIRE(result.ok);
  CHECK(result.text == kSiExpected);
}

TEST_CASE("formatting preserves the token sequence") {
  Options options = defaultOptions();
  const auto result = formatSource(options, kSiInput, "si.cpp");
  REQUIRE(result.ok);
  CHECK(tokenTexts(kSiInput) == tokenTexts(result.text));
}

TEST_CASE("formatting is idempotent") {
  Options options = defaultOptions();
  const auto first = formatSource(options, kSiInput, "si.cpp");
  REQUIRE(first.ok);
  const auto second = formatSource(options, first.text, "si.cpp");
  REQUIRE(second.ok);
  CHECK(second.text == first.text);
}

TEST_CASE("brace-less extern C definitions use function formatting") {
  Options options = defaultOptions();
  options.maxLineLength = 40;
  const std::string input = R"(extern "C" int f() { return 0; }

extern "C" int g();

extern "C" int value;

extern "C" {}

extern "C" VeryLongType * functionWithAVeryLongName(void) { return nullptr; }
)";
  const std::string expected = R"(extern "C" int f() {
  return 0;
}
extern "C" int g();
extern "C" int value;
extern "C" {}
extern "C" VeryLongType *functionWithAVeryLongName(
  void
) {
  return nullptr;
}
)";
  const auto result = formatSource(options, input, "linkage.cpp");
  REQUIRE(result.ok);
  CHECK(result.text == expected);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
  const auto second = formatSource(options, result.text, "linkage.cpp");
  REQUIRE(second.ok);
  CHECK(second.text == result.text);
}

TEST_CASE("colons attach to the preceding token") {
  Options options = defaultOptions();
  options.maxLineLength = 60;
  const std::string input = R"(struct Attribute : Expr {};
enum class Kind : unsigned char { first };
struct Flags { unsigned value : 3; };
Widget::Widget(int width) : width_(width) {}
void f() {
  for (auto & value : values) {}
  auto result = condition ? first : second;
  switch (value) {
  case 1:
    break;
  default:
    break;
  }
}
)";
  const std::string expected = R"(struct Attribute: Expr {};

enum class Kind: unsigned char { first };

struct Flags {
  unsigned value: 3;
};

Widget::Widget(int width): width_(width) {}

void f() {
  for (auto &value: values) {}
  auto result = condition? first: second;
  switch (value) {
    case 1:
    break;

    default:
    break;
  }
}
)";
  const auto result = formatSource(options, input, "colons.cpp");
  REQUIRE(result.ok);
  CHECK(result.text == expected);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
  const auto second = formatSource(options, result.text, "colons.cpp");
  REQUIRE(second.ok);
  CHECK(second.text == result.text);
}

TEST_CASE("context opener brace style") {
  Options options = defaultOptions();
  const std::string input = R"(struct Point { int x; int y; };
int add(int a, int b) { return a + b; }
int main() { if (true) { return 1; } else { return 0; } }
)";
  const auto result = formatSource(options, input, "basic.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("struct Point {") != std::string::npos);
  CHECK(result.text.find("int add(int a, int b) {") != std::string::npos);
  CHECK(result.text.find("if (true) {") != std::string::npos);
  CHECK(result.text.find("} else {") != std::string::npos);
}

TEST_CASE("declaration specifiers are preserved") {
  Options options = defaultOptions();
  const std::string input = R"(
template <typename T>
constexpr int veryLongFunctionName(int firstParameter, int secondParameter, int thirdParameter, int fourthParameter) {
  if constexpr (sizeof(T) > 1) {
    return 1;
  }
  return 0;
}
struct A {
  virtual constexpr int veryLongMethodName(int firstParameter, int secondParameter, int thirdParameter) const = 0;
};
)";
  const auto result = formatSource(options, input, "specifiers.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("constexpr int veryLongFunctionName") != std::string::npos);
  CHECK(result.text.find("if constexpr (") != std::string::npos);
  CHECK(result.text.find("virtual constexpr int veryLongMethodName") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("list contexts preserve tokens and stay idempotent") {
  Options options = defaultOptions();
  options.maxLineLength = 50;
  const std::string input =
      R"(template <typename FirstVeryLongTypeName, typename SecondVeryLongTypeName, typename ThirdVeryLongTypeName>
class Example;

typedef FirstVeryLongTypeName FirstAlias, SecondAlias, ThirdAlias;
int firstTopLevelName, secondTopLevelName = 0, thirdTopLevelName;
std::map<FirstVeryLongTypeName, std::vector<SecondVeryLongTypeName>> makeMap();

void f() {
  auto [firstVeryLongName, secondVeryLongName, thirdVeryLongName] = makeTuple();
  auto callback = [firstVeryLongName, secondVeryLongName, thirdVeryLongName](int firstParameter, int secondParameter) {
    return firstParameter + secondParameter;
  };
  static_assert(sizeof(FirstVeryLongTypeName) > sizeof(SecondVeryLongTypeName), "the first type must be larger than the second type");
  for (int firstCounter = 0, secondCounter = 0; firstCounter < 10; ++firstCounter) {
  }
  if (int firstValue = g(), secondValue = h(); firstValue < secondValue) {
  }
  auto pointer = new (buffer, alignment) VeryLongTypeName(firstArgument, secondArgument, thirdArgument);
}

template <typename T>
concept C = requires(T t) {
  { t.foo() } -> std::same_as<int>;
  typename T::type;
};

[[gnu::aligned(16), deprecated("use something else"), maybe_unused]] int value;
)";
  const auto result = formatSource(options, input, "lists.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("template <\n") != std::string::npos);
  CHECK(result.text.find("auto [\n") != std::string::npos);
  CHECK(result.text.find("static_assert(\n") != std::string::npos);
  CHECK(result.text.find("new (\n") != std::string::npos);
  CHECK(result.text.find("requires (\n") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
  const auto second = formatSource(options, result.text, "lists.cpp");
  REQUIRE(second.ok);
  CHECK(second.text == result.text);
}

TEST_CASE("structural breaks take priority over operators") {
  Options options = defaultOptions();
  options.maxLineLength = 60;
  const std::string input = "void f() {\n"
                            "  const std::size_t spaces = "
                            "static_cast<std::size_t>(veryLongIndentName) * "
                            "anotherVeryLongWidthName;\n"
                            "}\n";
  const auto result = formatSource(options, input, "structure.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("static_cast<std::size_t>(\n      veryLongIndentName\n    ) * "
                         "anotherVeryLongWidthName;") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("stream chains keep indented continuation lines") {
  Options options = defaultOptions();
  options.maxLineLength = 40;
  const std::string input = R"(void f() {
  std::cout << "Just like " << this << "
";
  conditionOneVeryLongName && conditionTwoVeryLongName || conditionThreeVeryLongName;
}
)";
  const std::string expected = R"(void f() {
  std::cout
    << "Just like "
    << this
    << "
";
  conditionOneVeryLongName
  && conditionTwoVeryLongName
  || conditionThreeVeryLongName;
}
)";
  const auto result = formatSource(options, input, "operators.cpp");
  REQUIRE(result.ok);
  CHECK(result.text == expected);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("assignments and assignment chains") {
  Options options = defaultOptions();
  options.maxLineLength = 40;
  const std::string input = R"(void f() {
  std::string line = source.substr(position, newline == std::string::npos ? std::string::npos : newline - position);
  result = firstVeryLongOperandName + secondVeryLongOperandName;
  variableA = variableB = aLongExpression;
  auto callback = [firstVeryLongName, secondVeryLongName](int first, int second) { return first + second; };
}
)";
  const std::string expected = R"(void f() {
  std::string line = source.substr(
    position,
    newline == std::string::npos?
      std::string::npos:
      newline - position
  );
  result =
    firstVeryLongOperandName
    + secondVeryLongOperandName;
  variableA =
  variableB =
    aLongExpression;
  auto callback = [
    firstVeryLongName,
    secondVeryLongName
  ](int first, int second) {
    return first + second;
  };
}
)";
  const auto result = formatSource(options, input, "assignments.cpp");
  REQUIRE(result.ok);
  CHECK(result.text == expected);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
  const auto second = formatSource(options, result.text, "assignments.cpp");
  REQUIRE(second.ok);
  CHECK(second.text == result.text);
}

TEST_CASE("stream types are detected locally") {
  Options options = defaultOptions();
  options.maxLineLength = 30;
  const std::string input = "void f(std::ostream & outputStream, std::istream & inputStream) {\n"
                            "  if (outputStream << aVeryLongValueName) {\n"
                            "  }\n"
                            "  while (inputStream >> aVeryLongValueName) {\n"
                            "  }\n"
                            "  int shifted = firstVeryLongValueName << secondVeryLongValueName;\n"
                            "}\n";
  const auto result = formatSource(options, input, "streams.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("outputStream\n      << aVeryLongValueName") != std::string::npos);
  CHECK(result.text.find("inputStream\n      >> aVeryLongValueName") != std::string::npos);
  CHECK(result.text.find("firstVeryLongValueName\n    << secondVeryLongValueName") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("long initializer-list declarations are broken") {
  Options options = defaultOptions();
  const std::string input = R"(bool isSpacedOperator(std::string_view text) {
  static const std::unordered_set<std::string_view> operators = {"+", "-", "*", "/", "%", "=", "==", "!=", "<", ">", "<=", ">=", "&&", "||", "&", "|", "^", "<<", ">>", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "<=>", "and", "or", "not", "bitand", "bitor", "xor", "compl",};
  return operators.contains(text);
}
)";
  const auto result = formatSource(options, input, "initializer.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("operators = {\n    \"+\",") != std::string::npos);
  CHECK(result.text.find("\"compl\",\n  };") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("namespace contents are not indented") {
  Options options = defaultOptions();
  const std::string input = R"(namespace a {
namespace b {
struct X {
  int value;
};
}
}
)";
  const auto result = formatSource(options, input, "namespace.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("namespace a {\nnamespace b {\nstruct X {") != std::string::npos);
  CHECK(result.text.find("  namespace b") == std::string::npos);
  CHECK(result.text.find("  struct X") == std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("labels share block indentation and get separation") {
  Options options = defaultOptions();
  const std::string input = R"(class Object {
public:
  Object() {}
  ~Object() = default;
private:
  int status;
};

void function(int status) {
  switch (status) {
  case 0:
  case 1:
    ++status;
    break;
  case 2:
    goto error;
  default:
    abort();
  }
error:
  error(status);
}
)";
  const auto result = formatSource(options, input, "labels.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("  public:\n  Object()") != std::string::npos);
  CHECK(result.text.find("\n\n  private:\n  int status;") != std::string::npos);
  CHECK(result.text.find("    case 0:\n    case 1:\n    ++status;") != std::string::npos);
  CHECK(result.text.find("    case 2:\n    goto error;\n\n    default:") != std::string::npos);
  CHECK(result.text.find("\n\n  error:\n  error(status);") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("braced case keeps the brace on the label line") {
  Options options = defaultOptions();
  const std::string input = R"(void f(int x) {
  switch (x) {
  case 1: {
    return;
  }
  default: {
    break;
  }
  }
}
)";
  const auto result = formatSource(options, input, "caseBlock.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("    case 1: {\n      return;\n    }") != std::string::npos);
  CHECK(result.text.find("\n\n    default: {") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("declarator operators bind to the name") {
  Options options = defaultOptions();
  const std::string input = "int main(int argc, char ** argv) { return 0; }\n"
                            "void f(const std::string & name, std::string * pointer, "
                            "std::string && rvalue, char * const * const qualified) {}\n"
                            "struct A { A & operator=(const A &) = default; int * operator&(); };\n";
  const auto result = formatSource(options, input, "pointers.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("char **argv") != std::string::npos);
  CHECK(result.text.find("char * *argv") == std::string::npos);
  CHECK(result.text.find("const std::string &name") != std::string::npos);
  CHECK(result.text.find("std::string *pointer") != std::string::npos);
  CHECK(result.text.find("std::string &&rvalue") != std::string::npos);
  CHECK(result.text.find("char *const *const qualified") != std::string::npos);
  CHECK(result.text.find("A &operator=(const A &)") != std::string::npos);
  CHECK(result.text.find("int *operator&()") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("function pointer and operator name spacing") {
  Options options = defaultOptions();
  const std::string input = "void f(void (* callback)(int), void (Type::* member)(int)) {}\n"
                            "void g(int *, int * const, int &, int &&, void (*)(int));\n"
                            "int operator+(int a, int b);\n"
                            "void * operator new[](std::size_t);\n"
                            "void operator delete[](void *) noexcept;\n"
                            "A operator co_await();\n"
                            "A operator\"\"_suffix(const char *, std::size_t);\n"
                            "bool operator not();\n"
                            "bool operator and(bool, bool);\n"
                            "struct A { A & operator=(const A &) = default; int * operator&(); };\n";
  const auto result = formatSource(options, input, "declarators.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("void (*callback)(int)") != std::string::npos);
  CHECK(result.text.find("void (Type::*member)(int)") != std::string::npos);
  CHECK(result.text.find("int *const") != std::string::npos);
  CHECK(result.text.find("void (*)(int)") != std::string::npos);
  CHECK(result.text.find("int operator+(int a, int b);") != std::string::npos);
  CHECK(result.text.find("void *operator new[](std::size_t);") != std::string::npos);
  CHECK(result.text.find("void operator delete[](void *) noexcept;") != std::string::npos);
  CHECK(result.text.find("A &operator=(const A &)") != std::string::npos);
  CHECK(result.text.find("int *operator&()") != std::string::npos);
  CHECK(tokenTexts(input) == tokenTexts(result.text));
}

TEST_CASE("string default arguments are preserved") {
  Options options = defaultOptions();
  const std::string input = "void f(std::string_view value = \"\") { (void)value; }\n";
  const auto result = formatSource(options, input, "defaults.cpp");
  REQUIRE(result.ok);
  CHECK(result.text.find("std::string_view value = \"\"") != std::string::npos);
}

TEST_CASE("syntax errors are reported") {
  Options options = defaultOptions();
  const auto result = formatSource(options, "int main( {", "broken.cpp");
  CHECK(!result.ok);
  CHECK(result.error.has_value());
  if (result.error) {
    CHECK(result.error->path == "broken.cpp");
  }
}
