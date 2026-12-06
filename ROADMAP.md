# Roadmap

Priorities are relative and may change:

* **P0** - next up; needed for the current milestone.
* **P1** - important; planned but not blocking.
* **P2** - later; accepted but low urgency.

## Completed

* [x] (P0) Pre-operator lines for ordinary binary chains, with stream chains as an exception.
* [x] (P0) Assignment context formatting and chained-assignment alignment.
* [x] (P0) Structural breaks take priority over operator breaks.
* [x] (P0) Multiple-declarator and structured-binding lists.
* [x] (P0) Template parameter and argument lists.
* [x] (P0) Lambda capture and parameter lists.
* [x] (P0) `static_assert` arguments.
* [x] (P0) Attribute arguments and attribute declarations.
* [x] (P0) `requires` parameters and requirement sequences.
* [x] (P0) `new` placement and constructor/initializer arguments.
* [x] (P0) `for`/`if` initializer and condition handling.
* [x] (P0) Warning-free build with system includes for dependencies.
* [x] (P0) Source formatting gate (`make format`, pre-commit hook, CI).
* [x] (P0) Developer topic documentation.
* [x] (P0) Rename the project to `cxxformat` and update repository metadata.
* [x] (P0) Repository links and platform-status documentation.

## Deferred by design

* [ ] (P2) `asm` operand lists.
* [ ] (P2) Comma-operator expressions.

These are preserved as-is for now. Adding them should not change the general
comma-list contract in [DESIGN.md](DESIGN.md).

## Known gaps

* [ ] (P1) Break long range-`for` headers. Classic `for` headers break into
  sections; range-`for` headers currently use the raw header text.
* [ ] (P1) Add a Windows/MSVC CI job. Windows support is intended but
  unverified.
* [ ] (P2) Format-check headers and tests in CI. They currently use
  `clang-format` but are not checked.
* [ ] (P2) Pin compiler versions in the CI matrix instead of relying on runner
  defaults.

## Not implemented yet

* [ ] (P2) `--line-ranges`.
* [ ] (P2) Include sorting.
* [ ] (P2) Gitignore-aware discovery.

## Major version work

- [ ] (P2) Replace or augment `tree-sitter-cpp` with libclang/LibTooling in a
  future major release.
  - Goal: reliable C++ parsing and type-aware decisions such as stream
    insertion/extraction detection.
  - Keep tree-sitter as the default for standalone files and incomplete source.
  - Prototype an optional semantic backend when `compile_commands.json` is
    available.
  - Define a parser abstraction before switching frontends.
  - Evaluate error recovery, inactive preprocessor branches, packaging size,
    startup cost, and license compatibility.
- [ ] (P2) Normalize top-level free function names to PascalCase per
  `AGENTS.md`, while keeping class/struct members in lower camel case.

## Release

* [x] (P1) Confirm CI is green on every supported platform.
* [x] (P1) Build Linux and macOS release archives.
* [x] (P1) Publish the Homebrew tap.
* [x] (P1) Create the first version tag and GitHub release.
* [ ] (P1) Publish the Conan package and verify its Conan Center page.
* [ ] (P2) Enable README badges.

See [docs/release.md](docs/release.md) for the badge prerequisites and snippets. The
v0.1.0 release-note draft lives in [docs/releases/v0.1.0.md](docs/releases/v0.1.0.md).
