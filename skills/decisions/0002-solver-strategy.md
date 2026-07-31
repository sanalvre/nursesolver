# 0002. Local search now, CP-SAT and HiGHS as optional backends

Date: 2026-07-30. Status: accepted.

## Context

The original plan made a HiGHS MIP the primary workhorse and CP-SAT the second
backend. Research found HiGHS is the weakest strategic choice for this
logic-heavy problem, that CP-SAT is the strongest open-source engine, and that
best-known results are held by matheuristics and Large Neighborhood Search.
Separately, OR-Tools (CP-SAT) does not package through vcpkg or Conan and is hard
to build cross-platform, especially on Windows, while HiGHS is easy. The local
build environment has MSVC and clang but no OR-Tools.

## Decision

- Define one solver interface and one shared evaluator.
- Ship a dependency-free pure-C++ local search as the default and only
  always-built backend, so the project builds and is tested with only a compiler.
- Keep CP-SAT and HiGHS as optional backends behind build flags, off by default.
  CP-SAT (per-nurse automaton constraints) is the path to proven optimality on
  small and medium instances; HiGHS is an independent MIP cross-check and
  lower-bound generator.

## Consequences

- The project is fully buildable and testable today without heavy dependencies.
- The local search is a genuine method but not state-of-the-art. It reaches
  feasibility on the smaller instances and trails best-known on the larger ones,
  as recorded in `benchmarks/results.md`. This is expected and documented.
- Closing the gap and reaching feasibility everywhere is the job of the optional
  CP-SAT backend plus a Large Neighborhood Search layer, which reuse the same
  model and evaluator. This is the documented next step, not a silent gap.
