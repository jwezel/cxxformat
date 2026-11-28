// leading comment
#include <vector> // include comment

struct Foo {
  // trailing struct
  int x; // member
  /* block */
  int y;
};

int f() {
  // body comment
  int a = 1; // trailing
  return a; /* end */
}
