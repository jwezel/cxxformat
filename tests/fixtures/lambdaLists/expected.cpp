void f() {
  auto callback = [
    firstVeryLongName,
    secondVeryLongName,
    thirdVeryLongName
  ](
    int firstVeryLongParameter,
    int secondVeryLongParameter,
    int thirdVeryLongParameter
  ) {
    return
      firstVeryLongParameter
        + secondVeryLongParameter
        + thirdVeryLongParameter;
  };
}
