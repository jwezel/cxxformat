#pragma once

#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string_view>

#include "cxxfmt/options.hpp"

namespace cxxfmt {

struct Context;

// Resolve defaults + YAML configuration + CLI overrides into ctx.options.
// On failure, records diagnostics and sets a non-zero exit code.
[[nodiscard]] bool resolveOptions(Context & ctx);

// Print the effective configuration as YAML.
void dumpConfig(const Options & options, std::ostream & out);

// Search for c++format.yaml / c++format.yml from start upwards.
[[nodiscard]] std::optional<std::filesystem::path>
findConfigFile(const std::filesystem::path & start);

} // namespace cxxfmt
