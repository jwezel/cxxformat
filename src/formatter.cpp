#include "cxxfmt/formatter.hpp"
#include "cxxfmt/context.hpp"
#include "cxxfmt/parser.hpp"
#include "cxxfmt/token.hpp"
#include <algorithm>
#include <cctype>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace cxxfmt {
namespace {
bool isWordKind(TokenKind kind) {
  switch (kind) {
    case TokenKind::Identifier:
    case TokenKind::Keyword:
    case TokenKind::Number:
    case TokenKind::String:
    case TokenKind::Character:
    return true;

    default:
    return false;
  }
}

bool isControlKeyword(std::string_view text) {
  return
    text == "if"
    || text == "for"
    || text == "while"
    || text == "switch"
    || text == "catch"
    || text == "requires";
}

bool isSpacedOperator(std::string_view text) {
  static const std::unordered_set<std::string_view> operators = {
    "+",
    "-",
    "*",
    "/",
    "%",
    "=",
    "==",
    "!=",
    "<",
    ">",
    "<=",
    ">=",
    "&&",
    "||",
    "&",
    "|",
    "^",
    "<<",
    ">>",
    "+=",
    "-=",
    "*=",
    "/=",
    "%=",
    "&=",
    "|=",
    "^=",
    "<<=",
    ">>=",
    "<=>",
    "and",
    "or",
    "not",
    "bitand",
    "bitor",
    "xor",
    "compl",
  };
  return operators.contains(text);
}

bool isAssignmentOperator(std::string_view text) {
  return
    text == "="
    || text == "+="
    || text == "-="
    || text == "*="
    || text == "/="
    || text == "%="
    || text == "&="
    || text == "|="
    || text == "^="
    || text == "<<="
    || text == ">>=";
}

bool isStreamOperator(std::string_view text) {
  return text == "<<" || text == ">>";
}

bool isStringLiteralType(std::string_view type) {
  return
    type == "string_literal"
    || type == "raw_string_literal"
    || type == "concatenated_string"
    || type == "char_literal";
}

bool isStreamObjectText(std::string_view text) {
  static const std::unordered_set<std::string_view> objects = {
    "std::cout",
    "std::cerr",
    "std::clog",
    "std::wcout",
    "std::wcerr",
    "std::wclog",
    "std::cin",
    "std::wcin",
    "cout",
    "cerr",
    "clog",
    "wcout",
    "wcerr",
    "wclog",
    "cin",
    "wcin",
  };
  if (text.starts_with("::")) {
    text.remove_prefix(2);
  }
  return objects.contains(text);
}

bool isStreamTypeName(std::string_view text) {
  static const std::unordered_set<std::string_view> names = {
    "ostream",
    "wostream",
    "istream",
    "wistream",
    "iostream",
    "wiostream",
    "ostringstream",
    "wostringstream",
    "istringstream",
    "wistringstream",
    "stringstream",
    "wstringstream",
    "ofstream",
    "wofstream",
    "ifstream",
    "wifstream",
    "fstream",
    "wfstream",
    "osyncstream",
    "wosyncstream",
    "spanstream",
    "wspanstream",
    "ispanstream",
    "wispanstream",
    "ospanstream",
    "wospanstream",
    "basic_ostream",
    "basic_istream",
    "basic_iostream",
    "basic_ostringstream",
    "basic_istringstream",
    "basic_stringstream",
    "basic_ofstream",
    "basic_ifstream",
    "basic_fstream",
    "basic_osyncstream",
    "basic_spanstream",
    "basic_ispanstream",
    "basic_ospanstream",
  };
  return names.contains(text);
}

bool isManipulatorText(std::string_view text) {
  static const std::unordered_set<std::string_view> manipulators = {
    "std::endl",
    "std::ends",
    "std::flush",
    "std::ws",
    "std::hex",
    "std::dec",
    "std::oct",
    "std::fixed",
    "std::scientific",
    "std::boolalpha",
    "std::noboolalpha",
    "std::showbase",
    "std::noshowbase",
    "std::showpoint",
    "std::noshowpoint",
    "std::showpos",
    "std::noshowpos",
    "std::skipws",
    "std::noskipws",
    "std::uppercase",
    "std::nouppercase",
    "std::unitbuf",
    "std::nounitbuf",
    "std::internal",
    "std::left",
    "std::right",
    "std::setw",
    "std::setfill",
    "std::setprecision",
    "std::setbase",
    "std::put_time",
    "std::get_time",
    "std::quoted",
    "endl",
    "ends",
    "flush",
    "ws",
    "hex",
    "dec",
    "oct",
    "fixed",
    "scientific",
    "boolalpha",
    "noboolalpha",
    "showbase",
    "noshowbase",
    "showpoint",
    "noshowpoint",
    "showpos",
    "noshowpos",
    "skipws",
    "noskipws",
    "uppercase",
    "nouppercase",
    "unitbuf",
    "nounitbuf",
    "internal",
    "left",
    "right",
    "setw",
    "setfill",
    "setprecision",
    "setbase",
    "put_time",
    "get_time",
    "quoted",
  };
  if (text.starts_with("::")) {
    text.remove_prefix(2);
  }
  return manipulators.contains(text);
}

class Writer {
  public:
  explicit Writer(std::size_t indentWidth): indentWidth_(indentWidth) {}

  void setIndent(int indent) {
    indent_ = std::max(0, indent);
  }

  [[nodiscard]] std::size_t effectiveColumn() const {
    if (lineStart_) {
      return static_cast<std::size_t>(indent_) * indentWidth_;
    }
    return column_;
  }

  [[nodiscard]] bool atLineStart() const {
    return lineStart_;
  }

  [[nodiscard]] bool endsWith(char value) const {
    for (auto it = buffer_.rbegin(); it != buffer_.rend(); ++it) {
      if (*it == '\n' || *it == ' ' || *it == '\t') {
        continue;
      }
      return *it == value;
    }
    return false;
  }

  void write(std::string_view text) {
    if (text.empty()) {
      return;
    }
    if (lineStart_) {
      const std::size_t spaces =
        static_cast<std::size_t>(indent_) * indentWidth_;
      buffer_.append(spaces, ' ');
      column_ = spaces;
      lineStart_ = false;
    }
    buffer_.append(text);
    for (char ch : text) {
      if (ch == '\n') {
        lineStart_ = true;
        column_ = 0;
      } else {
        ++column_;
      }
    }
    if (!text.empty() && text.back() == '\n') {
      lineStart_ = true;
      column_ = 0;
    }
  }

  void startLine() {
    if (lineStart_) {
      const std::size_t spaces =
        static_cast<std::size_t>(indent_) * indentWidth_;
      buffer_.append(spaces, ' ');
      column_ = spaces;
      lineStart_ = false;
    }
  }

  void writeRaw(std::string_view text) {
    buffer_.append(text);
    for (char ch : text) {
      if (ch == '\n') {
        lineStart_ = true;
        column_ = 0;
      } else if (lineStart_) {
        lineStart_ = false;
        column_ = 1;
      } else {
        ++column_;
      }
    }
  }

  void space() {
    if (
      !lineStart_
      && !buffer_.empty()
      && buffer_.back() != ' '
      && buffer_.back() != '\n'
    ) {
      buffer_.push_back(' ');
      ++column_;
    }
  }

  void newline() {
    trimTrailingSpaces();
    buffer_.push_back('\n');
    lineStart_ = true;
    column_ = 0;
  }

  void ensureNewline() {
    if (!lineStart_) {
      newline();
    }
  }

  void blankLines(std::size_t count) {
    ensureNewline();
    for (std::size_t i = 0; i < count; ++i) {
      buffer_.push_back('\n');
    }
    lineStart_ = true;
    column_ = 0;
  }

  [[nodiscard]] std::string take() {
    trimTrailingSpaces();
    ensureNewline();
    return std::move(buffer_);
  }

  private:
  void trimTrailingSpaces() {
    while (
      !buffer_.empty() &&(buffer_.back() == ' ' || buffer_.back() == '\t')
    ) {
      buffer_.pop_back();
    }
  }

  std::string buffer_;
  std::size_t indentWidth_ = 2;
  int indent_ = 0;
  std::size_t column_ = 0;
  bool lineStart_ = true;
};

class Formatter {
  public:
  Formatter(const Options &options, std::string_view source, TSNode root):
    options_(options),
    source_(source),
    tokens_(TokenStream::build(root, source)),
    out_(options.indentWidth)
  {
    root_ = root;
    collectStreamAliases();
    collectSymbols(false);
    collectSymbols(true);
  }

  std::string run() {
    const auto children = allChildren(root_);
    formatUnits(children, 0, true);
    return out_.take();
  }

  private:
  enum class BinaryStyle { Ordinary, Stream };

  struct Symbol {
    std::string name;
    std::uint32_t begin = 0;
    std::uint32_t end = 0;
    bool stream = false;
  };

  enum class DeclKind {
    None,
    Comment,
    Preprocessor,
    Include,
    Namespace,
    Class,
    Struct,
    Enum,
    Function,
    FunctionDecl,
    Variable,
    Field,
    Using,
    Label,
    Other,
  };

  struct Unit {
    std::vector<TSNode> leading;
    TSNode node{};
    std::vector<TSNode> trailing;
  };

  [[nodiscard]] bool isNull(TSNode node) const {
    return ts_node_is_null(node);
  }

  [[nodiscard]] std::string_view typeOf(TSNode node) const {
    if (isNull(node)) {
      return {};
    }
    return ts_node_type(node);
  }

  [[nodiscard]] std::string_view textOf(TSNode node) const {
    if (isNull(node)) {
      return {};
    }
    const std::uint32_t begin = ts_node_start_byte(node);
    const std::uint32_t end = ts_node_end_byte(node);
    if (begin > source_.size() || end > source_.size() || begin > end) {
      return {};
    }
    return source_.substr(begin, end - begin);
  }

  [[nodiscard]] bool isComment(TSNode node) const {
    return typeOf(node) == "comment";
  }

  [[nodiscard]] bool isPreprocessor(TSNode node) const {
    return typeOf(node).starts_with("preproc");
  }

  [[nodiscard]] TSNode field(
    TSNode node,
    const char *name,
    std::size_t length
  ) const {
    if (isNull(node)) {
      return TSNode{};
    }
    return
      ts_node_child_by_field_name(
        node,
        name,
        static_cast<std::uint32_t>(length)
      );
  }

  [[nodiscard]] std::vector<TSNode> allChildren(TSNode node) const {
    std::vector<TSNode> result;
    if (isNull(node)) {
      return result;
    }
    const std::uint32_t count = ts_node_child_count(node);
    result.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
      result.push_back(ts_node_child(node, i));
    }
    return result;
  }

  [[nodiscard]] std::vector<TSNode> namedChildren(TSNode node) const {
    std::vector<TSNode> result;
    if (isNull(node)) {
      return result;
    }
    const std::uint32_t count = ts_node_named_child_count(node);
    result.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
      result.push_back(ts_node_named_child(node, i));
    }
    return result;
  }

  [[nodiscard]] std::optional<
    TSNode
  > childOfType(TSNode node, std::string_view wanted) const {
    for (const auto &child : allChildren(node)) {
      if (typeOf(child) == wanted) {
        return child;
      }
    }
    return std::nullopt;
  }

  [[nodiscard]] std::optional<
    TSNode
  > descendantOfType(TSNode node, std::string_view wanted) const {
    if (isNull(node)) {
      return std::nullopt;
    }
    if (typeOf(node) == wanted) {
      return node;
    }
    for (const auto &child : allChildren(node)) {
      if (const auto found = descendantOfType(child, wanted)) {
        return found;
      }
    }
    return std::nullopt;
  }

  [[nodiscard]] bool fits(std::string_view text, std::size_t extra = 0) const {
    return
      out_.effectiveColumn() + text.size() + extra <= options_.maxLineLength;
  }

  [[nodiscard]] bool sameLine(TSNode left, TSNode right) const {
    if (isNull(left) || isNull(right)) {
      return false;
    }
    return ts_node_end_point(left).row == ts_node_start_point(right).row;
  }

  [[nodiscard]] std::size_t blankLinesBetween(
    std::uint32_t previousEnd,
    std::uint32_t nextBegin
  ) const {
    if (nextBegin <= previousEnd || nextBegin > source_.size()) {
      return 0;
    }
    std::size_t newlines = 0;
    for (std::uint32_t i = previousEnd; i < nextBegin; ++i) {
      if (source_[i] == '\n') {
        ++newlines;
      }
    }
    return newlines > 0? newlines - 1: 0;
  }

  [[nodiscard]] bool hasNewline(std::string_view text) const {
    return text.find('\n') != std::string_view::npos;
  }

  [[nodiscard]] bool needsSpace(
    const Token &previous,
    const Token &current
  ) const {
    const std::string_view p = previous.text;
    const std::string_view c = current.text;

    if (p.empty()) {
      return false;
    }

    if ((current.flags & TokenFlagOperatorName) != 0) {
      if ((previous.flags & TokenFlagDeclaratorOp) != 0) {
        return false;
      }
      if (p == "operator") {
        return isWordKind(current.kind);
      }
      if (p == "new" || p == "delete" || p == "\"\"") {
        return false;
      }
      if (p == "::" || p == "." || p == "->" || p == "->*") {
        return false;
      }
      return true;
    }
    if ((previous.flags & TokenFlagOperatorName) != 0) {
      if (c == "(" || c == "[" || c == ")" || c == "]") {
        return false;
      }
      if (c == "new" || c == "delete") {
        return true;
      }
      return false;
    }

    if (p == "template" && c == "<") {
      return true;
    }
    if ((current.flags & TokenFlagTemplateAngle) != 0) {
      return false;
    }
    if ((previous.flags & TokenFlagTemplateAngle) != 0) {
      if (p == "<") {
        return false;
      }
    }

    if (c == "(") {
      if ((current.flags & TokenFlagDeclaratorParen) != 0) {
        if ((previous.flags & TokenFlagDeclaratorOp) != 0) {
          return false;
        }
        if (
          p == "("
          || p == "["
          || p == "{"
          || p == "::"
          || p == "."
          || p == "->"
          || p == "->*"
        ) {
          return false;
        }
        return true;
      }
      if (
        isControlKeyword(p) || p == "return" || p == "co_return" || p == "throw"
      ) {
        return true;
      }
      return false;
    }
    if (c == "]]" || c == "[]") {
      return false;
    }
    if (p == "[[") {
      return false;
    }
    if (p == "]]") {
      return isWordKind(current.kind);
    }
    if (p == "[]") {
      return false;
    }
    if (c == "[") {
      if (
        isWordKind(
          previous.kind
        ) || p == ")" || p == "]" || p == ">" || p == "(" || p == "["
        || p == "{"
      ) {
        return false;
      }
      return true;
    }
    if (c == "{") {
      if (
        p == "return"
        || p == "co_return"
        || p == "throw"
        || p == ")"
        || p == "]"
      ) {
        return true;
      }
      if (isWordKind(previous.kind) || p == ">" || p == "::") {
        return false;
      }
      return true;
    }
    if (c == ")" || c == "]" || c == "}" || c == "," || c == ";") {
      return false;
    }
    if (c == ":") {
      if (
        (
          current.flags & (
            TokenFlagRangeColon | TokenFlagBitfieldColon | TokenFlagSpacedColon
          )
        ) != 0
      ) {
        return true;
      }
      return false;
    }
    if (p == ":") {
      if (
        (
          previous.flags & (
            TokenFlagRangeColon
            | TokenFlagBitfieldColon
            | TokenFlagSpacedColon
            | TokenFlagInitColon
            | TokenFlagTernaryColon
          )
        ) != 0
      ) {
        return true;
      }
      return false;
    }
    if (c == "...") {
      return false;
    }
    if (p == "...") {
      return isWordKind(current.kind);
    }
    if (c == "?" || p == "?") {
      return p == "?";
    }
    if (c == "->" &&(current.flags & TokenFlagTrailingArrow) != 0) {
      return true;
    }
    if (p == "->" &&(previous.flags & TokenFlagTrailingArrow) != 0) {
      return true;
    }
    if (c == "." && p == ",") {
      return true;
    }
    if (
      c == "::"
      || c == "."
      || c == "->"
      || c == "->*"
      || p == "::"
      || p == "."
      || p == "->"
      || p == "->*"
    ) {
      return false;
    }
    if (c == "++" || c == "--") {
      if ((current.flags & TokenFlagUnaryPrefix) == 0) {
        return false;
      }
      return !(p == "(" || p == "[" || p == "{" || p == "::" || p == ".");
    }
    if (p == "++" || p == "--") {
      return false;
    }
    if (c == "!" || c == "~") {
      if (
        p == "("
        || p == "["
        || p == "{"
        || p == ","
        || p == ";"
        || p == "::"
        || p == "."
      ) {
        return false;
      }
      return true;
    }
    if (p == "!" || p == "~") {
      return false;
    }
    if ((current.flags & TokenFlagUnaryPrefix) != 0) {
      return !(p == "(" || p == "[" || p == "{" || p == "::" || p == ".");
    }
    if ((previous.flags & TokenFlagUnaryPrefix) != 0) {
      return false;
    }
    if ((current.flags & TokenFlagDeclaratorOp) != 0) {
      if ((previous.flags & TokenFlagDeclaratorOp) != 0) {
        return false;
      }
      if (
        p == "("
        || p == "["
        || p == "{"
        || p == "::"
        || p == "."
        || p == "->"
        || p == "->*"
      ) {
        return false;
      }
      return true;
    }
    if ((previous.flags & TokenFlagDeclaratorOp) != 0) {
      return false;
    }
    if (p == "(" || p == "[" || p == "{") {
      return false;
    }
    if (p == "," || p == ";") {
      return true;
    }
    if (isSpacedOperator(p) || isSpacedOperator(c)) {
      return true;
    }
    return true;
  }

  [[nodiscard]] std::string renderTokens(std::span<const Token> tokens) const {
    if (tokens.empty()) {
      return {};
    }
    std::string result;
    const Token *previous = nullptr;
    for (const auto &token : tokens) {
      if (
        token.isComment() || token.isPreprocessor() || hasNewline(token.text)
      ) {
        return {};
      }
      if (previous != nullptr && needsSpace(*previous, token)) {
        result.push_back(' ');
      }
      result.append(token.text);
      previous = &token;
    }
    return result;
  }

  [[nodiscard]] std::string renderInline(TSNode node) const {
    if (isNull(node)) {
      return {};
    }
    return renderTokens(tokens_.tokensIn(node));
  }

  [[nodiscard]] std::string renderRange(
    std::uint32_t begin,
    std::uint32_t end
  ) const {
    std::vector<Token> selected;
    for (const auto &token : tokens_.all()) {
      if (token.begin >= begin && token.end <= end) {
        selected.push_back(token);
      }
    }
    return renderTokens(selected);
  }

  void writeInlineOrRaw(TSNode node) {
    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && !hasNewline(inlineText)) {
      out_.write(inlineText);
      return;
    }
    const std::string_view raw = textOf(node);
    if (!raw.empty()) {
      out_.startLine();
      out_.writeRaw(raw);
    }
  }

  [[nodiscard]] static std::string_view trimView(std::string_view text) {
    while (
      !text.empty() && std::isspace(static_cast<unsigned char>(text.front()))
    ) {
      text.remove_prefix(1);
    }
    while (
      !text.empty() && std::isspace(static_cast<unsigned char>(text.back()))
    ) {
      text.remove_suffix(1);
    }
    return text;
  }

  [[nodiscard]] static std::string_view typeBaseName(std::string_view text) {
    text = trimView(text);
    while (!text.empty()) {
      const auto end = text.find_first_of(" \t");
      if (end == std::string_view::npos) {
        break;
      }
      const auto word = text.substr(0, end);
      if (
        word != "const"
        && word != "volatile"
        && word != "mutable"
        && word != "struct"
        && word != "class"
        && word != "typename"
      ) {
        break;
      }
      text = trimView(text.substr(end));
    }
    while (!text.empty()) {
      if (text.ends_with(" const")) {
        text = trimView(text.substr(0, text.size() - 6));
      } else if (text.ends_with(" volatile")) {
        text = trimView(text.substr(0, text.size() - 9));
      } else if (text.ends_with(" mutable")) {
        text = trimView(text.substr(0, text.size() - 8));
      } else {
        break;
      }
    }
    if (const auto angle = text.find('<'); angle != std::string_view::npos) {
      text = text.substr(0, angle);
    }
    if (const auto colon = text.rfind("::"); colon != std::string_view::npos) {
      text = text.substr(colon + 2);
    }
    return trimView(text);
  }

  [[nodiscard]] bool isStreamTypeText(std::string_view text) const {
    const auto base = typeBaseName(text);
    if (isStreamTypeName(base)) {
      return true;
    }
    return streamAliases_.contains(std::string(base));
  }

  [[nodiscard]] static bool isAutoTypeText(std::string_view text) {
    const auto base = typeBaseName(text);
    return base == "auto" || base.starts_with("decltype(auto)");
  }

  [[nodiscard]] bool isStreamTypeNode(TSNode node) const {
    if (isNull(node)) {
      return false;
    }
    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && isStreamTypeText(inlineText)) {
      return true;
    }
    return isStreamTypeText(textOf(node));
  }

  [[nodiscard]] bool isAutoTypeNode(TSNode node) const {
    if (isNull(node)) {
      return false;
    }
    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && isAutoTypeText(inlineText)) {
      return true;
    }
    return isAutoTypeText(textOf(node));
  }

  [[nodiscard]] std::string_view declaratorName(TSNode declarator) const {
    if (isNull(declarator)) {
      return {};
    }
    const std::string_view type = typeOf(declarator);
    if (
      type == "identifier"
      || type == "field_identifier"
      || type == "type_identifier"
    ) {
      return textOf(declarator);
    }
    if (type == "init_declarator") {
      return declaratorName(field(declarator, "declarator", 10));
    }
    if (
      type == "reference_declarator"
      || type == "pointer_declarator"
      || type == "array_declarator"
      || type == "parenthesized_declarator"
    ) {
      for (const auto &child : namedChildren(declarator)) {
        const auto name = declaratorName(child);
        if (!name.empty()) {
          return name;
        }
      }
    }
    return {};
  }

  void collectDeclarators(TSNode node, std::vector<TSNode> &declarators) const {
    for (const auto &child : allChildren(node)) {
      const std::string_view type = typeOf(child);
      if (
        type == "init_declarator"
        || type == "identifier"
        || type == "field_identifier"
        || type == "reference_declarator"
        || type == "pointer_declarator"
        || type == "array_declarator"
        || type == "parenthesized_declarator"
      ) {
        declarators.push_back(child);
      }
    }
  }

  [[nodiscard]] TSNode declaratorScope(TSNode node) const {
    if (typeOf(node) == "for_range_loop") {
      return node;
    }
    const bool parameter = typeOf(node) == "parameter_declaration";
    TSNode current = ts_node_parent(node);
    while (!isNull(current)) {
      const std::string_view type = typeOf(current);
      if (parameter) {
        if (
          type == "function_definition"
          || type == "lambda_expression"
          || type == "catch_clause"
        ) {
          return current;
        }
      } else if (
        type == "compound_statement"
        || type == "field_declaration_list"
        || type == "for_statement"
        || type == "if_statement"
        || type == "while_statement"
        || type == "switch_statement"
        || type == "translation_unit"
      ) {
        return current;
      }
      current = ts_node_parent(current);
    }
    return parameter? TSNode{}: root_;
  }

  void addSymbol(TSNode scope, std::string_view name, bool stream) {
    if (isNull(scope) || name.empty()) {
      return;
    }
    symbols_.push_back(
      Symbol{
        .name = std::string(name),
        .begin = ts_node_start_byte(scope),
        .end = ts_node_end_byte(scope),
        .stream = stream,
      }
    );
  }

  void collectStreamAliases() {
    collectStreamAliasesIn(root_);
  }

  void collectStreamAliasesIn(TSNode node) {
    if (isNull(node)) {
      return;
    }
    const std::string_view type = typeOf(node);
    if (type == "alias_declaration") {
      const auto name = field(node, "name", 4);
      const auto underlying = field(node, "type", 4);
      if (
        !isNull(name) && !isNull(underlying) && isStreamTypeNode(underlying)
      ) {
        streamAliases_.insert(std::string(textOf(name)));
      }
    } else if (type == "type_definition") {
      const auto underlying = field(node, "type", 4);
      const auto declarator = field(node, "declarator", 10);
      const bool hasUnderlying = !isNull(underlying);
      const bool hasDeclarator = !isNull(declarator);
      if (hasUnderlying && hasDeclarator && isStreamTypeNode(underlying)) {
        const auto name = declaratorName(declarator);
        if (!name.empty()) {
          streamAliases_.insert(std::string(name));
        }
      }
    }
    for (const auto &child : allChildren(node)) {
      collectStreamAliasesIn(child);
    }
  }

  void collectSymbols(bool autoOnly) {
    collectSymbolsIn(root_, autoOnly);
  }

  void collectSymbolsIn(TSNode node, bool autoOnly) {
    if (isNull(node)) {
      return;
    }
    const std::string_view type = typeOf(node);
    if (type == "declaration" || type == "field_declaration") {
      const auto typeNode = field(node, "type", 4);
      const bool autoType = !isNull(typeNode) && isAutoTypeNode(typeNode);
      if (autoType == autoOnly) {
        const bool streamType = !autoType && isStreamTypeNode(typeNode);
        std::vector<TSNode> declarators;
        collectDeclarators(node, declarators);
        for (const auto &declarator : declarators) {
          const auto name = declaratorName(declarator);
          if (name.empty()) {
            continue;
          }
          bool stream = streamType;
          if (autoType && typeOf(declarator) == "init_declarator") {
            const auto value = field(declarator, "value", 5);
            stream = !isNull(value) && isKnownStreamExpression(value);
          }
          addSymbol(declaratorScope(node), name, stream);
        }
      }
    } else if (type == "parameter_declaration" && !autoOnly) {
      const auto typeNode = field(node, "type", 4);
      const auto declarator = field(node, "declarator", 10);
      if (!isNull(typeNode) && !isNull(declarator)) {
        const auto name = declaratorName(declarator);
        if (!name.empty()) {
          addSymbol(declaratorScope(node), name, isStreamTypeNode(typeNode));
        }
      }
    } else if (type == "for_range_loop" && !autoOnly) {
      const auto typeNode = field(node, "type", 4);
      const auto declarator = field(node, "declarator", 10);
      if (!isNull(typeNode) && !isNull(declarator)) {
        const auto name = declaratorName(declarator);
        if (!name.empty()) {
          addSymbol(node, name, isStreamTypeNode(typeNode));
        }
      }
    }
    for (const auto &child : allChildren(node)) {
      collectSymbolsIn(child, autoOnly);
    }
  }

  [[nodiscard]] std::string_view expressionName(TSNode node) const {
    if (isNull(node)) {
      return {};
    }
    const std::string_view type = typeOf(node);
    if (
      type == "identifier"
      || type == "field_identifier"
      || type == "type_identifier"
    ) {
      return textOf(node);
    }
    if (type == "qualified_identifier") {
      return expressionName(field(node, "name", 4));
    }
    if (type == "field_expression") {
      return expressionName(field(node, "field", 5));
    }
    if (type == "parenthesized_expression" || type == "pointer_expression") {
      const auto argument = field(node, "argument", 8);
      if (!isNull(argument)) {
        return expressionName(argument);
      }
      const auto children = namedChildren(node);
      if (!children.empty()) {
        return expressionName(children.front());
      }
    }
    return {};
  }

  [[nodiscard]] bool isKnownStreamName(TSNode node) const {
    const auto name = expressionName(node);
    if (name.empty()) {
      return false;
    }
    const std::uint32_t position = ts_node_start_byte(node);
    const Symbol *best = nullptr;
    for (const auto &symbol : symbols_) {
      if (symbol.name != name) {
        continue;
      }
      if (position < symbol.begin || position >= symbol.end) {
        continue;
      }
      if (
        best == nullptr || symbol.end - symbol.begin < best->end - best->begin
      ) {
        best = &symbol;
      }
    }
    return best != nullptr && best->stream;
  }

  [[nodiscard]] bool isKnownStreamObjectNode(TSNode node) const {
    if (isNull(node)) {
      return false;
    }
    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && isStreamObjectText(inlineText)) {
      return true;
    }
    return isStreamObjectText(textOf(node));
  }

  [[nodiscard]] bool isKnownStreamExpression(TSNode node) const {
    if (isNull(node)) {
      return false;
    }
    if (isKnownStreamObjectNode(node) || isKnownStreamName(node)) {
      return true;
    }
    const std::string_view type = typeOf(node);
    if (type == "parenthesized_expression") {
      const auto children = namedChildren(node);
      return !children.empty() && isKnownStreamExpression(children.front());
    }
    return false;
  }

  [[nodiscard]] bool isStringHint(TSNode node) const {
    if (isNull(node)) {
      return false;
    }
    if (isStringLiteralType(typeOf(node))) {
      return true;
    }
    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && isManipulatorText(inlineText)) {
      return true;
    }
    if (typeOf(node) == "call_expression") {
      const auto function = field(node, "function", 8);
      const std::string functionText = renderInline(function);
      return !functionText.empty() && isManipulatorText(functionText);
    }
    return false;
  }

  [[nodiscard]] bool sameNode(TSNode left, TSNode right) const {
    if (isNull(left) || isNull(right)) {
      return false;
    }
    const bool sameStart =
      ts_node_start_byte(left) == ts_node_start_byte(right);
    const bool sameEnd = ts_node_end_byte(left) == ts_node_end_byte(right);
    return sameStart && sameEnd && typeOf(left) == typeOf(right);
  }

  [[nodiscard]] bool isDiscardedResult(TSNode node) const {
    if (isNull(node)) {
      return false;
    }
    const TSNode parent = ts_node_parent(node);
    if (isNull(parent)) {
      return false;
    }
    const std::string_view type = typeOf(parent);
    if (type == "expression_statement") {
      for (const auto &child : namedChildren(parent)) {
        if (!isComment(child)) {
          return sameNode(child, node);
        }
      }
      return false;
    }
    if (type == "for_statement") {
      return sameNode(field(parent, "update", 6), node);
    }
    if (type == "parenthesized_expression") {
      return isDiscardedResult(parent);
    }
    return false;
  }

  [[nodiscard]] bool isDelimitedRhs(TSNode node) const {
    if (isNull(node)) {
      return false;
    }
    const std::string_view type = typeOf(node);
    if (
      type == "parenthesized_expression"
      || type == "initializer_list"
      || type == "compound_literal_expression"
      || type == "lambda_expression"
    ) {
      return true;
    }
    if (type == "call_expression") {
      return true;
    }
    if (type == "new_expression") {
      const auto placement = field(node, "placement", 9);
      const auto arguments = field(node, "arguments", 9);
      return !isNull(placement) || !isNull(arguments);
    }
    if (type == "requires_expression") {
      const auto parameters = field(node, "parameters", 10);
      const auto requirements = field(node, "requirements", 12);
      return !isNull(parameters) || !isNull(requirements);
    }
    return false;
  }

  void formatInitializer(TSNode value, int indent) {
    if (isDelimitedRhs(value)) {
      out_.write(" = ");
      formatExpression(value, indent);
      return;
    }
    out_.write(" =");
    out_.newline();
    out_.setIndent(indent + 1);
    formatExpression(value, indent + 1);
  }

  void collectAssignmentChain(
    TSNode node,
    std::vector<TSNode> &operands,
    std::vector<std::string_view> &operators
  ) const {
    if (typeOf(node) == "assignment_expression") {
      const auto left = field(node, "left", 4);
      const auto right = field(node, "right", 5);
      const std::string_view op = binaryOperator(node);
      if (!isNull(left) && !isNull(right) && isAssignmentOperator(op)) {
        collectAssignmentChain(left, operands, operators);
        operators.push_back(op);
        collectAssignmentChain(right, operands, operators);
        return;
      }
    }
    operands.push_back(node);
  }

  void formatAssignmentChain(TSNode node, int indent) {
    std::vector<TSNode> operands;
    std::vector<std::string_view> operators;
    collectAssignmentChain(node, operands, operators);
    if (operands.size() < 2) {
      writeInlineOrRaw(node);
      return;
    }

    const TSNode value = operands.back();
    const bool delimited = isDelimitedRhs(value);
    for (std::size_t i = 0; i + 2 < operands.size(); ++i) {
      out_.setIndent(indent);
      formatBrokenExpression(operands[i], indent);
      out_.space();
      out_.write(operators[i]);
      out_.newline();
    }

    const std::size_t last = operands.size() - 2;
    out_.setIndent(indent);
    formatBrokenExpression(operands[last], indent);
    out_.space();
    out_.write(operators[last]);
    if (delimited) {
      out_.space();
      formatBrokenExpression(value, indent);
    } else {
      out_.newline();
      out_.setIndent(indent + 1);
      formatBrokenExpression(value, indent + 1);
    }
  }

  [[nodiscard]] BinaryStyle classifyBinaryStyle(
    TSNode node,
    std::string_view op,
    const std::vector<TSNode> &operands
  ) const {
    if (!isStreamOperator(op)) {
      return BinaryStyle::Ordinary;
    }
    if (isDiscardedResult(node)) {
      return BinaryStyle::Stream;
    }
    if (!operands.empty()) {
      const TSNode &first = operands.front();
      if (isKnownStreamObjectNode(first) || isKnownStreamName(first)) {
        return BinaryStyle::Stream;
      }
    }
    for (std::size_t i = 1; i < operands.size(); ++i) {
      if (isStringHint(operands[i])) {
        return BinaryStyle::Stream;
      }
    }
    return BinaryStyle::Ordinary;
  }

  void formatBinaryChain(
    const std::vector<TSNode> &operands,
    const std::vector<std::string_view> &operators,
    int indent,
    BinaryStyle style
  ) {
    const int continuationIndent =
      style == BinaryStyle::Stream? indent + 1: indent;
    formatBrokenExpression(operands.front(), indent);
    for (std::size_t i = 1; i < operands.size(); ++i) {
      out_.newline();
      out_.setIndent(continuationIndent);
      out_.write(operators[i - 1]);
      out_.space();
      formatBrokenExpression(operands[i], continuationIndent);
    }
  }

  void formatUnits(
    const std::vector<TSNode> &children,
    int indent,
    bool topLevel
  ) {
    std::vector<Unit> units;
    Unit current;

    auto flush = [&]() {
      if (
        !current.leading.empty() || !isNull(current.node)
        || !current.trailing.empty()
      ) {
        units.push_back(std::move(current));
      }
      current = Unit{};
    };

    for (const auto &child : children) {
      if (isNull(child)) {
        continue;
      }
      const std::string_view childType = typeOf(child);
      if (childType == "{" || childType == "}") {
        continue;
      }
      if ((topLevel && childType == ";") || childType == ":") {
        continue;
      }
      if (ts_node_start_byte(child) == ts_node_end_byte(child)) {
        continue;
      }

      if (isComment(child)) {
        if (!isNull(current.node) && sameLine(current.node, child)) {
          current.trailing.push_back(child);
        } else {
          if (!isNull(current.node)) {
            flush();
          }
          current.leading.push_back(child);
        }
        continue;
      }

      if (!isNull(current.node)) {
        flush();
      }
      current.node = child;
    }
    flush();

    DeclKind previousKind = DeclKind::None;
    std::uint32_t previousEnd = 0;
    bool previousLabelHadContent = false;
    bool afterLabel = false;

    for (std::size_t i = 0; i < units.size(); ++i) {
      const auto &unit = units[i];
      const DeclKind kind =
        !isNull(unit.node)? declKind(unit.node): DeclKind::Comment;
      const bool isLabel = kind == DeclKind::Label;
      const std::uint32_t unitStart =
        !unit.leading.empty()?
          ts_node_start_byte(unit.leading.front()):
          (!isNull(unit.node)? ts_node_start_byte(unit.node): previousEnd);

      if (i > 0) {
        std::size_t desired = 0;
        if (topLevel) {
          desired = separation(previousKind, kind);
        } else {
          desired = std::min<std::size_t>(
            1,
            blankLinesBetween(previousEnd, unitStart)
          );
          if (isLabel) {
            if (previousKind == DeclKind::Label && !previousLabelHadContent) {
              desired = 0;
            } else {
              desired = std::max<std::size_t>(desired, 1);
            }
          } else if (afterLabel) {
            desired = 0;
          }
        }
        out_.blankLines(desired);
      }

      for (const auto &comment : unit.leading) {
        out_.setIndent(indent);
        formatComment(comment, indent, false);
      }

      if (!isNull(unit.node)) {
        formatStatement(unit.node, indent);
        if (!unit.trailing.empty()) {
          if (!out_.atLineStart()) {
            out_.space();
          }
          for (const auto &comment : unit.trailing) {
            formatComment(comment, indent, true);
          }
        }
      }

      out_.ensureNewline();
      if (isLabel) {
        previousLabelHadContent = labelHasContent(unit.node);
        afterLabel =
          !previousLabelHadContent || labelContentIsExternal(unit.node);
      } else {
        previousLabelHadContent = false;
        afterLabel = false;
      }
      previousKind = kind;
      if (!unit.trailing.empty()) {
        previousEnd = ts_node_end_byte(unit.trailing.back());
      } else if (!isNull(unit.node)) {
        previousEnd = ts_node_end_byte(unit.node);
      } else if (!unit.leading.empty()) {
        previousEnd = ts_node_end_byte(unit.leading.back());
      }
    }
  }

  [[nodiscard]] DeclKind declKind(TSNode node) const {
    const std::string_view type = typeOf(node);
    if (type == "comment") {
      return DeclKind::Comment;
    }
    if (type.starts_with("preproc")) {
      return
        type == "preproc_include"? DeclKind::Include: DeclKind::Preprocessor;
    }
    if (type == "namespace_definition") {
      return DeclKind::Namespace;
    }
    if (type == "class_specifier") {
      return DeclKind::Class;
    }
    if (type == "struct_specifier") {
      return DeclKind::Struct;
    }
    if (type == "enum_specifier") {
      return DeclKind::Enum;
    }
    if (type == "function_definition") {
      return DeclKind::Function;
    }
    if (type == "field_declaration") {
      return DeclKind::Field;
    }
    if (
      type == "access_specifier"
      || type == "case_statement"
      || type == "labeled_statement"
    ) {
      return DeclKind::Label;
    }
    if (
      type == "using_declaration"
      || type == "alias_declaration"
      || type == "type_definition"
    ) {
      return DeclKind::Using;
    }
    if (type == "declaration") {
      if (childOfType(node, "class_specifier")) {
        return DeclKind::Class;
      }
      if (childOfType(node, "struct_specifier")) {
        return DeclKind::Struct;
      }
      if (childOfType(node, "enum_specifier")) {
        return DeclKind::Enum;
      }
      if (descendantOfType(node, "function_declarator")) {
        return DeclKind::FunctionDecl;
      }
      return DeclKind::Variable;
    }
    return DeclKind::Other;
  }

  [[nodiscard]] std::size_t separation(
    DeclKind previous,
    DeclKind current
  ) const {
    if (previous == DeclKind::None) {
      return 0;
    }
    if (previous == DeclKind::Include && current == DeclKind::Include) {
      return 0;
    }
    if (previous == DeclKind::Include || current == DeclKind::Include) {
      return 1;
    }
    const bool previousRecord =
      previous == DeclKind::Class || previous == DeclKind::Struct;
    const bool currentRecord =
      current == DeclKind::Class || current == DeclKind::Struct;
    if (previousRecord && currentRecord) {
      return options_.groupSeparation + options_.structSeparation;
    }
    if (previous == current) {
      switch (current) {
        case DeclKind::Include:
        case DeclKind::Preprocessor:
        case DeclKind::Variable:
        case DeclKind::Field:
        case DeclKind::Using:
        case DeclKind::Label:
        case DeclKind::Other:
        return 0;

        default:
        return 1;
      }
    }
    return options_.groupSeparation;
  }

  [[nodiscard]] bool labelHasContent(TSNode node) const {
    const std::string_view type = typeOf(node);
    if (type == "access_specifier") {
      return false;
    }
    if (type != "case_statement" && type != "labeled_statement") {
      return false;
    }
    bool afterColon = false;
    for (const auto &child : allChildren(node)) {
      const std::string_view childType = typeOf(child);
      if (!afterColon) {
        if (childType == ":") {
          afterColon = true;
        }
        continue;
      }
      if (childType != "{" && childType != "}") {
        return true;
      }
    }
    return false;
  }

  [[nodiscard]] bool labelContentIsExternal(TSNode node) const {
    return typeOf(node) == "access_specifier";
  }

  TSNode conditionValue(TSNode node) const {
    const auto clause = field(node, "condition", 9);
    if (!isNull(clause) && typeOf(clause) == "condition_clause") {
      const auto value = field(clause, "value", 5);
      if (!isNull(value)) {
        return value;
      }
    }
    if (!isNull(clause) && typeOf(clause) == "parenthesized_expression") {
      const auto children = namedChildren(clause);
      if (!children.empty()) {
        return children.front();
      }
    }
    return clause;
  }

  void formatStatement(TSNode node, int indent) {
    if (isNull(node)) {
      return;
    }
    const std::string_view type = typeOf(node);

    if (isComment(node)) {
      out_.setIndent(indent);
      formatComment(node, indent, false);
      return;
    }
    if (isPreprocessor(node)) {
      formatPreprocessor(node);
      return;
    }

    if (type == "function_definition") {
      formatFunction(node, indent);
      return;
    }
    if (type == "concept_definition") {
      formatConceptDefinition(node, indent);
      return;
    }
    if (type == "declaration" || type == "field_declaration") {
      formatDeclaration(node, indent);
      return;
    }
    if (type == "static_assert_declaration") {
      formatStaticAssert(node, indent);
      return;
    }
    if (type == "type_definition") {
      auto makePrefix = [&](TSNode specifier) {
        std::string prefix = renderRange(
          ts_node_start_byte(node),
          ts_node_start_byte(specifier)
        );
        if (!prefix.empty() && prefix.back() != ' ') {
          prefix.push_back(' ');
        }
        return prefix;
      };
      if (const auto specifier = childOfType(node, "class_specifier")) {
        formatClass(*specifier, indent, makePrefix(*specifier));
        writeDeclarationSuffix(node, *specifier);
        return;
      }
      if (const auto specifier = childOfType(node, "struct_specifier")) {
        formatClass(*specifier, indent, makePrefix(*specifier));
        writeDeclarationSuffix(node, *specifier);
        return;
      }
      if (const auto specifier = childOfType(node, "enum_specifier")) {
        formatEnum(*specifier, indent, makePrefix(*specifier));
        writeDeclarationSuffix(node, *specifier);
        return;
      }
      formatDeclaration(node, indent);
      return;
    }
    if (type == "namespace_definition") {
      formatNamespace(node, indent);
      return;
    }
    if (type == "linkage_specification") {
      formatLinkageSpecification(node, indent);
      return;
    }
    if (type == "class_specifier" || type == "struct_specifier") {
      formatClass(node, indent);
      out_.write(";");
      return;
    }
    if (type == "enum_specifier") {
      formatEnum(node, indent);
      out_.write(";");
      return;
    }
    if (type == "template_declaration") {
      formatTemplate(node, indent);
      return;
    }
    if (type == "access_specifier") {
      formatAccess(node, indent);
      return;
    }
    if (type == "if_statement") {
      formatIf(node, indent);
      return;
    }
    if (type == "for_statement" || type == "for_range_loop") {
      formatFor(node, indent);
      return;
    }
    if (type == "while_statement") {
      formatWhile(node, indent);
      return;
    }
    if (type == "do_statement") {
      formatDo(node, indent);
      return;
    }
    if (type == "switch_statement") {
      formatSwitch(node, indent);
      return;
    }
    if (type == "try_statement") {
      formatTry(node, indent);
      return;
    }
    if (type == "case_statement") {
      formatCase(node, indent);
      return;
    }
    if (type == "labeled_statement") {
      formatLabel(node, indent);
      return;
    }
    if (type == "compound_statement") {
      formatBracedBlock(node, indent, false);
      return;
    }
    if (
      type == "return_statement"
      || type == "co_return_statement"
      || type == "throw_statement"
    ) {
      formatReturn(node, indent);
      return;
    }
    if (type == "expression_statement") {
      formatExpressionStatement(node, indent);
      return;
    }

    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && fits(inlineText)) {
      out_.setIndent(indent);
      out_.write(inlineText);
      return;
    }

    out_.setIndent(indent);
    writeInlineOrRaw(node);
  }

  void formatExpression(TSNode node, int indent) {
    if (isNull(node)) {
      return;
    }
    if (isComment(node)) {
      formatComment(node, indent, false);
      return;
    }
    if (isPreprocessor(node)) {
      formatPreprocessor(node);
      return;
    }

    const std::string_view type = typeOf(node);
    if (
      type == "string_literal"
      || type == "raw_string_literal"
      || type == "char_literal"
      || type == "concatenated_string"
    ) {
      out_.startLine();
      out_.writeRaw(textOf(node));
      return;
    }
    if (type == "lambda_expression") {
      formatLambda(node, indent);
      return;
    }

    if (!descendantOfType(node, "lambda_expression")) {
      const std::string inlineText = renderInline(node);
      if (!inlineText.empty() && fits(inlineText)) {
        out_.write(inlineText);
        return;
      }
    }

    if (type == "conditional_expression") {
      formatTernary(node, indent);
      return;
    }
    if (type == "binary_expression" || type == "assignment_expression") {
      formatBinary(node, indent);
      return;
    }
    if (type == "call_expression") {
      formatCall(node, indent);
      return;
    }
    if (
      type == "parenthesized_expression"
      || type == "argument_list"
      || type == "parameter_list"
      || type == "initializer_list"
      || type == "template_argument_list"
      || type == "template_parameter_list"
    ) {
      formatDelimited(node, indent);
      return;
    }
    if (type == "compound_literal_expression") {
      formatCompoundLiteral(node, indent);
      return;
    }
    if (type == "field_initializer") {
      const auto children = namedChildren(node);
      if (!children.empty()) {
        formatExpression(children.front(), indent);
        for (std::size_t i = 1; i < children.size(); ++i) {
          formatExpression(children[i], indent);
        }
        return;
      }
    }
    if (type == "new_expression") {
      formatNewExpression(node, indent);
      return;
    }
    if (type == "requires_expression") {
      formatRequiresExpression(node, indent);
      return;
    }
    if (type == "subscript_expression") {
      const auto argument = field(node, "argument", 8);
      const auto index = field(node, "index", 5);
      if (!isNull(argument) && !isNull(index)) {
        formatExpression(argument, indent);
        out_.write("[");
        formatExpression(index, indent + 1);
        out_.write("]");
        return;
      }
    }

    const std::string_view raw = textOf(node);
    if (!raw.empty()) {
      out_.startLine();
      out_.writeRaw(raw);
    }
  }

  void formatExpressionStatement(TSNode node, int indent) {
    out_.setIndent(indent);
    if (!descendantOfType(node, "lambda_expression")) {
      const std::string inlineText = renderInline(node);
      if (!inlineText.empty() && fits(inlineText)) {
        out_.write(inlineText);
        return;
      }
    }
    const auto children = namedChildren(node);
    if (children.empty()) {
      writeInlineOrRaw(node);
      return;
    }
    formatExpression(children.front(), indent);
    out_.write(";");
  }

  void formatReturn(TSNode node, int indent) {
    out_.setIndent(indent);
    if (!descendantOfType(node, "lambda_expression")) {
      const std::string inlineText = renderInline(node);
      if (!inlineText.empty() && fits(inlineText)) {
        out_.write(inlineText);
        return;
      }
    }

    const std::string_view type = typeOf(node);
    if (type == "throw_statement") {
      out_.write("throw");
    } else if (type == "co_return_statement") {
      out_.write("co_return");
    } else {
      out_.write("return");
    }

    const auto children = namedChildren(node);
    if (!children.empty()) {
      out_.newline();
      out_.setIndent(indent + 1);
      formatExpression(children.front(), indent + 1);
      out_.write(";");
    } else {
      out_.write(";");
    }
  }

  [[nodiscard]] std::optional<
    TSNode
  > descendantOfTypeBefore(
    TSNode node,
    std::string_view wanted,
    std::uint32_t end
  ) const {
    if (isNull(node) || ts_node_start_byte(node) >= end) {
      return std::nullopt;
    }
    if (typeOf(node) == wanted && ts_node_end_byte(node) <= end) {
      return node;
    }
    for (const auto &child : allChildren(node)) {
      if (const auto found = descendantOfTypeBefore(child, wanted, end)) {
        return found;
      }
    }
    return std::nullopt;
  }

  void writePrefix(
    TSNode node,
    std::uint32_t end,
    int indent,
    std::size_t extra = 0
  ) {
    const std::string text = renderRange(ts_node_start_byte(node), end);
    if (fits(text, extra)) {
      out_.write(text);
      return;
    }
    const auto list = descendantOfTypeBefore(
      node,
      "template_argument_list",
      end
    );
    if (!list) {
      out_.write(text);
      return;
    }
    out_.write(renderRange(ts_node_start_byte(node), ts_node_start_byte(*list)));
    formatDelimited(*list, indent, true);
    out_.write(renderRange(ts_node_end_byte(*list), end));
  }

  void formatAttribute(TSNode attribute, int indent) {
    const std::string inlineText = renderInline(attribute);
    if (!inlineText.empty() && fits(inlineText)) {
      out_.write(inlineText);
      return;
    }
    const auto arguments = descendantOfType(attribute, "argument_list");
    if (!arguments) {
      writeInlineOrRaw(attribute);
      return;
    }
    out_.write(
      renderRange(ts_node_start_byte(attribute), ts_node_start_byte(*arguments))
    );
    formatDelimited(*arguments, indent, true);
  }

  void formatAttributeDeclaration(TSNode attribute, int indent) {
    const std::string inlineText = renderInline(attribute);
    if (!inlineText.empty() && fits(inlineText)) {
      out_.write(inlineText);
      return;
    }
    const auto all = tokens_.tokensIn(attribute);
    std::string_view open = "[[";
    std::string_view close = "]]";
    if (!all.empty()) {
      open = all.front().text;
      close = all.back().text;
    }
    const auto attributes = namedChildren(attribute);
    if (attributes.empty()) {
      writeInlineOrRaw(attribute);
      return;
    }
    out_.write(open);
    out_.newline();
    for (std::size_t i = 0; i < attributes.size(); ++i) {
      out_.setIndent(indent + 1);
      formatAttribute(attributes[i], indent + 1);
      if (i + 1 < attributes.size()) {
        out_.write(",");
      }
      out_.newline();
    }
    out_.setIndent(indent);
    out_.write(close);
  }

  void formatDeclarationWithAttributes(
    TSNode node,
    int indent,
    TSNode attribute
  ) {
    out_.setIndent(indent);
    formatAttributeDeclaration(attribute, indent);
    out_.newline();
    const std::string rest = renderRange(
      ts_node_end_byte(attribute),
      ts_node_end_byte(node)
    );
    out_.setIndent(indent);
    out_.write(rest);
  }

  void formatConceptDefinition(TSNode node, int indent) {
    out_.setIndent(indent);
    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && fits(inlineText)) {
      out_.write(inlineText);
      return;
    }
    const auto value = descendantOfType(node, "requires_expression");
    if (!value) {
      writeInlineOrRaw(node);
      return;
    }
    const std::string prefix = renderRange(
      ts_node_start_byte(node),
      ts_node_start_byte(*value)
    );
    out_.write(prefix);
    if (!prefix.empty() && prefix.back() != ' ') {
      out_.space();
    }
    formatExpression(*value, indent);
    const std::string suffix = renderRange(
      ts_node_end_byte(*value),
      ts_node_end_byte(node)
    );
    if (!suffix.empty()) {
      out_.write(suffix);
    }
  }

  void formatStaticAssert(TSNode node, int indent) {
    out_.setIndent(indent);
    const std::string inlineText = renderInline(node);
    if (!inlineText.empty() && fits(inlineText)) {
      out_.write(inlineText);
      return;
    }
    const auto condition = field(node, "condition", 9);
    const auto message = field(node, "message", 7);
    out_.write("static_assert(");
    out_.newline();
    out_.setIndent(indent + 1);
    formatExpression(condition, indent + 1);
    if (!isNull(message)) {
      out_.write(",");
      out_.newline();
      out_.setIndent(indent + 1);
      formatExpression(message, indent + 1);
    }
    out_.newline();
    out_.setIndent(indent);
    out_.write(");");
  }

  void formatDeclaration(TSNode node, int indent) {
    auto makePrefix = [&](TSNode specifier) {
      std::string prefix = renderRange(
        ts_node_start_byte(node),
        ts_node_start_byte(specifier)
      );
      if (!prefix.empty() && prefix.back() != ' ') {
        prefix.push_back(' ');
      }
      return prefix;
    };
    if (const auto specifier = childOfType(node, "class_specifier")) {
      formatClass(*specifier, indent, makePrefix(*specifier));
      writeDeclarationSuffix(node, *specifier);
      return;
    }
    if (const auto specifier = childOfType(node, "struct_specifier")) {
      formatClass(*specifier, indent, makePrefix(*specifier));
      writeDeclarationSuffix(node, *specifier);
      return;
    }
    if (const auto specifier = childOfType(node, "enum_specifier")) {
      formatEnum(*specifier, indent, makePrefix(*specifier));
      writeDeclarationSuffix(node, *specifier);
      return;
    }

    out_.setIndent(indent);
    if (!descendantOfType(node, "lambda_expression")) {
      const std::string inlineText = renderInline(node);
      if (!inlineText.empty() && fits(inlineText)) {
        out_.write(inlineText);
        return;
      }
    }

    if (const auto attribute = childOfType(node, "attribute_declaration")) {
      formatDeclarationWithAttributes(node, indent, *attribute);
      return;
    }

    if (formatDeclaratorList(node, indent)) {
      return;
    }

    if (const auto init = descendantOfType(node, "init_declarator")) {
      const auto value = field(*init, "value", 5);
      if (!isNull(value)) {
        const auto declaratorNode = field(*init, "declarator", 10);
        std::string prefix = renderRange(
          ts_node_start_byte(node),
          ts_node_start_byte(*init)
        );
        if (!prefix.empty()) {
          const std::string declaratorText = renderInline(declaratorNode);
          writePrefix(
            node,
            ts_node_start_byte(*init),
            indent,
            declaratorText.size() + 2
          );
          out_.space();
        }
        formatDeclaratorNode(declaratorNode, indent, true);
        formatInitializer(value, indent);
        const std::string suffix = renderRange(
          ts_node_end_byte(*init),
          ts_node_end_byte(node)
        );
        if (!suffix.empty()) {
          if (suffix.front() != ';') {
            out_.space();
          }
          out_.write(suffix);
        }
        return;
      }
    }

    if (const auto declarator = descendantOfType(node, "function_declarator")) {
      std::string prefix = renderRange(
        ts_node_start_byte(node),
        ts_node_start_byte(*declarator)
      );
      if (prefix.empty()) {
        prefix = renderInline(field(node, "type", 4));
      }
      if (!prefix.empty()) {
        const std::string declaratorText = renderInline(*declarator);
        writePrefix(
          node,
          ts_node_start_byte(*declarator),
          indent,
          declaratorText.size() + 1
        );
        out_.space();
      }
      formatFunctionDeclarator(*declarator, indent);
      const std::string suffix = renderRange(
        ts_node_end_byte(*declarator),
        ts_node_end_byte(node)
      );
      if (!suffix.empty()) {
        if (suffix.front() != ';') {
          out_.space();
        }
        out_.write(suffix);
      }
      return;
    }

    writeInlineOrRaw(node);
  }

  void formatDeclaratorNode(
    TSNode declarator,
    int indent,
    bool forceBreak = false
  ) {
    if (isNull(declarator)) {
      return;
    }
    if (typeOf(declarator) == "structured_binding_declarator") {
      formatDelimited(declarator, indent, forceBreak);
      return;
    }
    const std::string text = renderInline(declarator);
    if (!text.empty()) {
      out_.write(text);
    } else {
      writeInlineOrRaw(declarator);
    }
  }

  void formatDeclaratorItem(TSNode item, int indent) {
    if (isNull(item)) {
      return;
    }
    if (typeOf(item) == "init_declarator") {
      if (!descendantOfType(item, "lambda_expression")) {
        const std::string inlineText = renderInline(item);
        if (!inlineText.empty() && fits(inlineText)) {
          out_.write(inlineText);
          return;
        }
      }
      const auto declarator = field(item, "declarator", 10);
      const auto value = field(item, "value", 5);
      formatDeclaratorNode(declarator, indent);
      if (!isNull(value)) {
        formatInitializer(value, indent);
      }
      return;
    }
    formatDeclaratorNode(item, indent);
  }

  bool formatDeclaratorList(TSNode node, int indent, bool addSemicolon = true) {
    const auto first = field(node, "declarator", 10);
    if (isNull(first)) {
      return false;
    }

    const auto children = allChildren(node);
    std::vector<TSNode> items;
    bool inDeclarators = false;
    bool sawComma = false;
    for (const auto &child : children) {
      if (ts_node_start_byte(child) == ts_node_start_byte(first)) {
        inDeclarators = true;
      }
      if (!inDeclarators) {
        continue;
      }
      const std::string_view type = typeOf(child);
      if (type == ",") {
        sawComma = true;
        continue;
      }
      if (type == ";") {
        break;
      }
      if (type != "{" && type != "}") {
        items.push_back(child);
      }
    }

    if (!sawComma || items.size() < 2) {
      return false;
    }

    const std::string prefix = renderRange(
      ts_node_start_byte(node),
      ts_node_start_byte(first)
    );
    if (prefix.empty()) {
      return false;
    }

    out_.setIndent(indent);
    writePrefix(node, ts_node_start_byte(first), indent);
    out_.newline();

    for (std::size_t i = 0; i < items.size(); ++i) {
      out_.setIndent(indent + 1);
      formatDeclaratorItem(items[i], indent + 1);
      if (i + 1 < items.size()) {
        out_.write(",");
      } else if (addSemicolon) {
        out_.write(";");
      }
      out_.newline();
    }
    return true;
  }

  void writeDeclarationSuffix(TSNode declaration, TSNode specifier) {
    const std::string suffix = renderRange(
      ts_node_end_byte(specifier),
      ts_node_end_byte(declaration)
    );
    if (suffix.empty()) {
      out_.write(";");
      return;
    }
    if (suffix.front() != ';') {
      out_.space();
    }
    out_.write(suffix);
  }

  void formatFunction(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto typeNode = field(node, "type", 4);
    const auto declarator = field(node, "declarator", 10);
    const auto body = field(node, "body", 4);

    if (typeOf(body) != "compound_statement") {
      const std::string inlineText = renderInline(node);
      if (!inlineText.empty()) {
        out_.write(inlineText);
      } else {
        writeInlineOrRaw(node);
      }
      const std::string_view raw = textOf(node);
      if (raw.empty() || raw.back() != ';') {
        out_.write(";");
      }
      return;
    }

    std::optional<TSNode> initializer;
    for (const auto &child : allChildren(node)) {
      if (typeOf(child) == "field_initializer_list") {
        initializer = child;
        break;
      }
    }

    const std::string declaratorText = renderInline(declarator);

    std::string prefix;
    if (!isNull(declarator)) {
      prefix = renderRange(
        ts_node_start_byte(node),
        ts_node_start_byte(declarator)
      );
    }
    if (prefix.empty()) {
      prefix = renderInline(typeNode);
    }
    if (!prefix.empty() && prefix.back() != ' ') {
      prefix.push_back(' ');
    }

    const auto bodyChildren = allChildren(body);
    std::vector<TSNode> statements;
    for (const auto &child : bodyChildren) {
      const std::string_view childType = typeOf(child);
      if (childType != "{" && childType != "}") {
        statements.push_back(child);
      }
    }
    const bool emptyBody = statements.empty();

    const bool declaratorFits =
      !declaratorText.empty() && fits(prefix + declaratorText, 2);

    bool braceWritten = false;
    if (declaratorFits) {
      out_.write(prefix);
      out_.write(declaratorText);

      if (initializer) {
        const std::string initializerText = renderInline(*initializer);
        if (!initializerText.empty() && fits(initializerText, 2)) {
          out_.write(initializerText);
        } else {
          formatFieldInitializerList(*initializer, indent);
          if (emptyBody) {
            out_.setIndent(indent);
            out_.write("{}");
            return;
          }
          out_.setIndent(indent);
          out_.write("{");
          out_.newline();
          braceWritten = true;
        }
      }

      if (!braceWritten) {
        if (emptyBody) {
          out_.space();
          out_.write("{}");
          return;
        }
        out_.space();
        out_.write("{");
        out_.newline();
        braceWritten = true;
      }
    } else {
      if (!isNull(declarator) && !prefix.empty()) {
        writePrefix(
          node,
          ts_node_start_byte(declarator),
          indent,
          declaratorText.size() + 1
        );
        out_.space();
      } else {
        out_.write(prefix);
      }
      formatFunctionDeclarator(declarator, indent);
      if (initializer) {
        formatFieldInitializerList(*initializer, indent);
        if (emptyBody) {
          out_.setIndent(indent);
          out_.write("{}");
          return;
        }
        out_.setIndent(indent);
        out_.write("{");
        out_.newline();
      } else {
        if (emptyBody) {
          out_.space();
          out_.write("{}");
          return;
        }
        out_.space();
        out_.write("{");
        out_.newline();
      }
    }

    out_.setIndent(indent + 1);
    formatUnits(statements, indent + 1, false);
    out_.setIndent(indent);
    out_.write("}");
  }

  void formatFunctionDeclarator(
    TSNode declarator,
    int indent,
    bool forceBreak = false
  ) {
    if (isNull(declarator)) {
      return;
    }
    const auto parameters = descendantOfType(declarator, "parameter_list");
    if (!parameters) {
      writeInlineOrRaw(declarator);
      return;
    }

    const std::string prefix = renderRange(
      ts_node_start_byte(declarator),
      ts_node_start_byte(*parameters)
    );
    const auto params = namedChildren(*parameters);
    if (params.empty()) {
      out_.write(prefix);
      out_.write("()");
      const std::string suffix = renderRange(
        ts_node_end_byte(*parameters),
        ts_node_end_byte(declarator)
      );
      if (!suffix.empty()) {
        out_.space();
        out_.write(suffix);
      }
      return;
    }

    if (!forceBreak) {
      const std::string inlineText = renderInline(declarator);
      if (!inlineText.empty() && fits(inlineText)) {
        out_.write(inlineText);
        return;
      }
    }

    out_.write(prefix);
    out_.write("(");
    out_.newline();

    std::size_t lastParam = params.size();
    for (std::size_t i = 0; i < params.size(); ++i) {
      if (!isComment(params[i])) {
        lastParam = i;
      }
    }
    for (std::size_t i = 0; i < params.size(); ++i) {
      if (isComment(params[i])) {
        out_.setIndent(indent + 1);
        formatComment(params[i], indent + 1, false);
        continue;
      }
      out_.setIndent(indent + 1);
      formatExpression(params[i], indent + 1);
      if (i < lastParam) {
        out_.write(",");
      }
      out_.newline();
    }

    out_.setIndent(indent);
    out_.write(")");

    const std::string suffix = renderRange(
      ts_node_end_byte(*parameters),
      ts_node_end_byte(declarator)
    );
    if (!suffix.empty()) {
      out_.space();
      out_.write(suffix);
    }
  }

  void formatFieldInitializerList(TSNode node, int indent) {
    out_.write(":");
    out_.newline();
    const auto members = namedChildren(node);
    std::size_t lastMember = members.size();
    for (std::size_t i = 0; i < members.size(); ++i) {
      if (!isComment(members[i])) {
        lastMember = i;
      }
    }
    for (std::size_t i = 0; i < members.size(); ++i) {
      if (isComment(members[i])) {
        out_.setIndent(indent + 1);
        formatComment(members[i], indent + 1, false);
        continue;
      }
      out_.setIndent(indent + 1);
      formatExpression(members[i], indent + 1);
      if (i < lastMember) {
        out_.write(",");
      }
      out_.newline();
    }
  }

  void formatBracedBlock(TSNode block, int indent, bool attach) {
    if (isNull(block)) {
      return;
    }
    out_.setIndent(indent);
    const auto children = allChildren(block);
    std::vector<TSNode> statements;
    for (const auto &child : children) {
      const std::string_view childType = typeOf(child);
      if (childType != "{" && childType != "}") {
        statements.push_back(child);
      }
    }

    const bool empty = statements.empty();
    if (empty) {
      if (attach && !out_.atLineStart()) {
        out_.space();
      }
      out_.write("{}");
      return;
    }

    if (attach && !out_.atLineStart()) {
      out_.space();
    }
    out_.write("{");
    out_.newline();
    formatUnits(statements, indent + 1, false);
    out_.setIndent(indent);
    out_.write("}");
  }

  void formatBodyNode(TSNode node, int indent, bool attach) {
    if (isNull(node)) {
      return;
    }
    if (typeOf(node) == "compound_statement") {
      formatBracedBlock(node, indent, attach);
      return;
    }
    if (attach && !out_.atLineStart()) {
      out_.space();
    }
    out_.write("{");
    out_.newline();
    out_.setIndent(indent + 1);
    formatStatement(node, indent + 1);
    out_.ensureNewline();
    out_.setIndent(indent);
    out_.write("}");
  }

  void formatForInit(TSNode init, int indent) {
    out_.setIndent(indent);
    if (isNull(init)) {
      out_.write(";");
      return;
    }
    if (typeOf(init) == "init_statement") {
      const auto children = namedChildren(init);
      if (!children.empty()) {
        init = children.front();
      }
    }
    if (typeOf(init) == "declaration" || typeOf(init) == "field_declaration") {
      formatDeclaration(init, indent);
    } else {
      formatStatement(init, indent);
    }
    if (!out_.endsWith(';')) {
      out_.write(";");
    }
  }

  void formatElse(TSNode alternative, int indent) {
    if (isNull(alternative)) {
      return;
    }
    out_.space();
    out_.write("else");
    TSNode elseBody = alternative;
    if (typeOf(alternative) == "else_clause") {
      const auto elseChildren = namedChildren(alternative);
      if (!elseChildren.empty()) {
        elseBody = elseChildren.back();
      }
    }
    if (typeOf(elseBody) == "if_statement") {
      out_.space();
      formatIf(elseBody, indent);
    } else {
      formatBodyNode(elseBody, indent, true);
    }
  }

  void formatIf(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto conditionClause = field(node, "condition", 9);
    const auto condition = conditionValue(node);
    const auto consequence = field(node, "consequence", 11);
    const auto alternative = field(node, "alternative", 11);

    if (isNull(conditionClause)) {
      const std::string header = renderRange(
        ts_node_start_byte(node),
        ts_node_start_byte(consequence)
      );
      out_.write(header);
      formatBodyNode(consequence, indent, true);
      formatElse(alternative, indent);
      return;
    }

    std::string keyword = "if";
    for (const auto &token : tokens_.tokensIn(node)) {
      if (
        token.begin >= ts_node_start_byte(node) && token.end <= ts_node_start_byte(
          conditionClause
        ) && token.text != "if"
      ) {
        keyword.push_back(' ');
        keyword.append(token.text);
      }
    }

    const auto initializer = field(conditionClause, "initializer", 11);
    if (!isNull(initializer)) {
      const std::string header = renderRange(
        ts_node_start_byte(node),
        ts_node_start_byte(consequence)
      );
      if (!header.empty() && fits(header)) {
        out_.write(header);
      } else {
        out_.write(keyword);
        out_.write(" (");
        out_.newline();
        formatForInit(initializer, indent + 1);
        out_.ensureNewline();
        out_.setIndent(indent + 1);
        formatExpression(condition, indent + 1);
        out_.newline();
        out_.setIndent(indent);
        out_.write(")");
      }
      formatBodyNode(consequence, indent, true);
      formatElse(alternative, indent);
      return;
    }

    const auto conditionText = renderInline(condition);
    out_.write(keyword);
    out_.write(" (");
    if (!conditionText.empty() && fits(conditionText, 3)) {
      out_.write(conditionText);
      out_.write(")");
    } else {
      out_.newline();
      out_.setIndent(indent + 1);
      formatExpression(condition, indent + 1);
      out_.newline();
      out_.setIndent(indent);
      out_.write(")");
    }

    formatBodyNode(consequence, indent, true);
    formatElse(alternative, indent);
  }

  void formatFor(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto body = field(node, "body", 4);
    std::uint32_t headerEnd = ts_node_end_byte(node);
    if (!isNull(body)) {
      headerEnd = ts_node_start_byte(body);
    }

    if (typeOf(node) == "for_range_loop") {
      const std::string header = renderRange(
        ts_node_start_byte(node),
        headerEnd
      );
      out_.write(header);
      formatBodyNode(body, indent, true);
      return;
    }

    const std::string header = renderRange(ts_node_start_byte(node), headerEnd);
    if (!header.empty() && fits(header)) {
      out_.write(header);
      formatBodyNode(body, indent, true);
      return;
    }

    const auto initializer = field(node, "initializer", 11);
    TSNode condition = field(node, "condition", 9);
    if (!isNull(condition) && typeOf(condition) == "condition_clause") {
      condition = conditionValue(node);
    }
    const auto update = field(node, "update", 6);

    out_.write("for (");
    out_.newline();
    out_.setIndent(indent + 1);
    formatForInit(initializer, indent + 1);
    out_.ensureNewline();
    out_.setIndent(indent + 1);
    if (!isNull(condition)) {
      formatExpression(condition, indent + 1);
    }
    out_.write(";");
    out_.newline();
    if (!isNull(update)) {
      out_.setIndent(indent + 1);
      formatExpression(update, indent + 1);
      out_.newline();
    }
    out_.setIndent(indent);
    out_.write(")");
    formatBodyNode(body, indent, true);
  }

  void formatWhile(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto condition = conditionValue(node);
    const auto body = field(node, "body", 4);
    out_.write("while (");
    const std::string conditionText = renderInline(condition);
    if (!conditionText.empty() && fits(conditionText, 3)) {
      out_.write(conditionText);
      out_.write(")");
    } else {
      out_.newline();
      out_.setIndent(indent + 1);
      formatExpression(condition, indent + 1);
      out_.newline();
      out_.setIndent(indent);
      out_.write(")");
    }
    formatBodyNode(body, indent, true);
  }

  void formatDo(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto body = field(node, "body", 4);
    const auto condition = conditionValue(node);
    out_.write("do");
    formatBodyNode(body, indent, true);
    out_.space();
    out_.write("while (");
    formatExpression(condition, indent);
    out_.write(");");
  }

  void formatSwitch(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto condition = conditionValue(node);
    const auto body = field(node, "body", 4);
    out_.write("switch (");
    const std::string conditionText = renderInline(condition);
    if (!conditionText.empty() && fits(conditionText, 3)) {
      out_.write(conditionText);
      out_.write(")");
    } else {
      out_.newline();
      out_.setIndent(indent + 1);
      formatExpression(condition, indent + 1);
      out_.newline();
      out_.setIndent(indent);
      out_.write(")");
    }
    formatBodyNode(body, indent, true);
  }

  void formatTry(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto body = field(node, "body", 4);
    out_.write("try");
    formatBodyNode(body, indent, true);

    for (const auto &child : allChildren(node)) {
      if (typeOf(child) != "catch_clause") {
        continue;
      }
      const auto catchBody = field(child, "body", 4);
      std::uint32_t headerEnd = ts_node_end_byte(child);
      if (!isNull(catchBody)) {
        headerEnd = ts_node_start_byte(catchBody);
      }
      const std::string header = renderRange(
        ts_node_start_byte(child),
        headerEnd
      );
      out_.space();
      if (!header.empty()) {
        out_.write(header);
      } else {
        out_.write("catch");
      }
      formatBodyNode(catchBody, indent, true);
    }
  }

  void formatCase(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto children = allChildren(node);
    bool afterColon = false;
    std::vector<TSNode> statements;
    for (const auto &child : children) {
      const std::string_view childType = typeOf(child);
      if (!afterColon) {
        if (childType == ":") {
          afterColon = true;
        }
        continue;
      }
      if (childType != "{" && childType != "}") {
        statements.push_back(child);
      }
    }

    const std::string header = renderRange(
      ts_node_start_byte(node),
      statements.empty()?
        ts_node_end_byte(node):
        ts_node_start_byte(statements.front())
    );
    if (!header.empty()) {
      out_.write(header);
    } else {
      out_.write("case");
    }

    if (statements.empty()) {
      out_.newline();
      return;
    }

    if (typeOf(statements.front()) == "compound_statement") {
      const auto block = statements.front();
      const auto blockChildren = allChildren(block);
      std::vector<TSNode> body;
      for (const auto &child : blockChildren) {
        const std::string_view childType = typeOf(child);
        if (childType != "{" && childType != "}") {
          body.push_back(child);
        }
      }
      if (body.empty()) {
        out_.space();
        out_.write("{}");
        out_.newline();
      } else {
        out_.space();
        out_.write("{");
        out_.newline();
        formatUnits(body, indent + 1, false);
        out_.setIndent(indent);
        out_.write("}");
        out_.newline();
      }
      if (statements.size() > 1) {
        std::vector<TSNode> rest(statements.begin() + 1, statements.end());
        formatUnits(rest, indent, false);
      }
    } else {
      out_.newline();
      formatUnits(statements, indent, false);
    }
    out_.ensureNewline();
  }

  void formatLabel(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto children = allChildren(node);
    if (children.empty()) {
      writeInlineOrRaw(node);
      return;
    }
    std::vector<TSNode> statements;
    bool afterColon = false;
    for (const auto &child : children) {
      const std::string_view childType = typeOf(child);
      if (!afterColon) {
        if (childType == ":") {
          afterColon = true;
        }
        continue;
      }
      if (childType != "{" && childType != "}") {
        statements.push_back(child);
      }
    }
    const std::string header = renderRange(
      ts_node_start_byte(node),
      statements.empty()?
        ts_node_end_byte(node):
        ts_node_start_byte(statements.front())
    );
    out_.write(header);

    if (statements.empty()) {
      out_.newline();
      return;
    }

    if (typeOf(statements.front()) == "compound_statement") {
      const auto block = statements.front();
      const auto blockChildren = allChildren(block);
      std::vector<TSNode> body;
      for (const auto &child : blockChildren) {
        const std::string_view childType = typeOf(child);
        if (childType != "{" && childType != "}") {
          body.push_back(child);
        }
      }
      if (body.empty()) {
        out_.space();
        out_.write("{}");
        out_.newline();
      } else {
        out_.space();
        out_.write("{");
        out_.newline();
        formatUnits(body, indent + 1, false);
        out_.setIndent(indent);
        out_.write("}");
        out_.newline();
      }
      if (statements.size() > 1) {
        std::vector<TSNode> rest(statements.begin() + 1, statements.end());
        formatUnits(rest, indent, false);
      }
    } else {
      out_.newline();
      formatUnits(statements, indent, false);
    }
  }

  void formatAccess(TSNode node, int indent) {
    out_.setIndent(indent);
    const std::string inlineText = renderInline(node);
    const std::string_view raw = textOf(node);
    out_.write(inlineText.empty()? raw: std::string_view(inlineText));
    if (!out_.atLineStart() &&(raw.empty() || raw.back() != ':')) {
      out_.write(":");
    }
    out_.newline();
  }

  void formatLinkageSpecification(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto body = childOfType(node, "declaration_list");
    if (!body) {
      const std::string inlineText = renderInline(node);
      out_.write(inlineText.empty()? textOf(node): inlineText);
      return;
    }

    std::uint32_t braceBegin = ts_node_end_byte(node);
    for (const auto &token : tokens_.tokensIn(node)) {
      if (token.text == "{") {
        braceBegin = token.begin;
        break;
      }
    }
    out_.write(renderRange(ts_node_start_byte(node), braceBegin));
    const auto declarations = namedChildren(*body);
    if (declarations.empty()) {
      out_.space();
      out_.write("{}");
      return;
    }
    out_.space();
    out_.write("{");
    out_.newline();
    formatUnits(declarations, indent + 1, false);
    out_.setIndent(indent);
    out_.write("}");
  }

  void formatNamespace(TSNode node, int indent) {
    out_.setIndent(indent);
    const auto body = field(node, "body", 4);
    std::uint32_t braceBegin = ts_node_end_byte(node);
    for (const auto &token : tokens_.tokensIn(node)) {
      if (token.text == "{") {
        braceBegin = token.begin;
        break;
      }
    }
    const std::string header = renderRange(ts_node_start_byte(node), braceBegin);
    out_.write(header);
    const auto declarations =
      !isNull(body)? namedChildren(body): std::vector<TSNode>{};
    if (declarations.empty()) {
      out_.space();
      out_.write("{}");
      return;
    }
    out_.space();
    out_.write("{");
    out_.newline();
    formatUnits(declarations, indent, false);
    out_.setIndent(indent);
    out_.write("}");
  }

  void formatClass(TSNode node, int indent, std::string_view prefix = "") {
    out_.setIndent(indent);
    const auto body = childOfType(node, "field_declaration_list");
    if (!body) {
      out_.write(prefix);
      writeInlineOrRaw(node);
      return;
    }

    std::uint32_t braceBegin = ts_node_end_byte(node);
    for (const auto &token : tokens_.tokensIn(node)) {
      if (token.text == "{") {
        braceBegin = token.begin;
        break;
      }
    }

    std::string header(prefix);
    header += renderRange(ts_node_start_byte(node), braceBegin);
    const auto bodyChildren = allChildren(*body);
    std::vector<TSNode> fields;
    for (const auto &child : bodyChildren) {
      if (typeOf(child) != "{" && typeOf(child) != "}") {
        fields.push_back(child);
      }
    }

    const bool empty = fields.empty();
    if (empty) {
      out_.write(header);
      out_.space();
      out_.write("{}");
      return;
    }

    bool braceWritten = false;
    if (!fits(header, 2)) {
      if (const auto base = childOfType(node, "base_class_clause")) {
        std::uint32_t colonBegin = ts_node_start_byte(*base);
        for (const auto &token : tokens_.tokensIn(*base)) {
          if (token.text == ":") {
            colonBegin = token.begin;
            break;
          }
        }
        out_.write(prefix);
        out_.write(renderRange(ts_node_start_byte(node), colonBegin));
        out_.write(":");
        out_.newline();

        std::vector<std::string> baseItems;
        bool afterColon = false;
        std::uint32_t itemBegin = 0;
        for (const auto &token : tokens_.tokensIn(*base)) {
          if (!afterColon) {
            if (token.text == ":") {
              afterColon = true;
              itemBegin = token.end;
            }
            continue;
          }
          if (token.text == ",") {
            if (token.begin > itemBegin) {
              baseItems.push_back(renderRange(itemBegin, token.begin));
            }
            itemBegin = token.end;
          }
        }
        if (afterColon && itemBegin < ts_node_end_byte(*base)) {
          baseItems.push_back(renderRange(itemBegin, ts_node_end_byte(*base)));
        }
        for (std::size_t i = 0; i < baseItems.size(); ++i) {
          out_.setIndent(indent + 1);
          out_.write(baseItems[i]);
          if (i + 1 < baseItems.size()) {
            out_.write(",");
          }
          out_.newline();
        }
        out_.setIndent(indent);
        out_.write("{");
        braceWritten = true;
      }
    }

    if (!braceWritten) {
      out_.write(header);
      out_.space();
      out_.write("{");
    }
    out_.newline();

    formatUnits(fields, indent + 1, false);
    out_.setIndent(indent);
    out_.write("}");
  }

  void formatEnum(TSNode node, int indent, std::string_view prefix = "") {
    out_.setIndent(indent);
    const auto body = childOfType(node, "enumerator_list");
    if (!body) {
      out_.write(prefix);
      writeInlineOrRaw(node);
      return;
    }

    std::uint32_t braceBegin = ts_node_end_byte(node);
    for (const auto &token : tokens_.tokensIn(node)) {
      if (token.text == "{") {
        braceBegin = token.begin;
        break;
      }
    }
    std::string header(prefix);
    header += renderRange(ts_node_start_byte(node), braceBegin);
    const auto enumerators = namedChildren(*body);
    if (enumerators.empty()) {
      out_.write(header);
      out_.space();
      out_.write("{}");
      return;
    }
    bool trailingComma = false;
    const auto enumTokens = tokens_.tokensIn(node);
    if (enumTokens.size() >= 2 && enumTokens.back().text == "}") {
      trailingComma = enumTokens[enumTokens.size() - 2].text == ",";
    }

    std::string inlineBody;
    bool inlineable = true;
    for (const auto &enumerator : enumerators) {
      if (isComment(enumerator)) {
        inlineable = false;
        break;
      }
      const std::string item = renderInline(enumerator);
      if (item.empty()) {
        inlineable = false;
        break;
      }
      if (!inlineBody.empty()) {
        inlineBody += ", ";
      }
      inlineBody += item;
    }

    if (trailingComma && !inlineBody.empty()) {
      inlineBody.push_back(',');
    }
    const std::string candidate =
      header + " {" +(inlineBody.empty()? "": " " + inlineBody + " ") + "}";
    if (inlineable && !enumerators.empty() && fits(candidate)) {
      out_.write(candidate);
      return;
    }

    out_.write(header);
    out_.space();
    out_.write("{");
    out_.newline();

    for (std::size_t i = 0; i < enumerators.size(); ++i) {
      if (isComment(enumerators[i])) {
        out_.setIndent(indent + 1);
        formatComment(enumerators[i], indent + 1, false);
        continue;
      }
      out_.setIndent(indent + 1);
      formatExpression(enumerators[i], indent + 1);
      if (
        i + 1 < enumerators.size() || (
          trailingComma && i + 1 == enumerators.size()
        )
      ) {
        out_.write(",");
      }
      out_.newline();
    }
    out_.setIndent(indent);
    out_.write("}");
  }

  void formatTemplate(TSNode node, int indent) {
    const auto children = namedChildren(node);
    if (children.empty()) {
      writeInlineOrRaw(node);
      return;
    }
    TSNode declaration = children.back();
    for (const auto &child : children) {
      if (typeOf(child) != "template_parameter_list") {
        declaration = child;
      }
    }
    const std::string header = renderRange(
      ts_node_start_byte(node),
      ts_node_start_byte(declaration)
    );
    out_.setIndent(indent);
    const auto parameters = descendantOfTypeBefore(
      node,
      "template_parameter_list",
      ts_node_start_byte(declaration)
    );
    if (parameters && !fits(header)) {
      const std::string before = renderRange(
        ts_node_start_byte(node),
        ts_node_start_byte(*parameters)
      );
      out_.write(before);
      if (!before.empty() && before.back() != ' ') {
        out_.space();
      }
      formatDelimited(*parameters, indent, true);
      const std::string suffix = renderRange(
        ts_node_end_byte(*parameters),
        ts_node_start_byte(declaration)
      );
      if (!suffix.empty()) {
        out_.space();
        out_.write(suffix);
      }
      out_.newline();
    } else if (!header.empty()) {
      out_.write(header);
      out_.newline();
    }
    formatStatement(declaration, indent);
  }

  void formatTernary(TSNode node, int indent) {
    const auto condition = field(node, "condition", 9);
    const auto consequence = field(node, "consequence", 11);
    const auto alternative = field(node, "alternative", 11);

    formatExpression(condition, indent);
    out_.write("?");
    out_.newline();

    out_.setIndent(indent + 1);
    formatBrokenExpression(consequence, indent + 1);
    out_.write(":");
    out_.newline();

    out_.setIndent(indent + 1);
    formatBrokenExpression(alternative, indent + 1);
  }

  std::string_view binaryOperator(TSNode node) const {
    const auto left = field(node, "left", 4);
    const auto right = field(node, "right", 5);
    if (isNull(left) || isNull(right)) {
      return {};
    }
    for (const auto &token : tokens_.tokensIn(node)) {
      if (
        token.begin > ts_node_end_byte(left) && token.end <= ts_node_start_byte(
          right
        ) && (isSpacedOperator(token.text) || token.text == "=")
      ) {
        return token.text;
      }
    }
    return {};
  }

  void collectBinaryChain(
    TSNode node,
    std::string_view op,
    std::vector<TSNode> &operands,
    std::vector<std::string_view> &operators
  ) const {
    const std::string_view type = typeOf(node);
    if (type == "binary_expression" || type == "assignment_expression") {
      const auto left = field(node, "left", 4);
      const auto right = field(node, "right", 5);
      if (!isNull(left) && !isNull(right) && binaryOperator(node) == op) {
        collectBinaryChain(left, op, operands, operators);
        operators.push_back(op);
        collectBinaryChain(right, op, operands, operators);
        return;
      }
    }
    operands.push_back(node);
  }

  [[nodiscard]] bool hasStructuralBreak(TSNode node) const {
    const std::string_view type = typeOf(node);
    if (type == "call_expression") {
      const auto arguments = field(node, "arguments", 9);
      return !isNull(arguments) && !namedChildren(arguments).empty();
    }
    if (
      type == "parenthesized_expression"
      || type == "initializer_list"
      || type == "template_argument_list"
      || type == "template_parameter_list"
    ) {
      return !namedChildren(node).empty();
    }
    if (type == "compound_literal_expression") {
      const auto value = field(node, "value", 5);
      return !isNull(value) && hasStructuralBreak(value);
    }
    if (type == "binary_expression" || type == "assignment_expression") {
      const auto left = field(node, "left", 4);
      const auto right = field(node, "right", 5);
      return
        (
          !isNull(left) && hasStructuralBreak(left)
        ) || (!isNull(right) && hasStructuralBreak(right));
    }
    if (type == "unary_expression" || type == "pointer_expression") {
      const auto argument = field(node, "argument", 8);
      return !isNull(argument) && hasStructuralBreak(argument);
    }
    if (
      type == "conditional_expression"
      || type == "lambda_expression"
      || type == "new_expression"
      || type == "requires_expression"
    ) {
      return true;
    }
    if (type == "field_expression") {
      const auto argument = field(node, "argument", 8);
      return !isNull(argument) && hasStructuralBreak(argument);
    }
    if (type == "subscript_expression") {
      const auto argument = field(node, "argument", 8);
      const auto index = field(node, "index", 5);
      return
        (
          !isNull(argument) && hasStructuralBreak(argument)
        ) || (!isNull(index) && hasStructuralBreak(index));
    }
    return false;
  }

  [[nodiscard]] bool fitsOnCurrentLine(std::size_t extra) const {
    return out_.effectiveColumn() + extra <= options_.maxLineLength;
  }

  bool formatOperandStructural(TSNode node, int indent) {
    const std::string_view type = typeOf(node);
    if (type == "call_expression") {
      const auto function = field(node, "function", 8);
      const auto arguments = field(node, "arguments", 9);
      if (!isNull(arguments) && !namedChildren(arguments).empty()) {
        formatExpression(function, indent);
        formatDelimited(arguments, indent, true);
        return true;
      }
    }
    if (
      type == "parenthesized_expression"
      || type == "initializer_list"
      || type == "template_argument_list"
      || type == "template_parameter_list"
    ) {
      if (!namedChildren(node).empty()) {
        formatDelimited(node, indent, true);
        return true;
      }
    }
    if (type == "compound_literal_expression") {
      const auto typeNode = field(node, "type", 4);
      const auto value = field(node, "value", 5);
      if (!isNull(value) && hasStructuralBreak(value)) {
        const std::string typeText = renderInline(typeNode);
        if (!typeText.empty()) {
          out_.write(typeText);
        }
        formatDelimited(value, indent, true);
        return true;
      }
    }
    if (type == "binary_expression" || type == "assignment_expression") {
      formatBinary(node, indent);
      return true;
    }
    if (type == "unary_expression" || type == "pointer_expression") {
      const auto argument = field(node, "argument", 8);
      if (!isNull(argument) && hasStructuralBreak(argument)) {
        out_.write(
          renderRange(ts_node_start_byte(node), ts_node_start_byte(argument))
        );
        if (!formatOperandStructural(argument, indent)) {
          formatExpression(argument, indent);
        }
        return true;
      }
    }
    if (type == "conditional_expression") {
      formatTernary(node, indent);
      return true;
    }
    if (type == "lambda_expression") {
      formatLambda(node, indent);
      return true;
    }
    if (type == "new_expression") {
      formatNewExpression(node, indent);
      return true;
    }
    if (type == "requires_expression") {
      formatRequiresExpression(node, indent);
      return true;
    }
    formatExpression(node, indent);
    return true;
  }

  bool formatBinaryStructural(TSNode node, int indent, BinaryStyle style) {
    const auto left = field(node, "left", 4);
    const auto right = field(node, "right", 5);
    const std::string_view op = binaryOperator(node);
    if (isNull(left) || isNull(right) || op.empty()) {
      return false;
    }

    bool leftBroken = false;
    if (hasStructuralBreak(left)) {
      leftBroken = formatOperandStructural(left, indent);
    }
    if (!leftBroken) {
      formatExpression(left, indent);
    }

    const std::string rightInline = renderInline(right);
    const std::size_t inlineWidth = 1 + op.size() + 1 + rightInline.size();
    if (!rightInline.empty() && fitsOnCurrentLine(inlineWidth)) {
      out_.space();
      out_.write(op);
      out_.space();
      out_.write(rightInline);
      return true;
    }

    if (hasStructuralBreak(right)) {
      out_.space();
      out_.write(op);
      out_.space();
      if (!formatOperandStructural(right, indent)) {
        formatExpression(right, indent);
      }
      return true;
    }

    const int continuationIndent =
      style == BinaryStyle::Stream? indent + 1: indent;
    out_.newline();
    out_.setIndent(continuationIndent);
    out_.write(op);
    out_.space();
    formatBrokenExpression(right, continuationIndent);
    return true;
  }

  void formatBinary(TSNode node, int indent) {
    const std::string_view op = binaryOperator(node);
    if (op.empty()) {
      writeInlineOrRaw(node);
      return;
    }

    if (isAssignmentOperator(op)) {
      formatAssignmentChain(node, indent);
      return;
    }

    std::vector<TSNode> operands;
    std::vector<std::string_view> operators;
    collectBinaryChain(node, op, operands, operators);
    if (operands.size() < 2) {
      writeInlineOrRaw(node);
      return;
    }

    const BinaryStyle style = classifyBinaryStyle(node, op, operands);
    const auto left = field(node, "left", 4);
    const auto right = field(node, "right", 5);
    if (!isNull(left) && !isNull(right)) {
      const bool breakLeft = hasStructuralBreak(left);
      const bool breakRight = hasStructuralBreak(right);
      if (
        (breakLeft || breakRight) && formatBinaryStructural(node, indent, style)
      ) {
        return;
      }
    }

    formatBinaryChain(operands, operators, indent, style);
  }

  void formatBrokenExpression(TSNode node, int indent) {
    if (typeOf(node) == "conditional_expression") {
      formatTernary(node, indent);
      return;
    }
    formatExpression(node, indent);
  }

  void formatCall(TSNode node, int indent) {
    const auto function = field(node, "function", 8);
    const auto arguments = field(node, "arguments", 9);
    formatExpression(function, indent);
    if (!isNull(arguments)) {
      formatDelimited(arguments, indent, true);
    }
  }

  void formatCompoundLiteral(TSNode node, int indent) {
    const auto typeNode = field(node, "type", 4);
    const auto value = field(node, "value", 5);
    const std::string typeText = renderInline(typeNode);
    if (!typeText.empty()) {
      out_.write(typeText);
    }
    if (!isNull(value)) {
      formatDelimited(value, indent, true);
    }
  }

  void formatNewExpression(TSNode node, int indent) {
    const auto placement = field(node, "placement", 9);
    const auto typeNode = field(node, "type", 4);
    const auto arguments = field(node, "arguments", 9);
    out_.write("new");
    if (!isNull(placement)) {
      out_.space();
      formatDelimited(placement, indent, true);
    }
    if (!isNull(typeNode)) {
      out_.space();
      out_.write(renderInline(typeNode));
    }
    if (!isNull(arguments)) {
      formatDelimited(arguments, indent, true);
    }
  }

  void formatRequiresExpression(TSNode node, int indent) {
    const auto parameters = field(node, "parameters", 10);
    const auto requirements = field(node, "requirements", 12);
    out_.write("requires");
    if (!isNull(parameters)) {
      out_.space();
      formatDelimited(parameters, indent, true);
    }
    if (!isNull(requirements)) {
      out_.space();
      out_.write("{");
      out_.newline();
      const auto items = namedChildren(requirements);
      bool pending = false;
      for (const auto &item : items) {
        const std::string_view itemType = typeOf(item);
        const std::string_view itemText = textOf(item);
        if (itemType == "simple_requirement" && itemText == ";") {
          out_.write(";");
          out_.newline();
          pending = false;
          continue;
        }
        if (pending) {
          out_.newline();
        }
        out_.setIndent(indent + 1);
        formatExpression(item, indent + 1);
        pending = true;
      }
      if (pending) {
        out_.newline();
      }
      out_.setIndent(indent);
      out_.write("}");
    }
  }

  void formatLambda(TSNode node, int indent) {
    const auto captures = field(node, "captures", 8);
    const auto declarator = field(node, "declarator", 10);
    const auto body = field(node, "body", 4);

    if (!isNull(captures)) {
      const std::string prefix = renderRange(
        ts_node_start_byte(node),
        ts_node_start_byte(captures)
      );
      out_.write(prefix);
    }
    if (!isNull(captures)) {
      formatDelimited(captures, indent);
    }

    const std::uint32_t middleBegin =
      !isNull(captures)? ts_node_end_byte(captures): ts_node_start_byte(node);
    const std::uint32_t middleEnd =
      !isNull(declarator)?
        ts_node_start_byte(declarator):
        (!isNull(body)? ts_node_start_byte(body): ts_node_end_byte(node));
    out_.write(renderRange(middleBegin, middleEnd));

    if (!isNull(declarator)) {
      formatFunctionDeclarator(declarator, indent);
    }
    if (!isNull(body)) {
      formatBodyNode(body, indent, true);
    }
  }

  void formatDelimited(TSNode node, int indent, bool forceBreak = false) {
    const auto all = tokens_.tokensIn(node);
    if (all.empty()) {
      return;
    }

    if (!forceBreak && !descendantOfType(node, "lambda_expression")) {
      const std::string inlineText = renderInline(node);
      if (!inlineText.empty() && fits(inlineText)) {
        out_.write(inlineText);
        return;
      }
    }

    const std::string_view open = all.front().text;
    const std::string_view close = all.back().text;
    if (
      (
        open != "(" && open != "[" && open != "{" && open != "<"
      ) || (close != ")" && close != "]" && close != "}" && close != ">")
    ) {
      writeInlineOrRaw(node);
      return;
    }

    const auto items = namedChildren(node);
    if (items.empty()) {
      out_.write(open);
      out_.write(close);
      return;
    }

    bool trailingComma = false;
    for (std::size_t i = 0; i + 1 < all.size(); ++i) {
      if (all[i].text == "," && all[i + 1].text == close) {
        trailingComma = true;
        break;
      }
    }

    out_.write(open);
    out_.newline();

    std::size_t lastValue = items.size();
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (!isComment(items[i])) {
        lastValue = i;
      }
    }
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (isComment(items[i])) {
        out_.setIndent(indent + 1);
        formatComment(items[i], indent + 1, false);
        continue;
      }
      out_.setIndent(indent + 1);
      formatBrokenExpression(items[i], indent + 1);
      if (i < lastValue ||(i == lastValue && trailingComma)) {
        out_.write(",");
      }
      out_.newline();
    }

    out_.setIndent(indent);
    out_.write(close);
  }

  void formatComment(TSNode node, int indent, bool trailing) {
    const std::string_view text = textOf(node);
    if (text.empty()) {
      return;
    }
    if (trailing && !out_.atLineStart()) {
      out_.space();
    } else {
      out_.ensureNewline();
      out_.setIndent(indent);
    }

    const bool lineComment = text.starts_with("//");
    std::size_t start = 0;
    bool first = true;
    while (start <= text.size()) {
      const std::size_t end = text.find('\n', start);
      const std::string_view line =
        end == std::string_view::npos?
          text.substr(start):
          text.substr(start, end - start);
      if (!first) {
        out_.newline();
        out_.setIndent(indent);
      }
      out_.write(line);
      first = false;
      if (end == std::string_view::npos) {
        break;
      }
      start = end + 1;
    }

    if (lineComment || !trailing) {
      out_.newline();
    }
  }

  void formatPreprocessor(TSNode node) {
    out_.ensureNewline();
    const std::string_view text = textOf(node);
    if (text.empty()) {
      return;
    }
    std::size_t start = 0;
    while (start < text.size()) {
      const std::size_t end = text.find('\n', start);
      const std::string_view line =
        end == std::string_view::npos?
          text.substr(start):
          text.substr(start, end - start);
      out_.setIndent(0);
      out_.write(line);
      out_.newline();
      if (end == std::string_view::npos) {
        break;
      }
      start = end + 1;
    }
  }

  const Options &options_;
  std::string_view source_;
  TSNode root_{};
  TokenStream tokens_;
  Writer out_;
  std::vector<Symbol> symbols_;
  std::unordered_set<std::string> streamAliases_;
};
} // namespace

FormatOutput formatSource(
  const Options &options,
  std::string_view source,
  std::string_view displayName
) {
  FormatOutput result;

  Parser parser;
  if (!parser.parse(source)) {
    result.ok = false;
    result.error = Diagnostic{
      .severity = Severity::Error,
      .path = std::string(displayName),
      .message = "could not parse source",
    };
    return result;
  }

  if (parser.hasError() && !options.allowParseErrors) {
    const auto error = parser.firstError();
    result.ok = false;
    result.error = Diagnostic{
      .severity = Severity::Error,
      .path = std::string(displayName),
      .line = error? error->line: 1,
      .column = error? error->column: 1,
      .message = error ? "syntax error near '" + error->nodeType + "'"
                         : "syntax error",
    };
    return result;
  }

  Formatter formatter(options, source, parser.root());
  result.text = formatter.run();
  result.ok = true;
  return result;
}

FormatOutput formatSource(
  const Context &context,
  std::string_view source,
  std::string_view displayName
) {
  return formatSource(context.options, source, displayName);
}
} // namespace cxxfmt
