# Continuous integration

The workflow lives in `.github/workflows/ci.yml` and runs on every push and
pull request.

## Matrix

| Platform | Runner | Status |
|---|---|---|
| Linux | `ubuntu-latest` | Tested |
| macOS | `macos-latest` | Tested |
| Windows | not configured | Not tested |

The CI matrix uses the default compiler on each runner. The minimum compiler
versions in the README describe expected support; they are not pinned or tested
individually in CI.

## Steps

1. Check out the repository.
2. Install Python 3.12.
3. Install Conan, Meson, and Ninja with pip. On macOS, install `pkg-config`
   with Homebrew.
4. Detect a Conan profile.
5. Install dependencies:

   ```sh
   conan install . --output-folder=build -s build_type=Release \
     -s compiler.cppstd=23 --build=missing
   ```

6. Configure Meson with the generated Conan native file.
7. Build with `meson compile -C build/meson`.
8. Check source formatting:

   ```sh
   build/meson/src/c++format --check src
   ```

9. Run the test suite:

   ```sh
   meson test -C build/meson --print-errorlogs
   ```

10. Run a smoke test: `build/meson/src/c++format --version`.

## Source formatting gate

CI enforces formatting for `src` only. The same check is available locally:

```sh
make format
```

`make format` runs `c++format -i src` followed by `c++format --check src`.
The repository also provides a pre-commit hook:

```sh
git config core.hooksPath .githooks
```

Headers and tests use `clang-format` but are not checked in CI yet.

## Releases

Pushing a tag matching `v*` runs `.github/workflows/release.yml`. The workflow
builds and uploads:

* `cxxformat-<version>-linux-x86_64.tar.gz`
* `cxxformat-<version>-linux-arm64.tar.gz`
* `cxxformat-<version>-macos-arm64.tar.gz`
* `cxxformat-<version>-macos-x86_64.tar.gz`

Each archive contains the `c++format` binary, `LICENSE`, and `README.md`.
The workflow also uploads a `.sha256` file for each archive.

The workflow can be started manually with a tag input:

```sh
gh workflow run release.yml -f tag=v0.1.0
```

## Warning policy

The build is expected to be warning-free. Conan dependencies are declared with
`include_type: 'system'` so third-party headers do not produce warnings that
are attributed to project code. If you add a dependency, use the same Meson
pattern:

```meson
dep = dependency('name', version: '>=x.y.z', method: 'pkg-config', include_type: 'system')
```

Project warnings must be fixed rather than suppressed.

## Local equivalent

```sh
conan profile detect --force
conan install . --output-folder=build -s build_type=Release \
  -s compiler.cppstd=23 --build=missing
meson setup build/meson \
  --native-file build/build-release/conan/conan_meson_native.ini
meson compile -C build/meson
build/meson/src/c++format --check src
meson test -C build/meson --print-errorlogs
```

The `Makefile` wraps the same sequence with `make configure`, `make build`,
`make test`, and `make format`.

## Known gaps

* No Windows/MSVC job. Windows support is intended but unverified in CI.
* Compiler versions are not pinned in a matrix.
* Headers and tests are not format-checked.
* No Conan package-publishing job. GitHub release archives are built by
  `.github/workflows/release.yml`.
* Badges remain disabled until the first stable release; see
  [release.md](release.md).
