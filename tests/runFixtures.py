#!/usr/bin/env python3
"""Golden-file and idempotence tests for c++format."""

from __future__ import annotations

import difflib
import pathlib
import shutil
import shlex
import subprocess
import sys
import tempfile


def run(binary: str, args: list[str], inputText: str | None = None):
    return subprocess.run(
        [binary, *args],
        input=inputText,
        text=True,
        capture_output=True,
        check=False,
    )


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: runFixtures.py <c++format> <source-root>", file=sys.stderr)
        return 2

    binary = str(pathlib.Path(sys.argv[1]).resolve())
    root = pathlib.Path(sys.argv[2]).resolve()
    fixtures = root / "tests" / "fixtures"

    failures: list[str] = []
    count = 0

    for directory in sorted(path for path in fixtures.iterdir() if path.is_dir()):
        inputFile = directory / "input.cpp"
        expectedFile = directory / "expected.cpp"
        if not inputFile.exists() or not expectedFile.exists():
            continue

        count += 1
        expected = expectedFile.read_text()

        args = ["--no-config"]
        argsFile = directory / "args.txt"
        if argsFile.exists():
            args.extend(shlex.split(argsFile.read_text()))

        result = run(binary, [*args, str(inputFile)])
        if result.returncode != 0:
            failures.append(
                f"{directory.name}: formatter exited {result.returncode}\n"
                f"{result.stderr}"
            )
            continue

        if result.stdout != expected:
            diff = "".join(
                difflib.unified_diff(
                    expected.splitlines(keepends=True),
                    result.stdout.splitlines(keepends=True),
                    fromfile=f"{directory.name}/expected.cpp",
                    tofile=f"{directory.name}/actual.cpp",
                )
            )
            failures.append(f"{directory.name}: output mismatch\n{diff}")
            continue

        second = run(binary, ["--no-config", "--stdin"], result.stdout)
        if second.returncode != 0:
            failures.append(
                f"{directory.name}: second pass exited {second.returncode}\n"
                f"{second.stderr}"
            )
        elif second.stdout != result.stdout:
            failures.append(
                f"{directory.name}: formatting is not idempotent"
            )

        expected_exit = 0 if inputFile.read_text() == expected else 1
        checked = run(binary, ["--no-config", "--check", str(inputFile)])
        if checked.returncode != expected_exit:
            failures.append(
                f"{directory.name}: --check exited {checked.returncode}, "
                f"expected {expected_exit}"
            )

        with tempfile.TemporaryDirectory() as temporary:
            copy = pathlib.Path(temporary) / "input.cpp"
            shutil.copyfile(inputFile, copy)
            inplace = run(binary, ["--no-config", "-i", str(copy)])
            if inplace.returncode != 0:
                failures.append(
                    f"{directory.name}: in-place exited {inplace.returncode}"
                )
            elif copy.read_text() != expected:
                failures.append(
                    f"{directory.name}: in-place output does not match expected"
                )

    if failures:
        print("\n\n".join(failures), file=sys.stderr)
        print(f"{len(failures)} of {count} fixtures failed", file=sys.stderr)
        return 1

    print(f"{count} fixtures passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
