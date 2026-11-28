#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "cxxfmt/diagnostic.hpp"
#include "cxxfmt/options.hpp"

namespace cxxfmt {

struct Context;

struct FormatOutput {
  bool ok = true;
  std::string text;
  std::optional<Diagnostic> error;
  bool changed = false;
};

// Parse and format one source buffer. On parse failure, ok is false and error
// is populated unless options.allowParseErrors is set.
[[nodiscard]] FormatOutput formatSource(const Options & options,
                                        std::string_view source,
                                        std::string_view displayName);

[[nodiscard]] FormatOutput formatSource(const Context & context,
                                        std::string_view source,
                                        std::string_view displayName);

} // namespace cxxfmt
