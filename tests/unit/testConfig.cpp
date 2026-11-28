#include <doctest/doctest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "cxxfmt/config.hpp"
#include "cxxfmt/context.hpp"

using namespace cxxfmt;

namespace {

class TempConfig {
public:
  explicit TempConfig(std::string_view text) {
    const auto stamp =
        std::chrono::steady_clock::now().time_since_epoch().count();
    directory_ = std::filesystem::temp_directory_path() /
                 ("cxxformat-config-" + std::to_string(stamp));
    std::filesystem::create_directories(directory_);
    path_ = directory_ / "c++format.yaml";
    std::ofstream file(path_);
    file << text;
  }

  ~TempConfig() {
    std::error_code error;
    std::filesystem::remove_all(directory_, error);
  }

  [[nodiscard]] const std::filesystem::path & path() const {
    return path_;
  }

private:
  std::filesystem::path directory_;
  std::filesystem::path path_;
};

} // namespace

TEST_CASE("YAML configuration uses camelCase keys") {
  TempConfig config(R"(
format:
  maxLineLength: 100
  indentWidth: 4
  groupSeparation: 2
  structSeparation: 3
  lineEnding: lf
files:
  include:
    - "*.cpp"
    - "*.hpp"
  exclude:
    - "build/**"
)");

  std::ostringstream out;
  std::ostringstream err;
  Context ctx;
  ctx.out = &out;
  ctx.err = &err;
  ctx.cli.configPath = config.path().string();

  REQUIRE(resolveOptions(ctx));
  CHECK(ctx.options.maxLineLength == 100);
  CHECK(ctx.options.indentWidth == 4);
  CHECK(ctx.options.groupSeparation == 2);
  CHECK(ctx.options.structSeparation == 3);
  CHECK(static_cast<int>(ctx.options.lineEnding) ==
        static_cast<int>(LineEnding::Lf));
  CHECK(ctx.options.include.size() == 2);
  CHECK(ctx.options.exclude.size() == 1);
}

TEST_CASE("CLI overrides YAML values") {
  TempConfig config(R"(
format:
  indentWidth: 3
)");

  Context ctx;
  std::ostringstream out;
  std::ostringstream err;
  ctx.out = &out;
  ctx.err = &err;
  ctx.cli.configPath = config.path().string();
  ctx.cli.indentWidth = 8;

  REQUIRE(resolveOptions(ctx));
  CHECK(ctx.options.indentWidth == 8);
}

TEST_CASE("unknown YAML keys are rejected") {
  TempConfig config(R"(
format:
  unknownKey: 1
)");

  Context ctx;
  std::ostringstream out;
  std::ostringstream err;
  ctx.out = &out;
  ctx.err = &err;
  ctx.cli.configPath = config.path().string();

  CHECK(!resolveOptions(ctx));
  CHECK(ctx.exitCode == 2);
  CHECK(err.str().find("unknown_key") != std::string::npos);
}

TEST_CASE("dumpConfig emits camelCase keys") {
  std::ostringstream out;
  dumpConfig(defaultOptions(), out);
  const std::string text = out.str();
  CHECK(text.find("maxLineLength") != std::string::npos);
  CHECK(text.find("indentWidth") != std::string::npos);
  CHECK(text.find("max_line_length") == std::string::npos);
}
