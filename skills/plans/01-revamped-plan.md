# Revamped Plan (Plan of Record)

Date: 2026-07-30. Supersedes [`00-original-plan.md`](00-original-plan.md).

This revision is backed by three research reports in
[`../research/`](../research): the benchmark landscape and data formats, the
state of NRP solution methods, and modern C++ build tooling. It keeps the
original project's motivation and hygiene standards, and changes the technical
strategy where the research showed the original assumptions were wrong.

## What changed from the original plan, and why

1. **Target benchmark corrected.** The original plan targeted "INRC-I" and
   assumed a scenario/weekly-data/history file split. That split is INRC-II, not
   INRC-I. INRC-I is single-stage with one self-contained file per instance. The
   modern reference benchmark, with the cleanest published best-known values,
   lower bounds, and solution files, is the Curtois and Qu instance set at
   schedulingbenchmarks.org (instances 1 to 24). That is now the primary target.

2. **Solver strategy corrected.** The original plan made a HiGHS MIP the primary
   workhorse. Research shows this is the weakest strategic choice: HiGHS is
   roughly an order of magnitude slower than commercial MIP, and pure
   LP-relaxation branch-and-bound is precisely the technique that struggles with
   the logic-heavy constraints in rostering. The methods that hold best-known
   results are matheuristics and Large Neighborhood Search, and the strongest
   open-source engine is OR-Tools CP-SAT. The plan is reordered accordingly.

3. **Dependency reality accounted for.** OR-Tools does not package through vcpkg
   or Conan and is hard to build, especially on Windows. HiGHS is easy. The
   architecture therefore keeps all external-solver backends optional and behind
   a common interface, with a dependency-free core and a pure-C++ local-search
   backend that builds and is tested with only a C++ compiler.

## Target problem: the Curtois and Qu NRP

Single-stage nurse rostering over a horizon of whole weeks starting on a Monday.
Day 0 is Monday. Each employee is assigned at most one shift per day.

### Hard constraints

1. At most one shift per employee per day.
2. Shift succession: a shift listed as forbidden after a given shift cannot
   follow it on the next day. The day before and the day after the horizon are
   treated as days off.
3. Maximum number of shifts of each type per employee.
4. Maximum total working minutes per employee.
5. Minimum total working minutes per employee.
6. Maximum consecutive working shifts.
7. Minimum consecutive working shifts before a day off.
8. Minimum consecutive days off before a shift.
9. Maximum weekends worked.
10. Fixed days off: the employee must not be assigned on the listed days.

### Soft constraints (the objective)

- Shift-on request not honored: add the request weight.
- Shift-off request violated: add the request weight.
- Under-coverage: `(requirement - assigned) * weight_under` per day and shift.
- Over-coverage: `(assigned - requirement) * weight_over` per day and shift.

A weekend is worked if there is a shift on its Saturday or its Sunday. For week
`w`, Saturday is day `7*w + 5` and Sunday is day `7*w + 6`.

The objective is the total weighted soft penalty. Feasibility requires zero hard
violations. Ground-truth anchor: the best-known objective for Instance 1 is 607,
and the best-known solution file scores exactly that; this is a regression test.

## Architecture

Library core plus a thin CLI, dependency-free by default, with optional solver
backends behind one interface.

```
nursesolver/
    include/nursesolver/     Public headers, namespaced by directory.
        model.hpp            Problem data structures (Shift, Employee, Cover, Instance).
        roster.hpp           Solution representation (assignment grid).
        parser.hpp           Text-instance and roster-solution parsing.
        evaluator.hpp        Single source of truth for hard violations and soft cost.
        validator.hpp        Feasibility and score report over a roster.
        solver.hpp           Abstract Solver interface and parameters.
        io.hpp               Roster export (text and .roster XML).
    src/                     Implementations and private headers.
        localsearch/         Pure-C++ construction plus simulated annealing / LNS.
    apps/
        main.cpp             CLI: solve an instance, validate a solution, score it.
    tests/
        unit/                Per-constraint and per-module tests.
        regression/          Best-known solution files scored against published values.
        vendor/doctest.h     Vendored test framework (no network needed to build).
    benchmarks/
        results.md           Objective and runtime vs published best-known and lower bound.
    docs/
        problem-formulation.md
        architecture.md
    cmake/                   Package config template and helper modules.
    CMakeLists.txt
    CMakePresets.json
```

Namespaces mirror directories: `nursesolver`, `nursesolver::solve`.

### The evaluator is the single source of truth

Constraint semantics are defined once, in the evaluator. It computes, for a
roster: the count of each hard-constraint violation (feasibility), and the total
soft cost (objective). The validator, the tests, and the local-search backend
all use it. Any external-solver backend re-encodes the same constraints in its
native form and is cross-checked against the evaluator, so two independent
formulations must agree on cost. This prevents constraint logic from drifting
between the search and the scoring.

For the local search, the evaluator supports incremental updates: per-employee
costs recomputed on a single changed day, and coverage counts adjusted for the
affected day and shift. The incremental objective is cross-checked against a
full recomputation in a test.

### Solver backends behind one interface

1. **Local search (pure C++, no dependency): the default and only always-built
   backend.** Greedy construction to a near-feasible roster, then simulated
   annealing over moves (reassign one employee-day, swap two employees on a
   day), minimizing `hard_violations * large_weight + soft_cost`. A solution is
   reported valid only when hard violations reach zero. Simulated annealing over
   large neighborhoods is itself a best-known-setting method for this problem
   family, so this is a genuine solver, not a placeholder. Large Neighborhood
   Search (fix most of the roster, re-optimize a window) is layered on top for
   the larger instances.

2. **CP-SAT (OR-Tools), optional, behind a build flag.** The exact backend.
   Booleans on the day grid, coverage as linear constraints with soft slack, and
   per-employee automaton constraints (`AddAutomaton`) for all sequence rules
   (consecutive shifts, forbidden successions, consecutive days off). Expected to
   reach proven optimality on the small and medium instances and reproduce their
   published optimal values. Not built by default because OR-Tools is heavy and
   hard to build cross-platform.

3. **HiGHS MIP, optional, behind a build flag.** Framed honestly as an
   open-source MIP reference and lower-bound generator and an independent
   cross-check of the model, not as the performance backend.

The LNS driver re-invokes whichever exact backend is available on roster
fragments; with no exact backend built, LNS falls back to re-optimizing
fragments with the local search itself.

## Roadmap

1. Core data model and text-instance parser for the Curtois format.
2. Evaluator (hard violations and soft cost) and validator. Test against the
   best-known solution files: parsed roster must score the published value and
   report feasible.
3. Roster export (text and `.roster` XML) and the CLI.
4. Local-search backend: construction plus simulated annealing. Reach
   feasibility on all instances and approach best-known on the small ones.
5. Large Neighborhood Search on top of the local search for the large instances.
   Record objective, gap to best-known, gap to lower bound, and runtime in
   `benchmarks/results.md`.
6. Optional CP-SAT backend behind a build flag: prove optimality on small and
   medium instances; cross-check its cost against the evaluator.
7. Optional HiGHS backend behind a build flag: independent MIP cross-check and
   lower bounds.
8. Optional: INRC-II multi-stage variant as a separate objective with its own
   scoring and the reservoir mechanism for history carry-over. This is a
   different problem and is out of scope until the single-stage case is solid.

## Testing strategy

- **Unit tests**: each hard constraint and each soft-cost term in isolation, on
  small hand-built rosters with known outcomes. One test per constraint, no
  redundant restatements.
- **Cross-check test**: incremental evaluation equals full evaluation over a
  sequence of random moves.
- **Regression tests**: parse each shipped instance and its best-known solution
  file; the evaluator must report the published objective and zero hard
  violations. This validates parsing, the model, and the cost function together
  against an external reference.
- **Integration test**: run the local search on a small instance under a fixed
  seed and time budget; assert it returns a feasible roster.

Tests use vendored doctest so the suite builds without network access. External
official validators (the Java evaluators, the IHTC C++ checker) are used
out-of-band to confirm the C++ scoring matches the reference implementations.

## Data and reproducibility

Instance files follow the Curtois text format unmodified so results stay
comparable to the literature. The published best-known and lower-bound values,
and the reference solution files, are the correctness oracle. Benchmark runs
record objective, best-known, lower bound, gap, seed, and runtime.

## Hygiene standards

Unchanged from the original plan and applied to this repository from the first
commit: no emojis or decorative Unicode; plain, precise prose; sparse plain
comments; every constraint has a test before it is relied upon; no dead code,
debug prints, or TODO markers on the main branch; imperative commit messages;
documentation kept in sync with tested reality, with no capability claimed
before a passing test demonstrates it.

## Key references

- Curtois and Qu benchmark, bounds, and solutions:
  https://www.schedulingbenchmarks.org/nrp/
- Format and constraint guide:
  https://www.schedulingbenchmarks.org/nrp/instances1_24.html
- Burke and Curtois 2014 (best-known on this set):
  https://www.schedulingbenchmarks.org/papers/new_approaches_to_nurse_rostering_benchmark_instances.pdf
- CP-SAT scheduling primitives:
  https://github.com/google/or-tools/blob/stable/ortools/sat/docs/scheduling.md
- INRC-I (2010) description and data:
  https://patat.cs.kuleuven.be/sites/patat.cs.kuleuven.be/files/inrc1/
- INRC-II (2015) description: https://arxiv.org/pdf/1501.04177
