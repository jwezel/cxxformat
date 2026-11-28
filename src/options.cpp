#include "cxxfmt/options.hpp"
#include <algorithm>
#include <string>

namespace cxxfmt {
  std::vector<std::string> defaultIncludePatterns() {
    return
      {
        "*.h",
        "*.hh",
        "*.hpp",
        "*.hxx",
        "*.c",
        "*.cc",
        "*.cpp",
        "*.cxx",
        "*.ipp",
        "*.tpp",
        "*.ixx",
        "*.cppm",
      };
  }

  std::vector<std::string> defaultExcludePatterns() {
    return {".git/**", "build/**", "cmake-build-*/**", "third_party/**",};
  }

  Options defaultOptions() {
    Options options;
    options.include = defaultIncludePatterns();
    options.exclude = defaultExcludePatterns();
    return options;
  }

  std::string_view toString(LineEnding value) noexcept {
    switch (value) {
    case LineEnding::Preserve:
      return "preserve";
    case LineEnding::Lf:
      return "lf";
    case LineEnding::Crlf:
      return "crlf";
    }
    return "preserve";
  }

  std::optional<LineEnding> parseLineEnding(std::string_view text) noexcept {
    if (text == "preserve") {
      return LineEnding::Preserve;
    }
    if (text == "lf") {
      return LineEnding::Lf;
    }
    if (text == "crlf") {
      return LineEnding::Crlf;
    }
    return std::nullopt;
  }
} // namespace cxxfmt
