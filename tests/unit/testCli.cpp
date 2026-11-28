#include <doctest/doctest.h>

#include <sstream>
#include <string>
#include <vector>

#include "cxxfmt/cli.hpp"
#include "cxxfmt/context.hpp"

using namespace cxxfmt;

namespace {

bool parse(std::vector<std::string> arguments, Context & ctx) {
  std::vector<char *> argv;
  argv.reserve(arguments.size());
  for (auto & argument : arguments) {
    argv.push_back(argument.data());
  }
  return parseCli(static_cast<int>(argv.size()), argv.data(), ctx);
}

} // namespace

TEST_CASE("single-letter indent width") {
  Context ctx;
  std::ostringstream out;
  std::ostringstream err;
  ctx.out = &out;
  ctx.err = &err;

  REQUIRE(parse({"c++format", "-t", "4", "--no-config", "--dump-config"}, ctx));
  REQUIRE(ctx.cli.indentWidth.has_value());
  CHECK(*ctx.cli.indentWidth == 4);
}

TEST_CASE("long style options are parsed") {
  Context ctx;
  std::ostringstream out;
  std::ostringstream err;
  ctx.out = &out;
  ctx.err = &err;

  REQUIRE(
      parse({"c++format", "--max-line-length", "100", "--group-separation", "2",
             "--struct-separation", "3", "--no-config", "--dump-config"},
            ctx));
  REQUIRE(ctx.cli.maxLineLength.has_value());
  REQUIRE(ctx.cli.groupSeparation.has_value());
  REQUIRE(ctx.cli.structSeparation.has_value());
  CHECK(*ctx.cli.maxLineLength == 100);
  CHECK(*ctx.cli.groupSeparation == 2);
  CHECK(*ctx.cli.structSeparation == 3);
}

TEST_CASE("conflicting output modes are rejected") {
  Context ctx;
  std::ostringstream out;
  std::ostringstream err;
  ctx.out = &out;
  ctx.err = &err;

  CHECK(!parse({"c++format", "--in-place", "--check", "file.cpp"}, ctx));
  CHECK(ctx.exitCode == 2);
}

TEST_CASE("config conflicts are rejected") {
  Context ctx;
  std::ostringstream out;
  std::ostringstream err;
  ctx.out = &out;
  ctx.err = &err;

  CHECK(!parse(
      {"c++format", "--no-config", "--config", "x.yaml", "--dump-config"},
      ctx));
  CHECK(ctx.exitCode == 2);
}
