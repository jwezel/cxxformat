#pragma once

#include "cxxfmt/context.hpp"

namespace cxxfmt {

// Execute the resolved command-line request.
[[nodiscard]] int run(Context & ctx);

} // namespace cxxfmt
