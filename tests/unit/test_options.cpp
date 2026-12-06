#include <doctest/doctest.h>

#include <algorithm>
#include <string>

#include "cxxfmt/options.hpp"

using namespace cxxfmt;

TEST_CASE("default options are stable") {
  const Options options = defaultOptions();
  CHECK(options.maxLineLength == 80);
  CHECK(options.indentWidth == 2);
  CHECK(options.groupSeparation == 1);
  CHECK(options.structSeparation == 1);
  CHECK(static_cast<int>(options.lineEnding) ==
        static_cast<int>(LineEnding::Preserve));
  CHECK(!options.include.empty());
  CHECK(!options.exclude.empty());
  CHECK(!options.allowParseErrors);
}

TEST_CASE("line ending parsing") {
  CHECK(parseLineEnding("preserve").has_value());
  CHECK(parseLineEnding("lf").has_value());
  CHECK(parseLineEnding("crlf").has_value());
  CHECK(static_cast<int>(*parseLineEnding("preserve")) ==
        static_cast<int>(LineEnding::Preserve));
  CHECK(static_cast<int>(*parseLineEnding("lf")) ==
        static_cast<int>(LineEnding::Lf));
  CHECK(static_cast<int>(*parseLineEnding("crlf")) ==
        static_cast<int>(LineEnding::Crlf));
  CHECK(!parseLineEnding("cr"));
  CHECK(std::string(toString(LineEnding::Lf)) == "lf");
}

TEST_CASE("default include patterns cover common C++ extensions") {
  const auto patterns = defaultIncludePatterns();
  CHECK(std::find(patterns.begin(), patterns.end(), "*.cpp") != patterns.end());
  CHECK(std::find(patterns.begin(), patterns.end(), "*.hpp") != patterns.end());
}
