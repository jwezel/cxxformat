using Out = std::ostream;
typedef std::istream In;

void f(
  Out & outputStream,
  In & inputStream
) {
  if (
    outputStream
      << aVeryLongValueName
  ) {}
  while (
    inputStream
      >> aVeryLongValueName
  ) {}
  int shifted =
    firstVeryLongValueName
    << secondVeryLongValueName;
}

void g() {
  auto & outputStream =
    std::cout;
  if (
    outputStream
      << aVeryLongValueName
  ) {}
  logger
    << "value: "
    << aVeryLongValueName;
}

void h(std::ostream & os) {
  {
    int os =
      firstVeryLongValueName
      << secondVeryLongValueName;
  }
}
