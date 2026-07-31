# Changelog

Notable changes to the Nurse Rostering Optimizer project, most recent first.
Dates are in ISO 8601 (YYYY-MM-DD).

## 2026-07-30

- Implemented the dependency-free core and default backend, all built and tested
  with MSVC via CTest (18 test cases, 230 assertions passing):
  - Data model, Curtois text-instance parser, and `.roster` XML parser.
  - Evaluator (single source of truth for hard breaches and soft cost),
    validated against all 24 published best-known solutions: exact soft cost and
    zero hard violations on every one.
  - Validator report and roster export (XML and text grid).
  - Local-search backend: greedy construction, simulated annealing with
    restarts, and variable-neighborhood descent with a block-slide action.
  - Command-line front end (solve, validate, score).
  - Unit, incremental cross-check, regression, and integration tests, with 12
    bundled instances and their best-known solutions as fixtures.
  - CMake build with presets, clang-format and clang-tidy configs, and a
    three-OS GitHub Actions workflow.
- Recorded benchmark results honestly in `benchmarks/results.md`.
- Added decision records under `skills/decisions/`.
- Completed the three research reports and wrote the revamped plan of record
  (`skills/plans/01-revamped-plan.md`). Key corrections: the target benchmark is
  the Curtois and Qu set (schedulingbenchmarks.org), not "INRC-I" with an
  INRC-II file split; the primary solver is a dependency-free pure-C++ local
  search, with CP-SAT and HiGHS as optional backends behind a common interface.
- Verified the instance and solution formats against real downloaded files
  (Instance 1 best-known objective 607).
- Vendored doctest for the test suite.
- Initialized the public repository and pushed the initial README.
- Created the `skills/` documentation folder (plans, research, decisions,
  changelog).
- Preserved the original project plan verbatim at
  `skills/plans/00-original-plan.md`.
- Added `.gitattributes` (LF normalization) and `.gitignore` (C++ build
  artifacts) for repository hygiene.
- Commissioned three research reports to inform a revamp of the plan:
  (1) INRC benchmarks, data formats, and best-known results;
  (2) state-of-the-art NRP solution methods;
  (3) modern C++ build, dependency, and CI tooling.
