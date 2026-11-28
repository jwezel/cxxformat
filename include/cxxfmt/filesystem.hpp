#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "cxxfmt/options.hpp"

namespace cxxfmt {

struct Context;

[[nodiscard]] bool globMatch(std::string_view pattern, std::string_view path);
[[nodiscard]] bool matchesAny(const std::vector<std::string> & patterns,
                              std::string_view path);

// Expand explicit files and directories according to the effective options.
[[nodiscard]] bool
collectInputs(const std::vector<std::filesystem::path> & requested,
              const Options & options, bool recursive, bool followSymlinks,
              std::vector<std::filesystem::path> & out, Context & ctx);

[[nodiscard]] bool isCxxSourcePath(const std::filesystem::path & path);
[[nodiscard]] bool writeFileAtomic(const std::filesystem::path & path,
                                   std::string_view text, Context & ctx);

[[nodiscard]] bool stdoutIsTty();
[[nodiscard]] bool stderrIsTty();

} // namespace cxxfmt
