void f() {
  static_assert(
    sizeof(FirstVeryLongTypeName)
      > sizeof(SecondVeryLongTypeName),
    "the first type must be larger than the second type"
  );
}
