# Configuration

`c++format` reads YAML. The default file names are:

* `c++format.yaml` (preferred)
* `c++format.yml`

The names follow the command name, `c++format`. The formatter searches the current directory and its parents, stopping at the repository root (the nearest directory containing `.git`) or the filesystem root. Use `--config FILE` to select a file explicitly, or `--no-config` to ignore configuration.

Configuration keys use lower camel case. TOML is not supported; `--config` rejects `.toml` files with a clear error.

## Schema

### `format`

| Key | Type | Default | Description |
|---|---|---|---|
| `maxLineLength` | integer | `80` | Maximum output line length. Valid range: 20–500. |
| `indentWidth` | integer | `2` | Spaces per indentation level. Valid range: 1–16. |
| `groupSeparation` | integer | `1` | Blank lines between different kinds of top-level definitions. Valid range: 0–10. |
| `structSeparation` | integer | `1` | Additional blank lines between class/struct groups. Valid range: 0–10. |
| `lineEnding` | string | `preserve` | `preserve`, `lf`, or `crlf`. Line-ending conversion applies to the whole file, including raw string literals. |

### `files`

| Key | Type | Default | Description |
|---|---|---|---|
| `include` | list of globs | common C++ extensions | Files discovered inside directories must match one of these patterns. An explicitly empty list is an error. |
| `exclude` | list of globs | `.git/**`, `build/**`, `cmake-build-*/**`, `third_party/**` | Matching files are skipped during directory discovery. Explicit file arguments are still formatted. |

Globs support `*`, `?`, `**`, and character classes. A pattern without `/` matches the file name; a pattern containing `/` matches the path relative to the directory being walked.

## Example

```yaml
format:
  maxLineLength: 80
  indentWidth: 2
  groupSeparation: 1
  structSeparation: 1
  lineEnding: preserve

files:
  include:
    - "*.h"
    - "*.hh"
    - "*.hpp"
    - "*.hxx"
    - "*.c"
    - "*.cc"
    - "*.cpp"
    - "*.cxx"
    - "*.ipp"
    - "*.tpp"
    - "*.ixx"
    - "*.cppm"
  exclude:
    - ".git/**"
    - "build/**"
    - "cmake-build-*/**"
    - "third_party/**"
```

Quote patterns that begin with `*` or `?`; YAML otherwise treats `*` as an alias marker.

## Precedence

1. Built-in defaults
2. YAML configuration
3. Command-line options

For example:

```sh
c++format -t 4 --config custom.yaml --dump-config
```

The effective `indentWidth` is `4`, even if the YAML file specifies another value. `--dump-config` prints the merged result as YAML, including a generated header comment. Comments from the source file are not preserved.

## Validation

The formatter reports all configuration errors it can find and exits with status `2`. Examples:

* unknown keys,
* wrong scalar types,
* out-of-range numbers,
* an invalid `lineEnding`,
* an empty `files.include`.

YAML tabs are invalid for indentation. Use spaces.
