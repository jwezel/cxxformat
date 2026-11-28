#include "cxxfmt/config.hpp"
#include <algorithm>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <glaze/yaml.hpp>
#include "cxxfmt/context.hpp"
#include "cxxfmt/source.hpp"
#include "cxxfmt/version.hpp"

namespace cxxfmt {
  namespace detail {
    struct FormatSection {
      int maxLineLength = 80;
      int indentWidth = 2;
      int groupSeparation = 1;
      int structSeparation = 1;
      std::string lineEnding = "preserve";
    };

    struct FilesSection {
      std::optional<std::vector<std::string>> include;
      std::optional<std::vector<std::string>> exclude;
    };

    struct ConfigFile {
      FormatSection format;
      FilesSection files;
    };
  } // namespace detail
} // namespace cxxfmt

namespace glz {
  template <>
  struct meta<cxxfmt::detail::FormatSection> {
    using T = cxxfmt::detail::FormatSection;
    static constexpr auto value = object(&T::maxLineLength, &T::indentWidth, &T::groupSeparation, &T::structSeparation, &T::lineEnding);
  };

  template <>
  struct meta<cxxfmt::detail::FilesSection> {
    using T = cxxfmt::detail::FilesSection;
    static constexpr auto value = object(&T::include, &T::exclude);
  };

  template <>
  struct meta<cxxfmt::detail::ConfigFile> {
    using T = cxxfmt::detail::ConfigFile;
    static constexpr auto value = object(&T::format, &T::files);
  };
} // namespace glz

namespace cxxfmt {
  namespace {
    bool readTextFile(
      const std::filesystem::path & path,
      std::string & text,
      Context & ctx
    ) {
      std::ifstream file(path, std::ios::binary);
      if (!file) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = path.string(),
            .message = "could not open configuration file",
          }
        );
        return false;
      }
      std::ostringstream buffer;
      buffer << file.rdbuf();
      if (file.bad()) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = path.string(),
            .message = "could not read configuration file",
          }
        );
        return false;
      }
      text = buffer.str();
      if (
        text.size() >= 3 &&
        static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF
      ) {
        text.erase(0, 3);
      }
      return true;
    }

    std::string firstLine(std::string_view text) {
      const auto end = text.find('\n');
      if (end == std::string_view::npos) {
        return std::string(text);
      }
      return std::string(text.substr(0, end));
    }

    std::string restAfterFirstLine(std::string_view text) {
      const auto end = text.find('\n');
      if (end == std::string_view::npos) {
        return {};
      }
      return std::string(text.substr(end + 1));
    }

    void reportGlazeError(
      Context & ctx,
      const glz::error_ctx & error,
      std::string_view text,
      const std::filesystem::path & path
    ) {
      const std::size_t offset = static_cast<std::size_t>(error.count);
      const std::size_t line = lineFromOffset(text, offset);
      const std::size_t column = columnFromOffset(text, offset);

      const std::string formatted = glz::format_error(error, text);
      std::string message = firstLine(formatted);
      const auto separator = message.rfind(": ");
      if (separator != std::string::npos) {
        message = message.substr(separator + 2);
      }

      ctx.report(
        Diagnostic{
          .severity = Severity::Error,
          .path = path.string(),
          .line = line,
          .column = column,
          .message = std::move(message),
          .detail = restAfterFirstLine(formatted),
        }
      );
    }

    bool applyConfigFile(
      Context & ctx,
      const std::filesystem::path & path,
      Options & options
    ) {
      std::string text;
      if (!readTextFile(path, text, ctx)) {
        return false;
      }

      detail::ConfigFile config;
      const auto error = glz::read_yaml(config, text);
      if (error) {
        reportGlazeError(ctx, error, text, path);
        return false;
      }

      const auto & format = config.format;

      if (format.maxLineLength < 0) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = path.string(),
            .message = "format.maxLineLength must not be negative",
          }
        );
      } else {
        options.maxLineLength = static_cast<std::size_t>(format.maxLineLength);
      }

      if (format.indentWidth < 0) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = path.string(),
            .message = "format.indentWidth must not be negative",
          }
        );
      } else {
        options.indentWidth = static_cast<std::size_t>(format.indentWidth);
      }

      if (format.groupSeparation < 0) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = path.string(),
            .message = "format.groupSeparation must not be negative",
          }
        );
      } else {
        options.groupSeparation =
        static_cast<std::size_t>(format.groupSeparation);
      }

      if (format.structSeparation < 0) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = path.string(),
            .message = "format.structSeparation must not be negative",
          }
        );
      } else {
        options.structSeparation =
        static_cast<std::size_t>(format.structSeparation);
      }

      const auto ending = parseLineEnding(format.lineEnding);
      if (!ending) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = path.string(),
            .message = "format.lineEnding must be one of: preserve, lf, crlf",
          }
        );
      } else {
        options.lineEnding = *ending;
      }

      if (config.files.include) {
        options.include = *config.files.include;
      }
      if (config.files.exclude) {
        options.exclude = *config.files.exclude;
      }

      ctx.configPath = path;
      return true;
    }

    void applyCliOverrides(Context & ctx, Options & options) {
      const auto & cli = ctx.cli;

      if (cli.maxLineLength) {
        options.maxLineLength = *cli.maxLineLength;
      }
      if (cli.indentWidth) {
        options.indentWidth = *cli.indentWidth;
      }
      if (cli.groupSeparation) {
        options.groupSeparation = *cli.groupSeparation;
      }
      if (cli.structSeparation) {
        options.structSeparation = *cli.structSeparation;
      }
      if (cli.lineEnding) {
        if (const auto ending = parseLineEnding(*cli.lineEnding)) {
          options.lineEnding = *ending;
        }
      }
      if (!cli.include.empty()) {
        options.include = cli.include;
      }
      if (!cli.exclude.empty()) {
        options.exclude = cli.exclude;
      }
      for (const auto & pattern : cli.extendExclude) {
        options.exclude.push_back(pattern);
      }

      options.allowParseErrors = cli.force;
    }

    bool validateOptions(Context & ctx, const Options & options) {
      bool ok = true;

      auto error = [&](std::string message) {
        ok = false;
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = ctx.configPath? ctx.configPath->string(): std::string(),
            .message = std::move(message),
          }
        );
      };

      if (options.maxLineLength < 20 || options.maxLineLength > 500) {
        error("maxLineLength must be between 20 and 500");
      }
      if (options.indentWidth < 1 || options.indentWidth > 16) {
        error("indentWidth must be between 1 and 16");
      }
      if (options.groupSeparation > 10) {
        error("groupSeparation must be between 0 and 10");
      }
      if (options.structSeparation > 10) {
        error("structSeparation must be between 0 and 10");
      }
      if (options.include.empty()) {
        error("files.include must not be empty");
      }
      for (const auto & pattern : options.include) {
        if (pattern.empty()) {
          error("files.include contains an empty pattern");
          break;
        }
      }
      for (const auto & pattern : options.exclude) {
        if (pattern.empty()) {
          error("files.exclude contains an empty pattern");
          break;
        }
      }

      if (ctx.cli.lineEnding && !parseLineEnding(*ctx.cli.lineEnding)) {
        error("--line-ending must be one of: preserve, lf, crlf");
      }

      return ok;
    }
  } // namespace

  std::optional<std::filesystem::path> findConfigFile(
    const std::filesystem::path & start
  ) {
    std::error_code ec;
    std::filesystem::path directory = std::filesystem::absolute(start, ec);
    if (ec) {
      directory = start;
    }

    while (!directory.empty()) {
      for (const char * name : {"c++format.yaml", "c++format.yml"}) {
        const auto candidate = directory / name;
        if (std::filesystem::is_regular_file(candidate, ec)) {
          return candidate;
        }
      }

      if (std::filesystem::exists(directory / ".git", ec)) {
        break;
      }

      const auto parent = directory.parent_path();
      if (parent == directory || parent.empty()) {
        break;
      }
      directory = parent;
    }

    return std::nullopt;
  }

  bool resolveOptions(Context & ctx) {
    Options options = defaultOptions();

    if (!ctx.cli.noConfig) {
      std::optional<std::filesystem::path> configPath;

      if (ctx.cli.configPath) {
        configPath = std::filesystem::path(*ctx.cli.configPath);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(*configPath, ec)) {
          ctx.report(
            Diagnostic{
              .severity = Severity::Error,
              .path = configPath->string(),
              .message = "configuration file not found",
            }
          );
          return false;
        }
      } else {
        configPath = findConfigFile(std::filesystem::current_path());
      }

      if (configPath) {
        const auto extension = configPath->extension().string();
        if (extension == ".toml") {
          ctx.report(
            Diagnostic{
              .severity = Severity::Error,
              .path = configPath->string(),
              .message = "TOML configuration is not supported; use YAML",
            }
          );
          return false;
        }
        if (!applyConfigFile(ctx, *configPath, options)) {
          return false;
        }
      }
    }

    applyCliOverrides(ctx, options);

    if (!validateOptions(ctx, options)) {
      return false;
    }

    ctx.options = std::move(options);
    return true;
  }

  void dumpConfig(const Options & options, std::ostream & out) {
    detail::FormatSection format;
    format.maxLineLength = static_cast<int>(options.maxLineLength);
    format.indentWidth = static_cast<int>(options.indentWidth);
    format.groupSeparation = static_cast<int>(options.groupSeparation);
    format.structSeparation = static_cast<int>(options.structSeparation);
    format.lineEnding = std::string(toString(options.lineEnding));

    detail::FilesSection files;
    files.include = options.include;
    files.exclude = options.exclude;

    detail::ConfigFile config{.format = std::move(format), .files = std::move(files),};

    std::string yaml;
    const auto error = glz::write_yaml(config, yaml);
    if (error) {
      out << "# failed to serialize configuration\n";
      return;
    }

    out <<
    "# " <<
    programName <<
    " configuration\n" <<
    "# Generated by " <<
    programName <<
    ' ' <<
    version <<
    "; source comments are not preserved.\n\n" <<
    yaml;
    if (yaml.empty() || yaml.back() != '\n') {
      out << '\n';
    }
  }
} // namespace cxxfmt
