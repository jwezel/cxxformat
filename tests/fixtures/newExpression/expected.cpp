void f() {
  auto p = new (
    buffer,
    alignment
  ) VeryLongTypeName(
    firstArgument,
    secondArgument,
    thirdArgument
  );
  auto q = new VeryLongTypeName{
    firstArgument,
    secondArgument,
    thirdArgument
  };
}
