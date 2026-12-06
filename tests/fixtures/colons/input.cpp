struct Attribute : Expr {
};

enum class Kind : unsigned char {
  first,
  second,
};

class Base {
public:
  int value;
private:
  int other;
};

struct Flags {
  unsigned value : 3;
};

Widget::Widget(int width) : width_(width) {}

void f() {
  for (auto & value : values) {
  }
  auto result = condition ? first : second;
  switch (value) {
  case 1:
    break;
  default:
    break;
  }
}
