# Formatter for C++ source

This project is about a formatter utility that formats C++ code according to the rules of https://structured-indentation.org.

The following formatting parameters provide finer control of the format:

- maximum line length (-m / --max-line-length)
- number of lines between different kinds of top-level definitions (-g / --group-separation)
- number of additional lines between `class` and `struct` definitions (-s / --struct-separation / --class-separation)
- indentation width (-t / --indent-width)

According to the rules, the colon introducing a class/struct initializer list is similar to the role of colon in `python`.

Command line parameters should be gathered using the `clipp` package (https://github.com/muellan/clipp), which is available
via `conan`.

Implementation uses `tree-sitter-cpp` for parsing and Glaze for YAML configuration. The configuration file is
`c++format.yaml` (or `.yml`); CLI options override configuration values.
