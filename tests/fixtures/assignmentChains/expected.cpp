void f() {
  std::string line = source.substr(
    position,
    newline == std::string::npos?
      std::string::npos:
      newline - position
  );
  result =
    firstVeryLongOperandName
    + secondVeryLongOperandName;
  variableA =
  variableB =
    aLongExpression;
  variableA +=
  variableB =
    aLongExpression;
  static const std::unordered_set<
    std::string_view
  > operators = {"+", "-", "*"};
  auto callback = [
    firstVeryLongName,
    secondVeryLongName
  ](int first, int second) {
    return first + second;
  };
}
