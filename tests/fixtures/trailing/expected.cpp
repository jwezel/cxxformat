auto add(int a, int b) -> int {
  return a + b;
}

void noThrow() noexcept {}

struct B : A {
  void f() override {}
};
