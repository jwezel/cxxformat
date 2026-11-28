class Object {
  public:
  Object() {}
  ~Object() = default;

  private:
  int status;
};

void function(int status) {
  switch (status) {
    case 0:
    case 1:
    ++status;
    break;

    case 2:
    status = 42;
    break;

    case 3: {
      status = 0;
      break;
    }

    case 4:
    goto error;

    default:
    abort();
  }

  error:
  error(status);
}
