template <
  typename FirstVeryLongTypeName,
  typename SecondVeryLongTypeName,
  typename ThirdVeryLongTypeName
>
class Example;

std::map<
  FirstVeryLongTypeName,
  std::vector<SecondVeryLongTypeName>
> makeMap();

void f() {
  std::map<FirstVeryLongTypeName, SecondVeryLongTypeName> value;
}
