#include "cxxfmt/context.hpp"
#include <iostream>
#include <string>

namespace cxxfmt {
  void Context::report(Diagnostic diagnostic) {
    diagnostics.push_back(diagnostic);

    std::ostream & stream = err != nullptr? *err: std::cerr;
    const char * colorCode = "";
    const char * reset = "";
    if (color) {
      switch (diagnostic.severity) {
      case Severity::Error:
        colorCode = "\033[31m";
        break;
      case Severity::Warning:
        colorCode = "\033[33m";
        break;
      case Severity::Note:
        colorCode = "\033[36m";
        break;
      }
      reset = "\033[0m";
    }

    if (!diagnostic.path.empty()) {
      stream << diagnostic.path;
      if (diagnostic.line != 0) {
        stream << ':' << diagnostic.line;
        if (diagnostic.column != 0) {
          stream << ':' << diagnostic.column;
        }
      }
      stream << ": ";
    }

    stream <<
    colorCode <<
    toString(diagnostic.severity) <<
    reset <<
    ": " <<
    diagnostic.message <<
    '\n';

    if (!diagnostic.detail.empty()) {
      stream << diagnostic.detail;
      if (diagnostic.detail.back() != '\n') {
        stream << '\n';
      }
    }

    if (diagnostic.severity == Severity::Error) {
      exitCode = exitCode == 0? 2: exitCode;
    }
  }
} // namespace cxxfmt
