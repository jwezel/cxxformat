#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include <tree_sitter/api.h>

namespace cxxfmt {

struct ParseError {
  std::size_t byte = 0;
  std::size_t line = 1;
  std::size_t column = 1;
  std::string nodeType;
};

class Parser {
public:
  Parser();
  ~Parser();

  Parser(Parser && other) noexcept;
  Parser & operator=(Parser && other) noexcept;

  Parser(const Parser &) = delete;
  Parser & operator=(const Parser &) = delete;

  [[nodiscard]] bool parse(std::string_view source);
  [[nodiscard]] TSNode root() const noexcept;
  [[nodiscard]] bool hasError() const noexcept;
  [[nodiscard]] std::optional<ParseError> firstError() const;
  [[nodiscard]] std::string sexp() const;

private:
  void reset() noexcept;

  TSParser * parser_ = nullptr;
  TSTree * tree_ = nullptr;
};

} // namespace cxxfmt
