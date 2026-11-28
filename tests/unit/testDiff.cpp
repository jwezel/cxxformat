#include <doctest/doctest.h>

#include <string>

#include "cxxfmt/diff.hpp"

using namespace cxxfmt;

TEST_CASE("identical input produces no diff") {
  CHECK(unifiedDiff("a\nb\n", "a\nb\n", "a", "b", false).empty());
}

TEST_CASE("changed line produces a unified diff") {
  const std::string diff =
      unifiedDiff("a\nb\nc\n", "a\nx\nc\n", "before.cpp", "after.cpp", false);
  CHECK(diff.find("--- before.cpp") != std::string::npos);
  CHECK(diff.find("+++ after.cpp") != std::string::npos);
  CHECK(diff.find("-b") != std::string::npos);
  CHECK(diff.find("+x") != std::string::npos);
  CHECK(diff.find(" a") != std::string::npos);
}

TEST_CASE("insertions and deletions are represented") {
  const std::string diff =
      unifiedDiff("one\ntwo\n", "one\ntwo\nthree\n", "a", "b", false);
  CHECK(diff.find("+three") != std::string::npos);
}
