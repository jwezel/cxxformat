bool isSpacedOperator(std::string_view text) {
  static const std::unordered_set<std::string_view> operators = {"+", "-", "*", "/", "%", "=", "==", "!=", "<", ">", "<=", ">=", "&&", "||", "&", "|", "^", "<<", ">>", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "<=>", "and", "or", "not", "bitand", "bitor", "xor", "compl",};
  return operators.contains(text);
}
