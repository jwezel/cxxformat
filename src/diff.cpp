#include "cxxfmt/diff.hpp"
#include <algorithm>
#include <string>
#include <vector>

namespace cxxfmt {
  namespace {
    struct DiffOp {
      enum class Type { Equal, Delete, Insert };
      Type type;
      std::string line;
    };

    std::vector<std::string> splitLines(std::string_view text) {
      std::vector<std::string> lines;
      std::size_t start = 0;
      while (start < text.size()) {
        const std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) {
          lines.emplace_back(text.substr(start));
          break;
        }
        lines.emplace_back(text.substr(start, end - start));
        start = end + 1;
      }
      return lines;
    }

    std::vector<DiffOp> diffLines(
      const std::vector<std::string>& before,
      const std::vector<std::string>& after
    ) {
      const int n = static_cast<int>(before.size());
      const int m = static_cast<int>(after.size());
      const int max = n + m;
      const int offset = max + 1;

      std::vector<int> v(static_cast<std::size_t>(2 * max + 3), 0);
      std::vector<std::vector<int>> trace;
      trace.reserve(static_cast<std::size_t>(max + 1));

      int finalD = 0;
      bool found = false;

      for (int d = 0; d <= max && !found; ++d) {
        trace.push_back(v);
        for (int k = - d; k <= d; k += 2) {
          int x = 0;
          if (
            k == - d ||
            (
              k != d &&
              v[static_cast<std::size_t>(k - 1 + offset)] <
              v[static_cast<std::size_t>(k + 1 + offset)]
            )
          ) {
            x = v[static_cast<std::size_t>(k + 1 + offset)];
          } else {
            x = v[static_cast<std::size_t>(k - 1 + offset)] + 1;
          }
          int y = x - k;
          while (
            x < n &&
            y < m &&
            before[static_cast<std::size_t>(x)] ==
            after[static_cast<std::size_t>(y)]
          ) {
            ++x;
            ++y;
          }
          v[static_cast<std::size_t>(k + offset)] = x;
          if (x >= n && y >= m) {
            finalD = d;
            found = true;
            break;
          }
        }
      }

      std::vector<DiffOp> reversed;
      int x = n;
      int y = m;

      for (int d = finalD; d > 0; --d) {
        const std::vector<int>& previous = trace[static_cast<std::size_t>(d)];
        const int k = x - y;
        int previousK = 0;
        if (
          k == - d ||
          (
            k != d &&
            previous[static_cast<std::size_t>(k - 1 + offset)] <
            previous[static_cast<std::size_t>(k + 1 + offset)]
          )
        ) {
          previousK = k + 1;
        } else {
          previousK = k - 1;
        }

        const int previousX = previous[static_cast<std::size_t>(previousK + offset)];
        const int previousY = previousX - previousK;

        while (x > previousX && y > previousY) {
          reversed.push_back(
            DiffOp{DiffOp::Type::Equal, before[static_cast<std::size_t>(--x)],}
          );
          --y;
        }

        if (x == previousX) {
          reversed.push_back(
            DiffOp{DiffOp::Type::Insert, after[static_cast<std::size_t>(--y)],}
          );
        } else {
          reversed.push_back(
            DiffOp{DiffOp::Type::Delete, before[static_cast<std::size_t>(--x)],}
          );
        }
      }

      while (x > 0 && y > 0) {
        reversed.push_back(
          DiffOp{DiffOp::Type::Equal, before[static_cast<std::size_t>(--x)],}
        );
        --y;
      }
      while (x > 0) {
        reversed.push_back(
          DiffOp{DiffOp::Type::Delete, before[static_cast<std::size_t>(--x)],}
        );
      }
      while (y > 0) {
        reversed.push_back(
          DiffOp{DiffOp::Type::Insert, after[static_cast<std::size_t>(--y)],}
        );
      }

      std::reverse(reversed.begin(), reversed.end());
      return reversed;
    }

    struct Hunk {
      std::size_t begin;
      std::size_t end;
    };

    std::string coloredLine(
      std::string_view prefix,
      std::string_view text,
      const char * color,
      bool useColor
    ) {
      const bool colored = useColor && color != nullptr && color[0] != '\0';
      std::string out;
      if (colored) {
        out += color;
      }
      out += prefix;
      out += text;
      if (colored) {
        out += "\033[0m";
      }
      out += '\n';
      return out;
    }
  } // namespace

  std::string unifiedDiff(
    std::string_view before,
    std::string_view after,
    std::string_view fromName,
    std::string_view toName,
    bool color
  ) {
    const auto beforeLines = splitLines(before);
    const auto afterLines = splitLines(after);
    const auto ops = diffLines(beforeLines, afterLines);

    bool hasChanges = false;
    for (const auto & op : ops) {
      if (op.type != DiffOp::Type::Equal) {
        hasChanges = true;
        break;
      }
    }
    if (!hasChanges) {
      return {};
    }

    constexpr std::size_t context = 3;
    std::vector<Hunk> hunks;

    for (std::size_t i = 0; i < ops.size();) {
      if (ops[i].type == DiffOp::Type::Equal) {
        ++i;
        continue;
      }

      const std::size_t changeBegin = i;
      std::size_t changeEnd = i;
      while (
        changeEnd < ops.size() && ops[changeEnd].type != DiffOp::Type::Equal
      ) {
        ++changeEnd;
      }

      std::size_t begin = changeBegin > context? changeBegin - context: 0;
      std::size_t end = std::min(ops.size(), changeEnd + context);
      if (!hunks.empty() && begin <= hunks.back().end) {
        hunks.back().end = end;
      } else {
        hunks.push_back(Hunk{begin, end});
      }
      i = changeEnd;
    }

    std::string out;
    out += "--- ";
    out += fromName;
    out += '\n';
    out += "+++ ";
    out += toName;
    out += '\n';

    for (const auto & hunk : hunks) {
      std::size_t aLine = 1;
      std::size_t bLine = 1;
      for (std::size_t i = 0; i < hunk.begin; ++i) {
        if (ops[i].type != DiffOp::Type::Insert) {
          ++aLine;
        }
        if (ops[i].type != DiffOp::Type::Delete) {
          ++bLine;
        }
      }

      std::size_t aCount = 0;
      std::size_t bCount = 0;
      for (std::size_t i = hunk.begin; i < hunk.end; ++i) {
        if (ops[i].type != DiffOp::Type::Insert) {
          ++aCount;
        }
        if (ops[i].type != DiffOp::Type::Delete) {
          ++bCount;
        }
      }

      std::size_t aStart = aLine;
      std::size_t bStart = bLine;
      if (aCount == 0) {
        aStart = aLine > 0? aLine - 1: 0;
      }
      if (bCount == 0) {
        bStart = bLine > 0? bLine - 1: 0;
      }

      const std::string header = "@@ -" + std::to_string(aStart) + "," + std::to_string(aCount) + " +" + std::to_string(bStart) + "," + std::to_string(bCount) + " @@";
      out += coloredLine("", header, "\033[36m", color);

      for (std::size_t i = hunk.begin; i < hunk.end; ++i) {
        const auto & op = ops[i];
        if (op.type == DiffOp::Type::Equal) {
          out += coloredLine(" ", op.line, "", color);
        } else if (op.type == DiffOp::Type::Delete) {
          out += coloredLine("-", op.line, "\033[31m", color);
        } else {
          out += coloredLine("+", op.line, "\033[32m", color);
        }
      }
    }

    return out;
  }
} // namespace cxxfmt
