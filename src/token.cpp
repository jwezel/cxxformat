#include "cxxfmt/token.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace cxxfmt {
  namespace {
    bool isOpaqueType(std::string_view type) {
      return
        type == "comment" ||
        type == "string_literal" ||
        type == "raw_string_literal" ||
        type == "char_literal" ||
        type == "concatenated_string" ||
        type == "system_lib_string" ||
        type.starts_with("preproc");
    }

    bool isStringType(std::string_view type) {
      return
        type == "string_literal" ||
        type == "raw_string_literal" ||
        type == "concatenated_string" ||
        type == "system_lib_string";
    }

    bool isKeyword(std::string_view text) {
      static const std::unordered_set<std::string_view> keywords = {"alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class", "co_await", "co_return", "co_yield", "compl", "concept", "const", "consteval", "constexpr", "constinit", "const_cast", "continue", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq", "final", "override", "import", "module", "transaction_safe", "transaction_safe_dynamic",};
      return keywords.contains(text);
    }

    bool isOperatorText(std::string_view text) {
      static const std::unordered_set<std::string_view> operators = {"+", "-", "*", "/", "%", "=", "==", "!=", "<", ">", "<=", ">=", "&&", "||", "&", "|", "^", "~", "!", "<<", ">>", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--", "->*", "->", ".", "::", ",", ";", "?", ":", "...",};
      return operators.contains(text);
    }

    TokenKind classifyLeaf(std::string_view type, std::string_view text) {
      if (type == "comment") {
        return
          text.starts_with("//")?
            TokenKind::LineComment:
            TokenKind::BlockComment;
      }
      if (type.starts_with("preproc")) {
        return TokenKind::Preprocessor;
      }
      if (isStringType(type)) {
        return TokenKind::String;
      }
      if (type == "char_literal") {
        return TokenKind::Character;
      }
      if (type == "number_literal") {
        return TokenKind::Number;
      }
      if (
        type == "identifier" ||
        type == "field_identifier" ||
        type == "type_identifier" ||
        type == "namespace_identifier" ||
        type == "statement_identifier" ||
        type == "destructor_name"
      ) {
        return TokenKind::Identifier;
      }
      if (isKeyword(text)) {
        return TokenKind::Keyword;
      }
      if (isOperatorText(text)) {
        return TokenKind::Operator;
      }
      return TokenKind::Other;
    }

    std::string_view nodeText(TSNode node, std::string_view source) {
      const std::uint32_t begin = ts_node_start_byte(node);
      const std::uint32_t end = ts_node_end_byte(node);
      if (begin > source.size() || end > source.size() || begin > end) {
        return {};
      }
      return source.substr(begin, end - begin);
    }

    void collectTokens(
      TSNode node,
      std::string_view source,
      std::vector<Token>& tokens
    ) {
      const std::uint32_t begin = ts_node_start_byte(node);
      const std::uint32_t end = ts_node_end_byte(node);
      if (begin == end) {
        return;
      }

      const std::string_view type = ts_node_type(node);
      if (isOpaqueType(type)) {
        const std::string_view text = nodeText(node, source);
        const TSPoint point = ts_node_start_point(node);
        tokens.push_back(
          Token{
            .kind = classifyLeaf(type, text),
            .text = text,
            .begin = begin,
            .end = end,
            .line = static_cast<std::uint32_t>(point.row) + 1,
            .column = static_cast<std::uint32_t>(point.column) + 1,
          }
        );
        return;
      }

      const std::uint32_t childCount = ts_node_child_count(node);
      if (childCount == 0) {
        const std::string_view text = nodeText(node, source);
        const TSPoint point = ts_node_start_point(node);
        tokens.push_back(
          Token{
            .kind = classifyLeaf(type, text),
            .text = text,
            .begin = begin,
            .end = end,
            .line = static_cast<std::uint32_t>(point.row) + 1,
            .column = static_cast<std::uint32_t>(point.column) + 1,
          }
        );
        return;
      }

      for (std::uint32_t i = 0; i < childCount; ++i) {
        collectTokens(ts_node_child(node, i), source, tokens);
      }
    }

    class FlagMarker {
    public:
      FlagMarker(std::span<const Token> tokens, std::string_view source):
        tokens_(tokens),
        source_(source),
        flags_(tokens.size(), 0)
      {
        for (std::size_t i = 0; i < tokens_.size(); ++i) {
          indexByBegin_[tokens_[i].begin] = i;
        }
      }

      void markNode(TSNode node, std::uint32_t flag) {
        const std::uint32_t begin = ts_node_start_byte(node);
        const std::uint32_t end = ts_node_end_byte(node);
        auto it = indexByBegin_.find(begin);
        if (it == indexByBegin_.end()) {
          return;
        }
        for (std::size_t i = it->second; i < tokens_.size(); ++i) {
          if (tokens_[i].begin >= end) {
            break;
          }
          flags_[i] |= flag;
        }
      }

      void markDirectChildren(
        TSNode node,
        std::string_view text,
        std::uint32_t flag
      ) {
        const std::uint32_t count = ts_node_child_count(node);
        for (std::uint32_t i = 0; i < count; ++i) {
          const TSNode child = ts_node_child(node, i);
          if (nodeText(child, source_) == text) {
            markNode(child, flag);
          }
        }
      }

      void inspect(TSNode node) {
        const std::string_view type = ts_node_type(node);

        if (type == "conditional_expression") {
          markDirectChildren(node, "?", TokenFlagTernaryQuestion);
          markDirectChildren(node, ":", TokenFlagTernaryColon);
        } else if (type == "pointer_expression") {
          markDirectChildren(node, "*", TokenFlagUnaryPrefix);
          markDirectChildren(node, "&", TokenFlagUnaryPrefix);
          markDirectChildren(node, "&&", TokenFlagUnaryPrefix);
        } else if (
          type == "pointer_declarator" || type == "reference_declarator"
        ) {
          markDirectChildren(node, "*", TokenFlagDeclaratorOp);
          markDirectChildren(node, "&", TokenFlagDeclaratorOp);
          markDirectChildren(node, "&&", TokenFlagDeclaratorOp);
        } else if (
          type == "template_argument_list" || type == "template_parameter_list"
        ) {
          markDirectChildren(node, "<", TokenFlagTemplateAngle);
          markDirectChildren(node, ">", TokenFlagTemplateAngle);
        } else if (
          type == "range_based_for_statement" || type == "for_range_loop"
        ) {
          markDirectChildren(
            node,
            ":",
            TokenFlagRangeColon | TokenFlagSpacedColon
          );
        } else if (type == "field_initializer_list") {
          markDirectChildren(node, ":", TokenFlagInitColon);
        } else if (type == "base_class_clause" || type == "enum_specifier") {
          markDirectChildren(node, ":", TokenFlagSpacedColon);
        } else if (type == "bitfield_clause") {
          markDirectChildren(
            node,
            ":",
            TokenFlagBitfieldColon | TokenFlagSpacedColon
          );
        } else if (
          type == "case_statement" ||
          type == "labeled_statement" ||
          type == "access_specifier"
        ) {
          markDirectChildren(node, ":", TokenFlagLabelColon);
        } else if (type == "trailing_return_type") {
          markDirectChildren(node, "->", TokenFlagTrailingArrow);
        } else if (type == "operator_name") {
          markNode(node, TokenFlagOperatorName);
        } else if (type == "update_expression") {
          const std::uint32_t count = ts_node_child_count(node);
          for (std::uint32_t i = 0; i < count; ++i) {
            const TSNode child = ts_node_child(node, i);
            const std::string_view childText = nodeText(child, source_);
            if (childText == "++" || childText == "--") {
              const std::uint32_t argBegin = ts_node_start_byte(ts_node_child_by_field_name(node, "argument", 8));
              const std::uint32_t opBegin = ts_node_start_byte(child);
              markNode(
                child,
                opBegin < argBegin?
                  TokenFlagUnaryPrefix:
                  TokenFlagUnaryPostfix
              );
            }
          }
        }

        const std::uint32_t count = ts_node_child_count(node);
        for (std::uint32_t i = 0; i < count; ++i) {
          inspect(ts_node_child(node, i));
        }
      }

      void apply(std::vector<Token>& tokens) const {
        for (std::size_t i = 0; i < tokens.size() && i < flags_.size(); ++i) {
          tokens[i].flags |= flags_[i];
        }
      }

    private:
      std::span<const Token> tokens_;
      std::string_view source_;
      std::unordered_map<std::uint32_t, std::size_t> indexByBegin_;
      std::vector<std::uint32_t> flags_;
    };
  } // namespace

  TokenStream TokenStream::build(TSNode root, std::string_view source) {
    TokenStream stream;
    stream.source_ = source;
    collectTokens(root, source, stream.tokens_);

    std::sort(
      stream.tokens_.begin(),
      stream.tokens_.end(),
      [](const Token & lhs, const Token & rhs) {
        if (lhs.begin != rhs.begin) {
          return lhs.begin < rhs.begin;
        }
        return lhs.end < rhs.end;
      }
    );

    stream.tokens_.erase(
      std::unique(
        stream.tokens_.begin(),
        stream.tokens_.end(),
        [](const Token & lhs, const Token & rhs) {
          return lhs.begin == rhs.begin && lhs.end == rhs.end;
        }
      ),
      stream.tokens_.end()
    );

    FlagMarker marker(stream.tokens_, source);
    marker.inspect(root);
    marker.apply(stream.tokens_);
    return stream;
  }

  std::span<const Token> TokenStream::tokensIn(TSNode node) const {
    const std::uint32_t begin = ts_node_start_byte(node);
    const std::uint32_t end = ts_node_end_byte(node);

    auto first = std::lower_bound(
      tokens_.begin(),
      tokens_.end(),
      begin,
      [](const Token & token, std::uint32_t offset) {
        return token.begin < offset;
      }
    );
    auto last = first;
    while (last != tokens_.end() && last->begin < end) {
      ++last;
    }
    return std::span<const Token>(first, last);
  }
} // namespace cxxfmt
