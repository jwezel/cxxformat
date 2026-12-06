# Contributing

## Build

```sh
conan profile detect --force
conan install . --output-folder=build -s build_type=Release \
  -s compiler.cppstd=23 --build=missing
meson setup build/meson \
  --native-file build/build-release/conan/conan_meson_native.ini
meson compile -C build/meson
meson test -C build/meson --print-errorlogs
```

or:

```sh
make configure
make build
make test
```

## Before committing

Format the project sources before every commit:

```sh
make format
```

This runs `c++format -i src` followed by `c++format --check src`. The
repository also provides a pre-commit hook:

```sh
git config core.hooksPath .githooks
```

The hook refuses the commit when `src` is not formatted. CI runs the same
check.

## Developer documentation

* [Architecture](docs/architecture.md) - module layout and data flow.
* [Formatter internals](docs/internals.md) - token model and extension points.
* [Design and decisions](DESIGN.md) - architecture and rationale for formatting choices.
* [Testing](docs/testing.md) - unit tests and golden fixtures.
* [Continuous integration](docs/ci.md) - CI matrix, warnings, and known gaps.
* [Roadmap](ROADMAP.md) - deferred work and priorities.
* [Memory](MEMORY.md) - learned limitations and workarounds.
* [Release checklist](docs/release.md) - badges and publishing prerequisites.

## Code style

* Use PascalCase for top-level types and free functions. Existing free functions
  are being migrated; new top-level free functions should use PascalCase.
* Use lower camel case for class/struct members and local variables.
* Use snake_case for file names.
* Preprocessor constants may use `SCREAMING_SNAKE_CASE`.
* Keep two-space indentation and a 128-column limit in the project's own code.
* Format `src` with `c++format` via `make format`. Headers and tests use
  `clang-format` (see `.clang-format`) until `c++format` can parse those files
  reliably. CI currently checks `src` only.
* Keep the build warning-free. Conan dependencies use `include_type: 'system'`
  so third-party headers do not produce project warnings; new dependencies
  should follow the same pattern.
* Prefer explicit, readable code over clever abstractions.
* Avoid `= {}` default arguments in project code; the current tree-sitter-cpp
  grammar rejects them. Use `= ""` or `= Type{}` instead.

## Formatting changes

Formatting is opinionated. A change to the formatter should include:

1. A fixture under `tests/fixtures/<name>/` with `input.cpp` and `expected.cpp`.
2. A unit test when the change affects parsing, configuration, or CLI behavior.
3. An idempotence check (the fixture runner does this automatically).
4. A note in `docs/style.md` when the rule is user-visible.

Run the complete suite with:

```sh
meson test -C build/meson --print-errorlogs
```

## Commit messages

Use [Conventional Commits](https://www.conventionalcommits.org/) for new
commits:

```text
type(scope): summary
```

Allowed types:

* `feat` — new behavior
* `fix` — bug fix
* `docs` — documentation only
* `style` — formatting or whitespace only
* `refactor` — code change that neither fixes a bug nor adds behavior
* `perf` — performance improvement
* `test` — test changes
* `build` — build system or dependency changes
* `ci` — CI configuration changes
* `chore` — maintenance work
* `revert` — revert a previous commit

Use a short lowercase scope when it helps, for example `formatter`, `cli`,
`config`, `build`, `docs`, or `tests`. Write the summary in the imperative
mood, keep it lowercase, and omit the trailing period.

Examples:

```text
feat(formatter): keep namespace contents unindented
fix(cli): reject --output together with --check
style: format sources with c++format
docs: adopt conventional commits
```

For a breaking change, add `!` after the type or scope and explain it in a
`BREAKING CHANGE:` footer.

## Pull requests

* Keep changes focused.
* Update `README.md` and `docs/` when behavior or options change.
* Do not commit build artifacts.
