#include "cxxfmt/diagnostic.hpp"

namespace cxxfmt {
  const char * toString(Severity severity) noexcept {
    switch (severity) {
    case Severity::Error:
      return "error";
    case Severity::Warning:
      return "warning";
    case Severity::Note:
      return "note";
    }
    return "error";
  }
} // namespace cxxfmt
