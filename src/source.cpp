#include "cxxfmt/source.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include "cxxfmt/context.hpp"

namespace cxxfmt {
  namespace {
    bool startsWithBom(std::string_view text) {
      return
        text.size() >= 3 &&
        static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF;
    }

    LineEnding detectLineEnding(std::string_view text) {
      std::size_t crlf = 0;
      std::size_t lf = 0;
      for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
          if (i > 0 && text[i - 1] == '\r') {
            ++crlf;
          } else {
            ++lf;
          }
        }
      }
      return crlf > 0 && crlf >= lf? LineEnding::Crlf: LineEnding::Lf;
    }

    std::string normalizeToLf(std::string text) {
      std::string out;
      out.reserve(text.size());
      for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
          if (i + 1 < text.size() && text[i + 1] == '\n') {
            ++i;
          }
          out.push_back('\n');
        } else {
          out.push_back(text[i]);
        }
      }
      return out;
    }
  } // namespace

  bool readSourceFile(
    const std::filesystem::path & path,
    SourceFile & source,
    Context & ctx
  ) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
      ctx.report(
        Diagnostic{
          .severity = Severity::Error,
          .path = path.string(),
          .message = "could not open file",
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
          .message = "could not read file",
        }
      );
      return false;
    }

    source.path = path;
    source.displayName = path.string();
    source.text = buffer.str();
    source.fromStdin = false;
    source.hasBom = startsWithBom(source.text);
    if (source.hasBom) {
      source.text.erase(0, 3);
    }
    source.detectedLineEnding = detectLineEnding(source.text);
    return true;
  }

  bool readStdinSource(SourceFile & source, Context & ctx) {
    std::ostringstream buffer;
    buffer << std::cin.rdbuf();
    if (std::cin.bad()) {
      ctx.report(
        Diagnostic{
          .severity = Severity::Error,
          .path = "<stdin>",
          .message = "could not read standard input",
        }
      );
      return false;
    }

    source.path.clear();
    source.displayName = ctx.cli.stdinFilename.value_or("<stdin>");
    source.text = buffer.str();
    source.fromStdin = true;
    source.hasBom = startsWithBom(source.text);
    if (source.hasBom) {
      source.text.erase(0, 3);
    }
    source.detectedLineEnding = detectLineEnding(source.text);
    return true;
  }

  std::string finalizeOutput(
    std::string text,
    LineEnding requested,
    LineEnding detected,
    bool addBom
  ) {
    text = normalizeToLf(std::move(text));

    while (!text.empty() && text.back() == '\n') {
      text.pop_back();
    }
    if (!text.empty()) {
      text.push_back('\n');
    }

    LineEnding target = requested;
    if (target == LineEnding::Preserve) {
      target = detected;
    }

    if (target == LineEnding::Crlf) {
      std::string out;
      out.reserve(text.size() + text.size() / 16);
      for (char ch : text) {
        if (ch == '\n') {
          out.append("\r\n");
        } else {
          out.push_back(ch);
        }
      }
      text = std::move(out);
    }

    if (addBom) {
      text.insert(0, "\xEF\xBB\xBF");
    }

    return text;
  }

  std::size_t lineFromOffset(
    std::string_view text,
    std::size_t offset
  ) noexcept {
    offset = std::min(offset, text.size());
    std::size_t line = 1;
    for (std::size_t i = 0; i < offset; ++i) {
      if (text[i] == '\n') {
        ++line;
      }
    }
    return line;
  }

  std::size_t columnFromOffset(
    std::string_view text,
    std::size_t offset
  ) noexcept {
    offset = std::min(offset, text.size());
    std::size_t column = 1;
    for (std::size_t i = 0; i < offset; ++i) {
      if (text[i] == '\n') {
        column = 1;
      } else {
        ++column;
      }
    }
    return column;
  }
} // namespace cxxfmt
