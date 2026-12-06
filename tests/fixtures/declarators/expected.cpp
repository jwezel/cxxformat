void f(
  const std::string &name,
  std::string *pointer,
  std::string &&rvalue,
  char **argv,
  char *const *const qualified
) {}

void g(
  int *,
  int *const,
  int &,
  int &&,
  void (*)(int),
  int (*)(int)
);

void (*callback)(int) = nullptr;

void (Type::*member)(int) = nullptr;

int Type::*memberPointer = nullptr;

int operator+(int a, int b);

void *operator new[](std::size_t);

void operator delete[](void *) noexcept;

A operator co_await();

A operator""_suffix(const char *, std::size_t);

bool operator not();

bool operator and(bool, bool);

struct A {
  A &operator=(const A &) = default;
  int *operator&();
  int &operator*();
};
