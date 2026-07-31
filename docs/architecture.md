# Architecture

The project is a library core with a thin command-line front end. The core has
no external dependencies and builds with only a C++20 compiler. Optional
external-solver backends sit behind a common interface and are off by default.

## Modules

- `model.hpp` - plain data structures for an instance: shifts, employees and
  their limits, coverage requirements, and requests.
- `roster.hpp` - the solution representation, a grid of one shift index or
  `kOff` per employee-day. The one-shift-per-day rule holds by construction.
- `parser` - reads the Curtois text instance format and the `.roster` XML
  solution format. No XML library is used; the roster reader is a small tag
  scanner over the fixed element structure.
- `evaluator` - the single definition of the constraint semantics. It reports
  hard-constraint breaches and soft cost for a roster, and exposes a
  per-employee scorer so a search can rescore one employee after a change.
- `validator` - a human-readable report over the evaluator.
- `io` - roster export to `.roster` XML and to a compact text grid.
- `solver.hpp` - the backend interface: read an instance, return a scored
  roster.
- `localsearch` - the default backend, simulated annealing with restarts and a
  variable-neighborhood descent, described below.
- `apps/main.cpp` - the command-line front end (`solve`, `validate`, `score`).

## The evaluator as the single source of truth

Constraint semantics are defined once, in the evaluator. The validator, the
tests, and the local-search backend all score through it, and any external
backend is cross-checked against it. This is why the search and the reported
objective cannot drift apart. The regression test pins the evaluator to the
published best-known values, so a change that breaks the cost function fails the
build.

## Local-search backend

The backend keeps a `SearchState`: the roster plus incrementally maintained
totals. Coverage counts and each employee's hard and soft costs are cached, so
changing one employee-day updates the totals in time proportional to the horizon
rather than rescoring everything. The state's totals are required to equal a
full evaluation of the same roster; a test asserts this over random changes.

The search minimizes `hard_weight * hard_total + soft_cost`, with a large hard
weight so any reduction in infeasibility dominates. A roster is reported as a
solution only when its hard total is zero.

Each restart:

1. builds a roster greedily to meet coverage, avoiding forced days off and not
   pushing an employee past their weekend limit;
2. runs simulated annealing with a reheating temperature schedule over three
   move types: reassign one employee-day, swap two employees on a day, and clear
   a whole weekend (the only move that lowers the worked-weekend count);
3. runs a variable-neighborhood descent that repeatedly applies, for each
   employee, the best single-day change, whole-weekend clear, or one-day block
   slide, until no employee can be improved.

The block-slide action moves a working run by one day without changing its
length. It is what escapes the local optima where trimming a day to open a rest
gap would instead break a working run's minimum length. The global best across
all restarts is returned.

## Optional external backends

The build exposes `NURSESOLVER_ENABLE_CPSAT` and `NURSESOLVER_ENABLE_HIGHS`,
both off by default. They are the planned path to proven optimality on the small
and medium instances (CP-SAT with per-nurse automaton constraints) and to
independent lower bounds (HiGHS MIP). They are optional because OR-Tools in
particular is heavy and hard to build across platforms; the core and the
local-search backend remain buildable with only a compiler. The rationale is in
`skills/`.

## Build and test

CMake 3.24+, target-based. The library, CLI, and tests build from one top-level
project. Tests use a vendored copy of doctest so the suite builds without network
access, and are registered with CTest. The test data directory is passed to the
tests as a compile definition.
