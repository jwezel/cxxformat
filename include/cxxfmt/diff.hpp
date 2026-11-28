#pragma once

#include <string>
#include <string_view>

namespace cxxfmt {

// Produce a unified diff with three lines of context. When color is true,
// added/removed lines are wrapped in ANSI escape sequences.
[[nodiscard]] std::string unifiedDiff(std::string_view before,
                                      std::string_view after,
                                      std::string_view fromName,
                                      std::string_view toName, bool color);

} // namespace cxxfmt
