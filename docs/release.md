# Release and badge checklist

Release tasks and priorities are tracked in [roadmap.md](roadmap.md). Current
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
2. Confirm the license is final. The current project license is MIT.
3. Create the first version tag and GitHub release.
4. Publish the Conan package and verify its Conan Center page.
5. Confirm every repository link points to `jwezel/cxxformat` (README,
   `conanfile.py`, and repository metadata).
6. Upload `docs/assets/social-preview.png` under **Settings -> Social
   preview**. GitHub has no API for this setting.

## Badge snippets

Add these below the introductory paragraph, after the project-status note has
been removed.

```markdown
[![CI](https://github.com/jwezel/cxxformat/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/jwezel/cxxformat/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-lightgray.svg?style=flat-square)](https://opensource.org/licenses/MIT)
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
