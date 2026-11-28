#include <vector>
#include <string>

enum class Color { red, green, blue };

class Widget : public Base, private Other {
  public:
  Widget(int w, int h): width_(w), height_(h) {}
  void draw() const;

  private:
  int width_;
  int height_;
};

void Widget::draw() const {
  for (int i = 0; i < 10; ++i) {
    if (i % 2 == 0) {
      continue;
    } else if (i == 7) {
      break;
    } else {
      width_ += i;
    }
  }

  switch (width_) {
    case 1:
    width_ = 2;
    break;

    default:
    width_ = 0;
    break;
  }

  auto lambda = [this](int x) {
    return x + width_;
  };
  std::vector<int> values{1, 2, 3};
  for (auto & value : values) {
    value += lambda(1);
  }
}

template <typename T>
T maxValue(T a, T b) {
  return a > b? a: b;
}
