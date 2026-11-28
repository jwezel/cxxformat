#include <iostream>

struct Point {
  int x;
  int y;
};

int add(int a, int b) {
  return a + b;
}

int main() {
  Point p{1, 2};
  if (p.x > 0) {
    std::cout << p.x << std::endl;
  } else {
    std::cout << "no" << std::endl;
  }
  return 0;
}
