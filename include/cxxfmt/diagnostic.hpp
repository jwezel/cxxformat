#pragma once

#include <cstddef>
#include <string>

namespace cxxfmt {

enum class Severity {
  Error,
  Warning,
  Note,
};

struct Diagnostic {
  Severity severity = Severity::Error;
  std::string path;
  std::size_t line = 0;
  std::size_t column = 0;
  std::string message;
  std::string detail;
};

[[nodiscard]] const char * toString(Severity severity) noexcept;

} // namespace cxxfmt
