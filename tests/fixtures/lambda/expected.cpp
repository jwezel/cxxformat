void f() {
  run(
    [](int x) {
      return x + 1;
    }
  );
  auto g = [](int x) mutable noexcept -> int {
    return x;
  };
}
