#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <ostream>
#include <vector>

#include "cxxfmt/cli.hpp"
#include "cxxfmt/diagnostic.hpp"
#include "cxxfmt/options.hpp"

namespace cxxfmt {

struct Statistics {
  std::size_t filesSeen = 0;
  std::size_t filesChanged = 0;
  std::size_t filesUnchanged = 0;
  std::size_t filesFailed = 0;
  std::size_t filesSkipped = 0;
};

struct Context {
  CliOptions cli;
  Options options;
  std::vector<std::filesystem::path> inputs;

  std::ostream * out = nullptr;
  std::ostream * err = nullptr;

  Statistics stats;
  std::vector<Diagnostic> diagnostics;

  bool color = false;
  bool cancelled = false;
  int exitCode = 0;
  std::optional<std::filesystem::path> configPath;

  void report(Diagnostic diagnostic);
  [[nodiscard]] bool failed() const noexcept {
    return exitCode != 0;
  }
};

} // namespace cxxfmt
