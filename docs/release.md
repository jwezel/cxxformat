# Release and badge checklist

Release tasks and priorities are tracked in [ROADMAP.md](../ROADMAP.md). Current
CI coverage is described in [ci.md](ci.md). The v0.1.0 draft is in
[releases/v0.1.0.md](releases/v0.1.0.md).

## Why badges are deferred

The README intentionally has no badges yet. Early in the project, badges tend
to point at placeholder repositories, unpublished Conan packages, or releases
that do not exist. That makes the top of the README noisy and unclear.

Badges should be enabled together with the first stable release, once every
link resolves to real project infrastructure.

## Before enabling badges

1. Confirm CI is green on `main` for every supported platform.
2. Confirm the license is final. The current project license is GPL-2.0-only.
3. Create the first version tag and GitHub release.
4. Publish the Conan package and verify its Conan Center page.
5. Confirm every repository link points to `jwezel/cxxformat` (README,
   `conanfile.py`, and repository metadata).
6. Confirm the social preview is set to `docs/assets/social-preview.png`.
   GitHub has no API for this setting.

## Badge snippets

Add these below the introductory paragraph, after the project-status note has
been removed.

```markdown
[![CI](https://github.com/jwezel/cxxformat/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/jwezel/cxxformat/actions/workflows/ci.yml)
[![License: GPL-2.0-only](https://img.shields.io/badge/License-GPL--2.0--only-blue.svg?style=flat-square)](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html)
[![Latest release](https://img.shields.io/github/v/release/jwezel/cxxformat.svg?style=flat-square&color=b44e88&label=Latest%20release)](https://github.com/jwezel/cxxformat/releases)
[![Conan Center](https://img.shields.io/conan/v/cxxformat?style=flat-square)](https://conan.io/center/)
```

Notes:

* The CI badge includes `?branch=main` so it reflects the default branch.
* The latest-release badge should only be enabled after the first tagged
  GitHub release exists.
* The Conan Center badge should only be enabled after the package is actually
  available there.
* Keep the badge row short. Four badges is already at the upper end of what
  remains readable on GitHub.
* Avoid badges for build services, coverage, or package counts until those
  signals are stable and meaningful.
