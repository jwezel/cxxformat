#include "cxxfmt/parser.hpp"
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <tree_sitter/tree-sitter-cpp.h>

namespace cxxfmt {
  namespace {
    bool findFirstError(TSNode node, ParseError & error) {
      if (ts_node_is_error(node) || ts_node_is_missing(node)) {
        const TSPoint point = ts_node_start_point(node);
        error.byte = ts_node_start_byte(node);
        error.line = static_cast<std::size_t>(point.row) + 1;
        error.column = static_cast<std::size_t>(point.column) + 1;
        error.nodeType = ts_node_type(node);
        return true;
      }

      const std::uint32_t count = ts_node_child_count(node);
      for (std::uint32_t i = 0; i < count; ++i) {
        if (findFirstError(ts_node_child(node, i), error)) {
          return true;
        }
      }
      return false;
    }
  } // namespace

  Parser::Parser() {
    parser_ = ts_parser_new();
    if (parser_ == nullptr) {
      throw std::runtime_error("failed to create tree-sitter parser");
    }
    if (!ts_parser_set_language(parser_, tree_sitter_cpp())) {
      ts_parser_delete(parser_);
      parser_ = nullptr;
      throw std::runtime_error("failed to install tree-sitter C++ grammar");
    }
  }

  Parser::~Parser() {
    reset();
    if (parser_ != nullptr) {
      ts_parser_delete(parser_);
    }
  }

  Parser::Parser(Parser && other) noexcept:
    parser_(other.parser_),
    tree_(other.tree_)
  {
    other.parser_ = nullptr;
    other.tree_ = nullptr;
  }

  Parser & Parser::operator=(Parser && other) noexcept {
    if (this != &other) {
      reset();
      if (parser_ != nullptr) {
        ts_parser_delete(parser_);
      }
      parser_ = other.parser_;
      tree_ = other.tree_;
      other.parser_ = nullptr;
      other.tree_ = nullptr;
    }
    return *this;
  }

  void Parser::reset() noexcept {
    if (tree_ != nullptr) {
      ts_tree_delete(tree_);
      tree_ = nullptr;
    }
  }

  bool Parser::parse(std::string_view source) {
    reset();
    tree_ =
    ts_parser_parse_string(
      parser_,
      nullptr,
      source.data(),
      static_cast<std::uint32_t>(source.size())
    );
    return tree_ != nullptr;
  }

  TSNode Parser::root() const noexcept {
    return tree_ != nullptr? ts_tree_root_node(tree_): TSNode{};
  }

  bool Parser::hasError() const noexcept {
    return tree_ != nullptr && ts_node_has_error(root());
  }

  std::optional<ParseError> Parser::firstError() const {
    if (tree_ == nullptr) {
      return std::nullopt;
    }
    ParseError error;
    if (findFirstError(root(), error)) {
      return error;
    }
    return std::nullopt;
  }

  std::string Parser::sexp() const {
    if (tree_ == nullptr) {
      return {};
    }
    char * text = ts_node_string(root());
    if (text == nullptr) {
      return {};
    }
    std::string result(text);
    std::free(text);
    return result;
  }
} // namespace cxxfmt
