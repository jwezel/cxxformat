# Testing

The project has two test suites: doctest unit tests and golden-file fixture
tests.

## Running tests

```sh
meson test -C build/meson --print-errorlogs
```

The Meson suite runs:

* `unit` - the doctest executable,
* `fixtures` - `tests/run_fixtures.py`.

You can run one suite by name:

```sh
meson test -C build/meson unit --print-errorlogs
meson test -C build/meson fixtures --print-errorlogs
```

## Unit tests

Unit tests live in `tests/unit/` and use doctest:

| File | Focus |
|---|---|
| `test_main.cpp` | doctest main. |
| `test_options.cpp` | Defaults and option handling. |
| `test_cli.cpp` | Command-line parsing and validation. |
| `test_config.cpp` | YAML configuration and merging. |
| `test_formatter.cpp` | Formatting behavior, token preservation, idempotence. |
| `test_diff.cpp` | Unified diff output. |
| `test_filesystem.cpp` | Discovery and glob matching. |

The formatter tests compare exact output for representative snippets. Several
tests also compare the token texts of the input and output:

```cpp
CHECK(tokenTexts(input) == tokenTexts(result.text));
```

Use this pattern when a change moves tokens between lines. It catches dropped
or duplicated tokens.

## Fixtures

Each fixture is a directory under `tests/fixtures/`:

```text
tests/fixtures/<name>/
  input.cpp       # required
  expected.cpp    # required
  args.txt        # optional shell-quoted arguments
```

`args.txt` is split with `shlex` and applied to every mode, for example:

```text
-m 60
```

The fixture runner always passes `--no-config`, so repository configuration
does not affect fixtures.

## What the runner checks

For every fixture, `tests/run_fixtures.py` verifies:

1. formatting `input.cpp` produces exactly `expected.cpp`,
2. formatting the result a second time through `--stdin` is idempotent,
3. `--check` exits `0` when `input.cpp` equals `expected.cpp` and `1`
   otherwise,
4. `-i` on a temporary copy produces `expected.cpp`.

Any mismatch prints a unified diff and the failing fixture name.

## Adding a fixture

1. Create `tests/fixtures/<name>/input.cpp`.
2. Add `args.txt` if the fixture needs a non-default line length or other
   option.
3. Format the input with the same arguments and save the result:

   ```sh
   ./build/meson/src/c++format --no-config -m 60 \
     tests/fixtures/<name>/input.cpp > tests/fixtures/<name>/expected.cpp
   ```

   Use the arguments from `args.txt` when they differ from the default.

4. Inspect `expected.cpp` before committing it. The fixture test only proves
   the formatter is consistent, not that the output is desirable.
5. Run the fixture suite.

If a fixture contains a new comma-list context, also add it to the token
preservation test in `test_formatter.cpp`, or add a dedicated test with the
same input/output token comparison.

## Debugging a failure

* Re-run the formatter on the fixture input and compare with the expected file.
* Use `--dump-ast` to inspect the tree-sitter shape.
* Use `--dump-tokens` to inspect token kinds and flags.
* Narrow the line length with `-m` to make a context break.
* Check idempotence separately with `--stdin`:

  ```sh
  ./build/meson/src/c++format --no-config -m 60 \
    tests/fixtures/<name>/input.cpp \
    | ./build/meson/src/c++format --no-config -m 60 --stdin
  ```

A second pass that differs from the first usually means a formatter branch
depends on original whitespace instead of token or node structure.

## Formatting checks

Source formatting is separate from the test suite. See [ci.md](ci.md) and
[CONTRIBUTING.md](../CONTRIBUTING.md) for the `make format` and pre-commit
workflow.
