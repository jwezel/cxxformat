void f(
  const std::string &name,
  std::string *pointer,
  std::string &&rvalue,
  char **argv,
  char *const *const qualified
) {}

void (*callback)(int) = nullptr;

void (Type::*member)(int) = nullptr;

int Type::*memberPointer = nullptr;

int operator+(int a, int b);

struct A {
  A &operator=(const A &) = default;
  int *operator&();
  int &operator*();
};
