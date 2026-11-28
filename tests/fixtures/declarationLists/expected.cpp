typedef FirstVeryLongTypeName
  FirstAlias,
  SecondAlias,
  ThirdAlias;

class Container {
  int
    firstVeryLongMember,
    secondVeryLongMember,
    thirdVeryLongMember;
};

void f() {
  for (
    int
      firstVeryLongCounter = 0,
      secondVeryLongCounter = 0;
    firstVeryLongCounter < 10;
    ++firstVeryLongCounter
  ) {}
  if (
    int
      firstVeryLongValue = g(),
      secondVeryLongValue = h();
    firstVeryLongValue
      < secondVeryLongValue
  ) {}
}
