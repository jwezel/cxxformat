#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace cxxfmt {

enum class LineEnding {
  Preserve,
  Lf,
  Crlf,
};

struct Options {
  std::size_t maxLineLength = 80;
  std::size_t indentWidth = 2;
  std::size_t groupSeparation = 1;
  std::size_t structSeparation = 1;
  LineEnding lineEnding = LineEnding::Preserve;
  std::vector<std::string> include;
  std::vector<std::string> exclude;

  // Runtime-only flag; never serialized.
  bool allowParseErrors = false;
};

[[nodiscard]] Options defaultOptions();
[[nodiscard]] std::vector<std::string> defaultIncludePatterns();
[[nodiscard]] std::vector<std::string> defaultExcludePatterns();

[[nodiscard]] std::string_view toString(LineEnding value) noexcept;
[[nodiscard]] std::optional<LineEnding>
parseLineEnding(std::string_view text) noexcept;

} // namespace cxxfmt
