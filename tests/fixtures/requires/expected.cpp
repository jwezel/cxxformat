template <typename T>
concept C = requires (
  T t
) {
  {t.foo()} -> std::same_as<int>;
  typename T::type;
};
