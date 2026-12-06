#pragma once

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include <tree_sitter/api.h>

namespace cxxfmt {

enum class TokenKind : std::uint8_t {
  Identifier,
  Keyword,
  Number,
  String,
  Character,
  LineComment,
  BlockComment,
  Preprocessor,
  Punctuation,
  Operator,
  Other,
};

enum TokenFlag : std::uint32_t {
  TokenFlagNone = 0,
  TokenFlagUnaryPrefix = 1u << 0,
  TokenFlagUnaryPostfix = 1u << 1,
  TokenFlagDeclaratorOp = 1u << 2,
  TokenFlagTemplateAngle = 1u << 3,
  TokenFlagTernaryQuestion = 1u << 4,
  TokenFlagTernaryColon = 1u << 5,
  TokenFlagRangeColon = 1u << 6,
  TokenFlagInitColon = 1u << 7,
  TokenFlagLabelColon = 1u << 8,
  TokenFlagBitfieldColon = 1u << 9,
  TokenFlagOperatorName = 1u << 10,
  TokenFlagSpacedColon = 1u << 11,
  TokenFlagTrailingArrow = 1u << 12,
  TokenFlagDeclaratorParen = 1u << 13,
};

struct Token {
  TokenKind kind = TokenKind::Other;
  std::string_view text;
  std::uint32_t begin = 0;
  std::uint32_t end = 0;
  std::uint32_t line = 1;
  std::uint32_t column = 1;
  std::uint32_t flags = TokenFlagNone;

  [[nodiscard]] bool isComment() const noexcept {
    return kind == TokenKind::LineComment || kind == TokenKind::BlockComment;
  }
  [[nodiscard]] bool isPreprocessor() const noexcept {
    return kind == TokenKind::Preprocessor;
  }
  [[nodiscard]] bool isOpaque() const noexcept {
    return isComment() || isPreprocessor() || kind == TokenKind::String ||
           kind == TokenKind::Character;
  }
};

class TokenStream {
public:
  TokenStream() = default;

  [[nodiscard]] static TokenStream build(TSNode root, std::string_view source);

  [[nodiscard]] std::span<const Token> all() const noexcept {
    return tokens_;
  }
  [[nodiscard]] std::span<const Token> tokensIn(TSNode node) const;

private:
  std::string_view source_;
  std::vector<Token> tokens_;
};

} // namespace cxxfmt
