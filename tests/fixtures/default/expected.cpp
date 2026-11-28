struct A {
  A() = default;
  A(const A &) = delete;
  A & operator=(const A &) = default;
};
