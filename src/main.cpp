#include <iostream>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

#include "cxxfmt/app.hpp"
#include "cxxfmt/cli.hpp"
#include "cxxfmt/context.hpp"

int main(int argc, char * * argv) {
  std::ios::sync_with_stdio(false);
#if defined(_WIN32)
  _setmode(_fileno(stdin), _O_BINARY);
  _setmode(_fileno(stdout), _O_BINARY);
#endif

  cxxfmt::Context ctx;
  ctx.out = &std::cout;
  ctx.err = &std::cerr;

  if (!cxxfmt::parseCli(argc, argv, ctx)) {
    return ctx.exitCode;
  }

  return cxxfmt::run(ctx);
}
