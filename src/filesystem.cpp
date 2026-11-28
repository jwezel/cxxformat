#include "cxxfmt/filesystem.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <system_error>
#include "cxxfmt/context.hpp"

#if defined(_WIN32)
#include <io.h>
#include <process.h>
#else
#include <unistd.h>
#endif

namespace cxxfmt {
  namespace {
    std::string normalizePath(std::string_view path) {
      std::string out;
      out.reserve(path.size());
      for (char ch : path) {
        out.push_back(ch == '\\'? '/': ch);
      }
      while (out.starts_with("./")) {
        out.erase(0, 2);
      }
      return out;
    }

    bool matchClass(std::string_view pattern, std::size_t & pi, char value) {
      bool negate = false;
      if (pi < pattern.size() &&(pattern[pi] == '!' || pattern[pi] == '^')) {
        negate = true;
        ++pi;
      }

      bool matched = false;
      bool first = true;
      while (pi < pattern.size() &&(pattern[pi] != ']' || first)) {
        first = false;
        char low = pattern[pi];
        if (low == '\\' && pi + 1 < pattern.size()) {
          low = pattern[++pi];
        }
        ++pi;
        char high = low;
        if (
          pi + 1 < pattern.size() &&
          pattern[pi] == '-' &&
          pattern[pi + 1] != ']'
        ) {
          ++pi;
          high = pattern[pi];
          if (high == '\\' && pi + 1 < pattern.size()) {
            high = pattern[++pi];
          }
          ++pi;
        }
        if (value >= low && value <= high) {
          matched = true;
        }
      }
      if (pi < pattern.size() && pattern[pi] == ']') {
        ++pi;
      }
      return negate? !matched: matched;
    }

    bool globMatchImpl(
      std::string_view pattern,
      std::size_t pi,
      std::string_view path,
      std::size_t si
    ) {
      while (pi < pattern.size()) {
        if (pattern[pi] == '*') {
          const bool doubleStar = pi + 1 < pattern.size() && pattern[pi + 1] == '*';
          if (doubleStar) {
            while (pi < pattern.size() && pattern[pi] == '*') {
              ++pi;
            }
            if (pi < pattern.size() && pattern[pi] == '/') {
              ++pi;
              if (globMatchImpl(pattern, pi, path, si)) {
                return true;
              }
              for (std::size_t i = si; i < path.size(); ++i) {
                if (path[i] == '/' && globMatchImpl(pattern, pi, path, i + 1)) {
                  return true;
                }
              }
              return false;
            }
            for (std::size_t i = si; i <= path.size(); ++i) {
              if (globMatchImpl(pattern, pi, path, i)) {
                return true;
              }
            }
            return false;
          }

          ++pi;
          for (std::size_t i = si; i <= path.size(); ++i) {
            if (i > si && path[i - 1] == '/') {
              break;
            }
            if (globMatchImpl(pattern, pi, path, i)) {
              return true;
            }
          }
          return false;
        }

        if (si >= path.size()) {
          return false;
        }

        if (pattern[pi] == '?') {
          if (path[si] == '/') {
            return false;
          }
          ++pi;
          ++si;
          continue;
        }

        if (pattern[pi] == '[') {
          if (path[si] == '/') {
            return false;
          }
          std::size_t classPi = pi + 1;
          if (!matchClass(pattern, classPi, path[si])) {
            return false;
          }
          pi = classPi;
          ++si;
          continue;
        }

        char expected = pattern[pi];
        if (expected == '\\' && pi + 1 < pattern.size()) {
          expected = pattern[++pi];
        }
        if (expected != path[si]) {
          return false;
        }
        ++pi;
        ++si;
      }
      return si == path.size();
    }

    bool matchesPattern(std::string_view pattern, std::string_view path) {
      const std::string normalizedPattern = normalizePath(pattern);
      const std::string normalizedPath = normalizePath(path);
      pattern = normalizedPattern;
      path = normalizedPath;

      if (!pattern.contains('/')) {
        const auto slash = path.rfind('/');
        if (slash != std::string_view::npos) {
          path = path.substr(slash + 1);
        }
      }

      return globMatchImpl(pattern, 0, path, 0);
    }

    std::string relativeString(
      const std::filesystem::path & root,
      const std::filesystem::path & file
    ) {
      std::error_code ec;
      const auto relative = std::filesystem::relative(file, root, ec);
      if (ec) {
        return file.generic_string();
      }
      return relative.generic_string();
    }

    void reportIoError(
      Context & ctx,
      const std::filesystem::path & path,
      std::string message
    ) {
      ctx.report(
        Diagnostic{
          .severity = Severity::Error,
          .path = path.string(),
          .message = std::move(message),
        }
      );
    }
  } // namespace

  bool globMatch(std::string_view pattern, std::string_view path) {
    return matchesPattern(pattern, path);
  }

  bool matchesAny(
    const std::vector<std::string>& patterns,
    std::string_view path
  ) {
    return
      std::any_of(
        patterns.begin(),
        patterns.end(),
        [&](const std::string & pattern) {
          return matchesPattern(pattern, path);
        }
      );
  }

  bool isCxxSourcePath(const std::filesystem::path & path) {
    static const std::set<std::string> extensions = {".h", ".hh", ".hpp", ".hxx", ".c", ".cc", ".cpp", ".cxx", ".ipp", ".tpp", ".ixx", ".cppm",};
    return extensions.contains(path.extension().string());
  }

  bool collectInputs(
    const std::vector<std::filesystem::path>& requested,
    const Options & options,
    bool recursive,
    bool followSymlinks,
    std::vector<std::filesystem::path>& out,
    Context & ctx
  ) {
    std::error_code ec;
    bool ok = true;

    for (const auto & requestedPath : requested) {
      const auto status = std::filesystem::status(requestedPath, ec);
      if (ec) {
        reportIoError(ctx, requestedPath, "could not access path");
        ok = false;
        ec.clear();
        continue;
      }

      if (std::filesystem::is_regular_file(status)) {
        out.push_back(requestedPath);
        continue;
      }

      if (!std::filesystem::is_directory(status)) {
        reportIoError(ctx, requestedPath, "not a file or directory");
        ok = false;
        continue;
      }

      if (!recursive) {
        std::filesystem::directory_iterator iterator(requestedPath, ec);
        if (ec) {
          reportIoError(ctx, requestedPath, "could not read directory");
          ok = false;
          ec.clear();
          continue;
        }
        for (const auto & entry : iterator) {
          if (!entry.is_regular_file(ec) || ec) {
            ec.clear();
            continue;
          }
          const auto relative = relativeString(requestedPath, entry.path());
          if (matchesAny(options.exclude, relative)) {
            continue;
          }
          if (!matchesAny(options.include, relative)) {
            continue;
          }
          out.push_back(entry.path());
        }
        continue;
      }

      auto iteratorOptions = std::filesystem::directory_options::skip_permission_denied;
      if (followSymlinks) {
        iteratorOptions |=
        std::filesystem::directory_options::follow_directory_symlink;
      }

      std::filesystem::recursive_directory_iterator iterator(
        requestedPath,
        iteratorOptions,
        ec
      );
      if (ec) {
        reportIoError(ctx, requestedPath, "could not read directory");
        ok = false;
        ec.clear();
        continue;
      }

      for (const auto & entry : iterator) {
        if (ec) {
          reportIoError(ctx, entry.path(), "could not read directory");
          ok = false;
          ec.clear();
          continue;
        }

        if (!followSymlinks && entry.is_symlink()) {
          if (entry.is_directory(ec)) {
            iterator.disable_recursion_pending();
          }
          ec.clear();
          continue;
        }

        if (!entry.is_regular_file(ec) || ec) {
          ec.clear();
          continue;
        }

        const auto relative = relativeString(requestedPath, entry.path());
        if (matchesAny(options.exclude, relative)) {
          continue;
        }
        if (!matchesAny(options.include, relative)) {
          continue;
        }
        out.push_back(entry.path());
      }
    }

    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return ok;
  }

  bool writeFileAtomic(
    const std::filesystem::path & path,
    std::string_view text,
    Context & ctx
  ) {
    std::error_code ec;
    const auto permissions = std::filesystem::status(path, ec).permissions();
    ec.clear();

    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
#if defined(_WIN32)
  const auto pid = static_cast<long long>(_getpid());
#else
  const auto pid = static_cast<long long>(getpid());
#endif

    auto temporary = path;
    temporary +=
    ".cxxfmt.tmp." + std::to_string(pid) + "." + std::to_string(stamp);

    {
      std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
      if (!file) {
        reportIoError(ctx, path, "could not create temporary file");
        return false;
      }
      file.write(text.data(), static_cast<std::streamsize>(text.size()));
      if (!file) {
        reportIoError(ctx, path, "could not write temporary file");
        std::filesystem::remove(temporary, ec);
        return false;
      }
    }

    if (permissions != std::filesystem::perms::unknown) {
      std::filesystem::permissions(temporary, permissions, ec);
      ec.clear();
    }

#if defined(_WIN32)
  std::filesystem::remove(path, ec);
  ec.clear();
#endif

    std::filesystem::rename(temporary, path, ec);
    if (ec) {
      std::filesystem::remove(temporary, ec);
      reportIoError(ctx, path, "could not replace file");
      return false;
    }

    return true;
  }

  bool stdoutIsTty() {
#if defined(_WIN32)
  return _isatty(_fileno(stdout)) != 0;
#else
  return isatty(fileno(stdout)) != 0;
#endif
  }

  bool stderrIsTty() {
#if defined(_WIN32)
  return _isatty(_fileno(stderr)) != 0;
#else
  return isatty(fileno(stderr)) != 0;
#endif
  }
} // namespace cxxfmt
