# Changelog

Notable changes to the Nurse Rostering Optimizer project, most recent first.
Dates are in ISO 8601 (YYYY-MM-DD).

## 2026-07-30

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
