#include <doctest/doctest.h>

#include <string>

#include "cxxfmt/filesystem.hpp"

using namespace cxxfmt;

TEST_CASE("glob matches file names") {
  CHECK(globMatch("*.cpp", "src/main.cpp"));
  CHECK(!globMatch("*.cpp", "src/main.hpp"));
  CHECK(globMatch("build/**", "build/generated/file.cpp"));
  CHECK(!globMatch("build/**", "src/build/file.cpp"));
}

TEST_CASE("glob supports recursive wildcards") {
  CHECK(globMatch("**/*.hpp", "include/a/b/file.hpp"));
  CHECK(globMatch("src/**", "src/a/b/file.cpp"));
}

TEST_CASE("matchesAny checks a list") {
  CHECK(matchesAny({"*.h", "*.hpp"}, "a.hpp"));
  CHECK(!matchesAny({"*.h", "*.hpp"}, "a.cpp"));
}

TEST_CASE("C++ source extensions") {
  CHECK(isCxxSourcePath("a.cpp"));
  CHECK(isCxxSourcePath("a.hpp"));
  CHECK(isCxxSourcePath("a.ixx"));
  CHECK(!isCxxSourcePath("a.txt"));
}
