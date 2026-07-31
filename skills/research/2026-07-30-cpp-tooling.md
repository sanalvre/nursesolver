# Research: C++ Build, Dependency, and CI Tooling (2026)

Date: 2026-07-30. Prepared to inform the revamped plan.

## Summary

The dependency strategy is dominated by one asymmetry: HiGHS packages cleanly
through every major mechanism, but OR-Tools does not package through vcpkg or
Conan at all. OR-Tools therefore drives the whole build strategy, and building
it is hard, especially on Windows. This is the main reason the revamped plan
keeps the exact backends optional and behind a solver interface, with a
dependency-free core and local-search backend as the always-buildable default.

## Dependency management

- **HiGHS** is easy. It is on ConanCenter (`highs`), in vcpkg (`highs`), and
  ships a first-class CMake config (`highs::highs`) with no third-party
  dependencies. Any of vcpkg, Conan, or CMake FetchContent works.
- **OR-Tools** is the hard part in 2026:
  - Not on ConanCenter (no recipe).
  - Not in vcpkg (the port PR, microsoft/vcpkg#42480, was closed unmerged on
    2025-02-25).
  - It bundles a large, version-pinned dependency set (Abseil, Protobuf, the
    COIN-OR stack, HiGHS, SCIP) and is very sensitive to Abseil/Protobuf ABI.
  - Latest stable is v9.15 (2026-01-12).
- Options for OR-Tools, ranked:
  - A. Official prebuilt binary archives plus `find_package(ortools CONFIG)`.
    Google's own recommended path; avoids a 20-40 minute source build. ABI must
    match the compiler/stdlib; Windows archives assume VS2022 and static
    linkage. Do not also pull Abseil/Protobuf from another manager into the same
    target (ODR/symbol clashes).
  - B. Build from source via FetchContent/add_subdirectory with
    `-DBUILD_DEPS=ON`. The only way to guarantee ABI consistency, at the cost of
    a long first build. Use for reproducible release builds.
  - C. System packages. Versions lag; fragile due to Abseil/Protobuf pinning.
- Recommendation adopted: HiGHS via FetchContent or a package manager; OR-Tools
  via prebuilt binaries in normal dev and CI, with an optional from-source
  FetchContent path for reproducibility. Both behind CMake options, both off by
  default so the core always builds with only a compiler.

## Build system (CMake)

- Require CMake 3.24+ as a floor (target 3.25-3.28 for full presets). OR-Tools
  FetchContent needs 3.18+.
- Fully target-based: no global `include_directories`, `add_definitions`, or
  `CMAKE_CXX_FLAGS`. Use `target_*` commands and propagate with
  PUBLIC/PRIVATE/INTERFACE.
- `CMakePresets.json` for configure/build/test presets; Ninja generator where
  available (MSVC generator locally is fine); export `compile_commands.json`.
- Install and export a config package so the library is consumable via
  `find_package(nursesolver CONFIG)`.
- Root `.clang-format` (LLVM or Google base, pinned to c++20) and `.clang-tidy`
  (bugprone, performance, modernize, cppcoreguidelines, readability), enforced
  in CI with `--dry-run --Werror` and `run-clang-tidy`.

## Testing

- Recommendation: doctest, for fastest compile times and trivial CTest
  integration via `doctest_discover_tests`. This matters because translation
  units that include OR-Tools/Abseil already pay a heavy compile tax.
- Catch2 v3 is an equally valid alternative; GoogleTest only if gMock is needed.
- Use CTest via the framework's discovery module; run with
  `ctest --output-on-failure`.

## CI (GitHub Actions)

- The whole game is not rebuilding OR-Tools every run. Prefer prebuilt OR-Tools
  binaries, cached with `actions/cache` keyed on the OR-Tools version (turns a
  20-40 minute build into a ~1 minute download).
- If building from source, build once and cache the installed tree keyed on
  {os, compiler, version, deps-hash}, or publish a prebuilt container to GHCR.
- Use ccache (`hendrikmuhs/ccache-action`) for the project's own code.
- Cache the package manager binaries (vcpkg binary caching / Conan cache).
- Gotchas: 10 GB total cache per repo with LRU eviction; ABI-keyed cache keys
  are mandatory (a GCC-built cache reused on Clang fails to link); Windows needs
  VS2022 and static linkage; set a consistent macOS deployment target and match
  runner arch (macOS runners are arm64).
- Suggested matrix: {ubuntu, macos, windows-2022} x {Debug, Release}, plus one
  sanitizer job and one lint job. Because the exact backends are optional, the
  default CI job builds and tests the dependency-free core and local-search
  backend with no heavy deps.

## Project layout

Pitchfork layout with separated headers:

```
include/nursesolver/   public headers, namespaced by directory
src/                   implementation and private headers
apps/                  thin CLI executable that links the library
tests/                 doctest plus CTest
docs/                  reference documentation
cmake/                 helper modules and package config template
```

- Library core is the product; the CLI is a thin executable that links it.
- Namespaces mirror directories: `nursesolver`, `nursesolver::model`,
  `nursesolver::solve`, etc.
- Include paths always `#include <nursesolver/...>`.

## Local environment on this machine

- CMake 4.2, MSVC (VS2022 BuildTools 14.44), and clang 17 are available. No
  ninja, no vcpkg. This is enough to compile and run tests for the
  dependency-free core and the local-search backend locally. The HiGHS and
  CP-SAT backends are not expected to build here without additional setup, which
  is precisely why they are optional.

## Primary sources

- OR-Tools CMake README:
  https://github.com/google/or-tools/blob/stable/cmake/README.md
- vcpkg OR-Tools PR (closed unmerged):
  https://github.com/microsoft/vcpkg/pull/42480
- HiGHS CMake README:
  https://github.com/ERGO-Code/HiGHS/blob/master/cmake/README.md
- OR-Tools binary install: https://developers.google.com/optimization/install/cpp
- ccache-action: https://github.com/hendrikmuhs/ccache-action
- actions/cache: https://github.com/actions/cache
- Pitchfork layout: https://github.com/vector-of-bool/pitchfork
- cmake_template: https://github.com/cpp-best-practices/cmake_template
