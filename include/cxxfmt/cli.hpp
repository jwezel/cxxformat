#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace cxxfmt {

struct Context;

struct CliOptions {
  std::vector<std::string> paths;

  bool stdinMode = false;
  std::optional<std::string> stdinFilename;
  std::optional<std::string> code;

  bool inPlace = false;
  bool check = false;
  bool diff = false;
  bool stdoutMode = false;
  std::optional<std::string> output;

  std::optional<std::size_t> maxLineLength;
  std::optional<std::size_t> indentWidth;
  std::optional<std::size_t> groupSeparation;
  std::optional<std::size_t> structSeparation;
  std::optional<std::string> lineEnding;

  std::optional<std::string> configPath;
  bool noConfig = false;
  bool dumpConfig = false;

  bool recursive = true;
  bool followSymlinks = false;
  std::vector<std::string> include;
  std::vector<std::string> exclude;
  std::vector<std::string> extendExclude;

  unsigned jobs = 0;
  std::optional<std::string> colorMode;
  bool noColor = false;
  bool quiet = false;
  bool verbose = false;
  bool force = false;

  bool help = false;
  bool version = false;
  bool dumpTokens = false;
  bool dumpAst = false;
};

[[nodiscard]] bool parseCli(int argc, char ** argv, Context & ctx);
[[nodiscard]] int printHelp(Context & ctx);
[[nodiscard]] int printVersion(Context & ctx);

} // namespace cxxfmt
