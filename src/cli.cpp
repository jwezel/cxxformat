// clipp 1.2.3 uses std::result_of, which was removed from C++20. libc++
// still provides it behind this compatibility macro, but only if the macro
// is set before any standard library header is included.
#if defined(__APPLE__)
#ifndef _LIBCPP_ENABLE_CXX20_REMOVED_TYPE_TRAITS
#define _LIBCPP_ENABLE_CXX20_REMOVED_TYPE_TRAITS
#endif
#endif

#include "cxxfmt/cli.hpp"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

#include "clipp.h"
#include "cxxfmt/context.hpp"
#include "cxxfmt/filesystem.hpp"
#include "cxxfmt/version.hpp"

using namespace clipp;

namespace cxxfmt {
namespace {

bool optionTakesValue(const std::string & argument) {
  static const std::set<std::string> options = {
      "-m",
      "--max-line-length",
      "-t",
      "--indent-width",
      "-g",
      "--group-separation",
      "-s",
      "--struct-separation",
      "--class-separation",
      "-o",
      "--output",
      "-c",
      "--code",
      "-j",
      "--jobs",
      "--config",
      "--stdin-filename",
      "--include",
      "--exclude",
      "--extend-exclude",
      "--line-ending",
      "--color",
  };
  return options.contains(argument);
}

void reportCliError(Context & ctx, std::string message) {
  ctx.report(Diagnostic{
      .severity = Severity::Error,
      .path = std::string(),
      .message = std::move(message),
  });
}

bool assignOptional(std::optional<std::size_t> & target, int value,
                    std::string_view option, Context & ctx) {
  if (value < 0) {
    reportCliError(ctx, std::string(option) + " must not be negative");
    return false;
  }
  target = static_cast<std::size_t>(value);
  return true;
}

} // namespace

bool parseCli(int argc, char ** argv, Context & ctx) {
  std::vector<std::string> args;
  args.reserve(static_cast<std::size_t>(argc));
  std::vector<std::string> dashdashPaths;

  if (argc > 0) {
    args.emplace_back(argv[0]);
  }

  bool afterDashdash = false;
  for (int i = 1; i < argc; ++i) {
    std::string argument = argv[i];

    if (afterDashdash) {
      dashdashPaths.push_back(std::move(argument));
      continue;
    }

    if (argument == "--") {
      afterDashdash = true;
      continue;
    }

    if (argument == "-" && !(i > 1 && optionTakesValue(argv[i - 1]))) {
      args.emplace_back("--stdin");
      continue;
    }

    args.push_back(std::move(argument));
  }

  std::vector<char *> argv2;
  argv2.reserve(args.size());
  for (auto & argument : args) {
    argv2.push_back(argument.data());
  }

  std::vector<std::string> paths;
  bool stdinMode = false;
  std::string stdinFilename;
  bool stdinFilenameSet = false;
  std::string code;
  bool codeSet = false;
  bool inPlace = false;
  bool check = false;
  bool diff = false;
  bool stdoutMode = false;
  std::string output;
  bool outputSet = false;
  int maxLineLength = 0;
  bool maxLineLengthSet = false;
  int indentWidth = 0;
  bool indentWidthSet = false;
  int groupSeparation = 0;
  bool groupSeparationSet = false;
  int structSeparation = 0;
  bool structSeparationSet = false;
  std::string lineEnding;
  bool lineEndingSet = false;
  std::string configPath;
  bool configSet = false;
  bool noConfig = false;
  bool dumpConfig = false;
  bool recursive = true;
  bool followSymlinks = false;
  std::vector<std::string> include;
  std::vector<std::string> exclude;
  std::vector<std::string> extendExclude;
  unsigned jobs = 0;
  std::string colorMode;
  bool colorSet = false;
  bool noColor = false;
  bool quiet = false;
  bool verbose = false;
  bool force = false;
  bool help = false;
  bool version = false;
  bool dumpTokens = false;
  bool dumpAst = false;

  auto cli =
      (opt_values(match::prefix_not{"-"}, "path", paths) %
           "files or directories to format (use - for standard input)",

       option("--stdin").set(stdinMode) % "read source from standard input",

       (option("--stdin-filename").set(stdinFilenameSet) &
        value("name", stdinFilename)) %
           "filename used for diagnostics when reading standard input",

       (option("-c", "--code").set(codeSet) & value("text", code)) %
           "format the given source text instead of a file",

       option("-i", "-w", "--in-place", "--write").set(inPlace) %
           "write the formatted result back to the input file",

       option("--check").set(check) %
           "do not write; exit 1 if any file would change",

       option("--diff").set(diff) %
           "print a unified diff instead of formatted source",

       option("--stdout").set(stdoutMode) % "write the result to stdout",

       (option("-o", "--output").set(outputSet) & value("file", output)) %
           "write the result of a single input to this file",

       (option("-m", "--max-line-length").set(maxLineLengthSet) &
        value("n", maxLineLength)) %
           "maximum line length (default: 80)",

       (option("-t", "--indent-width").set(indentWidthSet) &
        value("n", indentWidth)) %
           "spaces per indentation level (default: 2)",

       (option("-g", "--group-separation").set(groupSeparationSet) &
        value("n", groupSeparation)) %
           "blank lines between different kinds of top-level definitions",

       (option("-s", "--struct-separation", "--class-separation")
            .set(structSeparationSet) &
        value("n", structSeparation)) %
           "additional blank lines around class/struct groups",

       (option("--line-ending").set(lineEndingSet) &
        value("mode", lineEnding)) %
           "line endings: preserve, lf, or crlf",

       (option("--config").set(configSet) & value("file", configPath)) %
           "use this YAML configuration file",

       option("--no-config").set(noConfig) % "ignore configuration files",

       option("--dump-config").set(dumpConfig) %
           "print the effective YAML configuration and exit",

       option("-r", "--recursive").set(recursive) %
           "recurse into directories (default)",

       option("--no-recursive").set(recursive, false) %
           "do not recurse into directories",

       option("--follow-symlinks").set(followSymlinks) %
           "follow directory symlinks while discovering files",

       repeatable(option("--include") & values("glob", include)) %
           "only format files matching this glob (repeatable)",

       repeatable(option("--exclude") & values("glob", exclude)) %
           "skip files matching this glob (repeatable)",

       repeatable(option("--extend-exclude") & values("glob", extendExclude)) %
           "add a pattern to the default excludes (repeatable)",

       (option("-j", "--jobs") & value("n", jobs)) %
           "parallel workers (0 = automatic)",

       (option("--color").set(colorSet) & value("when", colorMode)) %
           "colorize output: auto, always, or never",

       option("--no-color").set(noColor) % "disable colored output",

       option("-q", "--quiet").set(quiet) % "only print errors",

       option("-v", "--verbose").set(verbose) % "print per-file details",

       option("--force").set(force) %
           "format even when the parser reports errors",

       option("-h", "--help").set(help) % "show this help text",

       option("-V", "--version").set(version) % "show version information",

       option("--dump-tokens").set(dumpTokens) %
           "print the token stream for one input",

       option("--dump-ast").set(dumpAst) %
           "print the tree-sitter syntax tree for one input");

  const auto result =
      clipp::parse(static_cast<int>(argv2.size()), argv2.data(), cli);
  if (!result) {
    reportCliError(ctx, "invalid command line");
    if (ctx.err != nullptr) {
      *ctx.err << clipp::usage_lines(cli, programName) << '\n';
    }
    return false;
  }

  if (help) {
    if (ctx.out != nullptr) {
      *ctx.out << clipp::make_man_page(cli, programName);
    }
    ctx.exitCode = 0;
    return false;
  }

  if (version) {
    printVersion(ctx);
    ctx.exitCode = 0;
    return false;
  }

  paths.insert(paths.end(), dashdashPaths.begin(), dashdashPaths.end());

  ctx.cli.paths = std::move(paths);
  ctx.cli.stdinMode = stdinMode;
  if (stdinFilenameSet) {
    ctx.cli.stdinFilename = std::move(stdinFilename);
  }
  if (codeSet) {
    ctx.cli.code = std::move(code);
  }
  ctx.cli.inPlace = inPlace;
  ctx.cli.check = check;
  ctx.cli.diff = diff;
  ctx.cli.stdoutMode = stdoutMode;
  if (outputSet) {
    ctx.cli.output = std::move(output);
  }
  ctx.cli.recursive = recursive;
  ctx.cli.followSymlinks = followSymlinks;
  ctx.cli.include = std::move(include);
  ctx.cli.exclude = std::move(exclude);
  ctx.cli.extendExclude = std::move(extendExclude);
  ctx.cli.jobs = jobs;
  ctx.cli.quiet = quiet;
  ctx.cli.verbose = verbose;
  ctx.cli.force = force;
  ctx.cli.dumpTokens = dumpTokens;
  ctx.cli.dumpAst = dumpAst;
  ctx.cli.noConfig = noConfig;
  ctx.cli.dumpConfig = dumpConfig;
  if (configSet) {
    ctx.cli.configPath = std::move(configPath);
  }
  if (lineEndingSet) {
    ctx.cli.lineEnding = std::move(lineEnding);
  }
  ctx.cli.noColor = noColor;

  bool valid = true;
  if (maxLineLengthSet) {
    valid &= assignOptional(ctx.cli.maxLineLength, maxLineLength,
                            "--max-line-length", ctx);
  }
  if (indentWidthSet) {
    valid &=
        assignOptional(ctx.cli.indentWidth, indentWidth, "--indent-width", ctx);
  }
  if (groupSeparationSet) {
    valid &= assignOptional(ctx.cli.groupSeparation, groupSeparation,
                            "--group-separation", ctx);
  }
  if (structSeparationSet) {
    valid &= assignOptional(ctx.cli.structSeparation, structSeparation,
                            "--struct-separation", ctx);
  }

  if (inPlace && (check || diff)) {
    reportCliError(ctx, "--in-place cannot be combined with --check or --diff");
    valid = false;
  }
  if (inPlace && outputSet) {
    reportCliError(ctx, "--in-place cannot be combined with --output");
    valid = false;
  }
  if (stdoutMode && inPlace) {
    reportCliError(ctx, "--stdout cannot be combined with --in-place");
    valid = false;
  }
  if (stdoutMode && outputSet) {
    reportCliError(ctx, "--stdout cannot be combined with --output");
    valid = false;
  }
  if (noConfig && configSet) {
    reportCliError(ctx, "--no-config cannot be combined with --config");
    valid = false;
  }
  if (inPlace && codeSet) {
    reportCliError(ctx, "--in-place cannot be combined with --code");
    valid = false;
  }
  if (jobs > 1024) {
    reportCliError(ctx, "--jobs must be between 0 and 1024");
    valid = false;
  }
  if (inPlace && (stdinMode || (stdinFilenameSet && ctx.cli.paths.empty()))) {
    reportCliError(ctx, "--in-place cannot be combined with --stdin");
    valid = false;
  }
  if (codeSet && (!ctx.cli.paths.empty() || stdinMode)) {
    reportCliError(ctx,
                   "--code cannot be combined with input paths or --stdin");
    valid = false;
  }
  if (stdinFilenameSet && !stdinMode) {
    if (ctx.cli.paths.empty() && !codeSet) {
      stdinMode = true;
      ctx.cli.stdinMode = true;
    } else {
      reportCliError(ctx,
                     "--stdin-filename requires --stdin or standard input");
      valid = false;
    }
  }
  if (!dumpConfig && !codeSet && !stdinMode && ctx.cli.paths.empty()) {
    if (!stdoutIsTty()) {
      ctx.cli.stdinMode = true;
    } else {
      reportCliError(ctx, "no input files; pass a path, --stdin, or -");
      valid = false;
    }
  }
  if (outputSet && ctx.cli.paths.size() > 1) {
    reportCliError(ctx, "--output requires exactly one input");
    valid = false;
  }

  if (noColor) {
    ctx.color = false;
  } else if (colorSet) {
    if (colorMode == "always") {
      ctx.color = true;
    } else if (colorMode == "never") {
      ctx.color = false;
    } else if (colorMode == "auto") {
      ctx.color = stdoutIsTty() || stderrIsTty();
    } else {
      reportCliError(ctx, "--color must be one of: auto, always, never");
      valid = false;
    }
  } else {
    ctx.color = stdoutIsTty() || stderrIsTty();
  }

  return valid;
}

int printHelp(Context & ctx) {
  std::ostream & out = ctx.out != nullptr ? *ctx.out : std::cout;
  out << "Usage: " << programName << " [options] [path...]\n"
      << "       " << programName << " --stdin [--stdin-filename NAME]\n"
      << "       " << programName << " --code TEXT\n"
      << "       " << programName << " --dump-config\n\n"
      << "Run '" << programName << " --help' for the complete option list.\n";
  return 0;
}

int printVersion(Context & ctx) {
  std::ostream & out = ctx.out != nullptr ? *ctx.out : std::cout;
  out << programName << ' ' << version << '\n';
  return 0;
}

} // namespace cxxfmt
