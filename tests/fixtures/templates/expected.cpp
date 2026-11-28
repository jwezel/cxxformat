#include <vector>
#include <type_traits>

namespace demo {
  template <typename T, typename U>
  struct Pair {
    T first;
    U second;
  };

  template <typename T>
  concept Integral = std::is_integral_v<T>;

  template <Integral T>
  T twice(T value) requires (sizeof(T) > 1) {
    return value + value;
  }

  template <typename... Ts>
  void variadic(Ts... args) {
    (void) sizeof...(args);
  }
}
