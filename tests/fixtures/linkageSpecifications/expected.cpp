extern "C" int functionWithBody() {
  return 0;
}
extern "C" int declaredFunction();
extern "C" int value;
extern "C" {
  int blockFunction();
}
extern "C" {}
extern "C" PythonppRuntime *pythonppRuntimeCreateWithAVeryLongName(
  void
) {
  try {
    return nullptr;
  } catch (...) {
    return nullptr;
  }
}
