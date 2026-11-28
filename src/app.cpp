#include "cxxfmt/app.hpp"
#include <algorithm>
#include <atomic>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>
#include "cxxfmt/config.hpp"
#include "cxxfmt/diff.hpp"
#include "cxxfmt/filesystem.hpp"
#include "cxxfmt/formatter.hpp"
#include "cxxfmt/parser.hpp"
#include "cxxfmt/source.hpp"
#include "cxxfmt/token.hpp"
#include "cxxfmt/version.hpp"

namespace cxxfmt {
  namespace {
    std::string originalBytes(const SourceFile & source) {
      if (!source.hasBom) {
        return source.text;
      }
      return std::string("\xEF\xBB\xBF") + source.text;
    }

    std::string escapeToken(std::string_view text) {
      std::string out;
      out.reserve(text.size());
      for (char ch : text) {
        switch (ch) {
        case '\n':
          out += "\\n";
          break;
        case '\r':
          out += "\\r";
          break;
        case '\t':
          out += "\\t";
          break;
        default:
          out.push_back(ch);
          break;
        }
      }
      return out;
    }

    const char * tokenKindName(TokenKind kind) {
      switch (kind) {
      case TokenKind::Identifier:
        return "identifier";
      case TokenKind::Keyword:
        return "keyword";
      case TokenKind::Number:
        return "number";
      case TokenKind::String:
        return "string";
      case TokenKind::Character:
        return "character";
      case TokenKind::LineComment:
        return "line-comment";
      case TokenKind::BlockComment:
        return "block-comment";
      case TokenKind::Preprocessor:
        return "preprocessor";
      case TokenKind::Punctuation:
        return "punctuation";
      case TokenKind::Operator:
        return "operator";
      case TokenKind::Other:
        return "other";
      }
      return "other";
    }

    bool dumpDebug(const SourceFile & source, const Context & ctx) {
      Parser parser;
      if (!parser.parse(source.text)) {
        return false;
      }

      if (parser.hasError() && !ctx.options.allowParseErrors) {
        const auto error = parser.firstError();
        if (error) {
          std::ostream & err = ctx.err != nullptr? *ctx.err: std::cerr;
          err <<
          source.displayName <<
          ':' <<
          error->line <<
          ':' <<
          error->column <<
          ": error: syntax error near '" <<
          error->nodeType <<
          "'\n";
        }
        return false;
      }

      std::ostream & out = ctx.out != nullptr? *ctx.out: std::cout;
      if (ctx.cli.dumpAst) {
        out << parser.sexp() << '\n';
        return true;
      }

      const TokenStream tokens = TokenStream::build(parser.root(), source.text);
      for (const auto & token : tokens.all()) {
        out <<
        token.line <<
        ':' <<
        token.column <<
        ' ' <<
        tokenKindName(token.kind) <<
        ' ' <<
        escapeToken(token.text) <<
        '\n';
      }
      return true;
    }

    bool readInputSource(
      const std::filesystem::path & path,
      Context & ctx,
      SourceFile & source
    ) {
      return readSourceFile(path, source, ctx);
    }

    std::string plural(
      std::size_t count,
      std::string_view singular,
      std::string_view pluralForm
    ) {
      return
        std::to_string(count) +
        " " +
        std::string(count == 1? singular: pluralForm);
    }

    struct Processed {
      bool ok = false;
      std::string original;
      std::string output;
      bool changed = false;
      std::optional<Diagnostic> error;
    };
  } // namespace

  int run(Context & ctx) {
    if (ctx.out == nullptr) {
      ctx.out = &std::cout;
    }
    if (ctx.err == nullptr) {
      ctx.err = &std::cerr;
    }
    if (!resolveOptions(ctx)) {
      return ctx.exitCode;
    }

    if (ctx.cli.dumpConfig) {
      dumpConfig(ctx.options, *ctx.out);
      return 0;
    }

    std::vector<SourceFile> sources;

    if (ctx.cli.code) {
      SourceFile source;
      source.displayName = "<code>";
      source.text = *ctx.cli.code;
      source.fromStdin = false;
      sources.push_back(std::move(source));
    } else if (ctx.cli.stdinMode) {
      SourceFile source;
      if (!readStdinSource(source, ctx)) {
        return ctx.exitCode;
      }
      sources.push_back(std::move(source));
    } else {
      std::vector<std::filesystem::path> requested;
      requested.reserve(ctx.cli.paths.size());
      for (const auto & path : ctx.cli.paths) {
        requested.emplace_back(path);
      }
      std::vector<std::filesystem::path> paths;
      if (
        !collectInputs(requested, ctx.options, ctx.cli.recursive,
                       ctx.cli.followSymlinks, paths, ctx)
      ) {
        return ctx.exitCode;
      }
      if (paths.empty()) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = std::string(),
            .message = "no input files matched",
          }
        );
        return ctx.exitCode;
      }
      for (const auto & path : paths) {
        SourceFile source;
        if (readInputSource(path, ctx, source)) {
          sources.push_back(std::move(source));
        }
      }
    }

    if (sources.empty()) {
      return ctx.exitCode;
    }

    if (ctx.cli.dumpTokens || ctx.cli.dumpAst) {
      if (sources.size() != 1) {
        ctx.report(
          Diagnostic{
            .severity = Severity::Error,
            .path = std::string(),
            .message = "--dump-tokens and --dump-ast require one input",
          }
        );
        return ctx.exitCode;
      }
      return dumpDebug(sources.front(), ctx)? 0: 2;
    }

    if (ctx.cli.output && sources.size() != 1) {
      ctx.report(
        Diagnostic{
          .severity = Severity::Error,
          .path = std::string(),
          .message = "--output requires exactly one input",
        }
      );
      return ctx.exitCode;
    }

    const bool writesToStdout = !ctx.cli.inPlace && !ctx.cli.check && !ctx.cli.diff && !ctx.cli.output;
    if (writesToStdout && sources.size() > 1) {
      ctx.report(
        Diagnostic{
          .severity = Severity::Error,
          .path = std::string(),
          .message = "use --in-place, --check, --diff, or --output for "
                   "multiple inputs",
        }
      );
      return ctx.exitCode;
    }

    auto process = [&](const SourceFile & source) -> Processed {
      Processed result;
      result.original = originalBytes(source);
      try {
        const auto formatted = formatSource(ctx, source.text, source.displayName);
        if (!formatted.ok) {
          result.error = formatted.error;
          return result;
        }
        result.output =
        finalizeOutput(
          formatted.text,
          ctx.options.lineEnding,
          source.detectedLineEnding,
          source.hasBom
        );
        result.changed = result.output != result.original;
        result.ok = true;
      } catch (const std::exception & error) {
        result.error =
        Diagnostic{
          .severity = Severity::Error,
          .path = source.displayName,
          .message = error.what(),
        };
      }
      return result;
    };

    unsigned jobCount = ctx.cli.jobs;
    if (jobCount == 0) {
      jobCount = std::max(1u, std::thread::hardware_concurrency());
    }
    jobCount =
    std::min<unsigned>(jobCount, static_cast<unsigned>(sources.size()));
    const bool canParallel = jobCount > 1 && sources.size() > 1 &&(ctx.cli.inPlace || ctx.cli.check || ctx.cli.diff) && !ctx.cli.output;

    std::vector<Processed> processed(sources.size());
    if (canParallel) {
      std::atomic<std::size_t> next{0};
      auto worker = [&]() {
        while (true) {
          const std::size_t index = next.fetch_add(1);
          if (index >= sources.size()) {
            break;
          }
          processed[index] = process(sources[index]);
        }
      };
      std::vector<std::thread> threads;
      threads.reserve(jobCount);
      for (unsigned i = 0; i < jobCount; ++i) {
        threads.emplace_back(worker);
      }
      for (auto & thread : threads) {
        thread.join();
      }
    } else {
      for (std::size_t i = 0; i < sources.size(); ++i) {
        processed[i] = process(sources[i]);
      }
    }

    std::size_t changedCount = 0;
    std::size_t unchangedCount = 0;

    for (std::size_t i = 0; i < sources.size(); ++i) {
      auto & source = sources[i];
      auto & result = processed[i];
      ++ctx.stats.filesSeen;

      if (!result.ok) {
        if (result.error) {
          ctx.report(*result.error);
        }
        ++ctx.stats.filesFailed;
        continue;
      }

      if (result.changed) {
        ++changedCount;
        ++ctx.stats.filesChanged;
      } else {
        ++unchangedCount;
        ++ctx.stats.filesUnchanged;
      }

      if (ctx.cli.check || ctx.cli.diff) {
        if (result.changed) {
          if (ctx.cli.diff) {
            *ctx.out <<
            unifiedDiff(
              result.original,
              result.output,
              source.displayName,
              source.displayName,
              ctx.color
            );
          } else if (!ctx.cli.quiet) {
            *ctx.out << "would reformat: " << source.displayName << '\n';
          }
        } else if (ctx.cli.verbose) {
          *ctx.err << "unchanged: " << source.displayName << '\n';
        }
        continue;
      }

      if (ctx.cli.inPlace) {
        if (result.changed) {
          if (!source.path.empty()) {
            if (!writeFileAtomic(source.path, result.output, ctx)) {
              ++ctx.stats.filesFailed;
              continue;
            }
          }
          if (ctx.cli.verbose) {
            *ctx.err << "formatted: " << source.displayName << '\n';
          }
        } else if (ctx.cli.verbose) {
          *ctx.err << "unchanged: " << source.displayName << '\n';
        }
        continue;
      }

      if (ctx.cli.output) {
        if (*ctx.cli.output == "-") {
          *ctx.out << result.output;
        } else {
          std::ofstream file(*ctx.cli.output, std::ios::binary | std::ios::trunc);
          if (!file) {
            ctx.report(
              Diagnostic{
                .severity = Severity::Error,
                .path = *ctx.cli.output,
                .message = "could not open output file",
              }
            );
          } else {
            file.write(
              result.output.data(),
              static_cast<std::streamsize>(result.output.size())
            );
            if (!file) {
              ctx.report(
                Diagnostic{
                  .severity = Severity::Error,
                  .path = *ctx.cli.output,
                  .message = "could not write output file",
                }
              );
            }
          }
        }
        continue;
      }

      *ctx.out << result.output;
    }

    if (
      (ctx.cli.check || ctx.cli.diff) && !ctx.cli.quiet && sources.size() > 1
    ) {
      *ctx.err <<
      plural(
        changedCount,
        "file would be reformatted",
        "files would be reformatted"
      ) <<
      ", " <<
      plural(
        unchangedCount,
        "file already formatted",
        "files already formatted"
      ) <<
      ".\n";
    }

    if (ctx.exitCode == 2) {
      return 2;
    }
    if ((ctx.cli.check || ctx.cli.diff) && changedCount > 0) {
      return 1;
    }
    return 0;
  }
} // namespace cxxfmt
