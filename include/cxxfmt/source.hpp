#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "cxxfmt/options.hpp"

namespace cxxfmt {

struct Context;

struct SourceFile {
  std::string displayName;
  std::filesystem::path path;
  std::string text;
  bool fromStdin = false;
  bool hasBom = false;
  LineEnding detectedLineEnding = LineEnding::Lf;
};

[[nodiscard]] bool readSourceFile(const std::filesystem::path & path,
                                  SourceFile & source, Context & ctx);

[[nodiscard]] bool readStdinSource(SourceFile & source, Context & ctx);

// Apply the requested line-ending policy and make the file end with exactly
// one newline (unless it is empty).
[[nodiscard]] std::string finalizeOutput(std::string text, LineEnding requested,
                                         LineEnding detected, bool addBom);

[[nodiscard]] std::size_t lineFromOffset(std::string_view text,
                                         std::size_t offset) noexcept;
[[nodiscard]] std::size_t columnFromOffset(std::string_view text,
                                           std::size_t offset) noexcept;

} // namespace cxxfmt
