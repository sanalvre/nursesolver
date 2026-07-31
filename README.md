# Nurse Rostering Optimizer

A constraint-based scheduling solver for nurse shift assignment, built in C++,
benchmarked against published academic results for the Nurse Rostering Problem.

## Motivation

Nurse scheduling is not a solved administrative task. It is a well-documented
driver of workforce attrition in healthcare, and attrition is expensive.

- Poor scheduling practices are linked to 30.4% of nurse resignations, based on
  industry workforce research (WorldHealth.net, 2026).
- More than half of full-time nurses currently work approximately seven hours of
  unpaid or unplanned overtime per week, largely as a result of understaffed or
  inflexible schedules.
- Each nurse who leaves a role costs an estimated 40,000 to 60,000 USD to
  replace, once recruitment, onboarding, and lost productivity are accounted for.
- Poor scheduling and the resulting overtime burden feed a self-reinforcing
  cycle: understaffing increases overtime, overtime increases burnout, burnout
  increases turnover, and turnover increases understaffing for the staff who
  remain.

Scheduling is difficult to solve well by hand or with simple heuristics because
it is a dense, multi-constraint combinatorial problem, not a simple allocation
problem. A valid schedule must simultaneously satisfy minimum staffing per
shift, required skill mix, minimum rest and maximum consecutive working days,
contracted hours and approved time off, and fairness in the distribution of
undesirable shifts. These constraints interact: a change that satisfies one can
violate another, which is exactly the kind of problem combinatorial optimization
solvers are designed to handle and manual or spreadsheet-based scheduling is
not.

This project treats nurse scheduling as a formal constraint satisfaction and
optimization problem, referred to in the operations research literature as the
Nurse Rostering Problem (NRP).

## Project goals

1. Implement a correct, from-scratch solver for the Nurse Rostering Problem in
   C++.
2. Validate the solver against the Curtois and Qu benchmark instances
   (schedulingbenchmarks.org) and their published best-known values and lower
   bounds.
3. Produce a clean, inspectable codebase suitable for public review, with no
   hidden dependencies on proprietary data or services.
4. Optionally extend to the INRC competition formulations once the single-stage
   case is solved correctly and efficiently.

This is a technical and research project. It is not intended as a commercial
product, and the codebase should be read and evaluated on that basis.

## Problem formulation

The planning horizon is a whole number of weeks starting on a Monday (day 0).
Each employee is assigned at most one shift per day.

Decision variable:

```
x[n][d][s] = 1 if nurse n is assigned to shift s on day d, otherwise 0
```

### Hard constraints (must always hold)

- At most one shift per nurse per day.
- Forbidden shift successions are respected. The day before and the day after
  the horizon are treated as days off.
- Maximum number of shifts of each type per nurse.
- Maximum and minimum total working minutes per nurse.
- Maximum consecutive working shifts, and minimum consecutive working shifts
  before a day off.
- Minimum consecutive days off before a shift.
- Maximum weekends worked per nurse.
- Fixed days off are respected.

### Soft constraints (penalized in the objective, not forbidden)

- Shift-on request not honored adds the request weight.
- Shift-off request violated adds the request weight.
- Under-coverage: `(requirement - assigned) * weight_under` per day and shift.
- Over-coverage: `(assigned - requirement) * weight_over` per day and shift.

A weekend is worked if there is a shift on its Saturday or Sunday. For week `w`,
Saturday is day `7*w + 5` and Sunday is day `7*w + 6`. All penalty weights are
read from the instance file.

### Objective

```
minimize: sum of weighted soft-constraint penalties
subject to: all hard constraints satisfied
```

## Architecture

A library core with a thin command-line front end. The core is dependency-free
and builds with only a C++ compiler. External-solver backends are optional and
sit behind a common interface.

```
nursesolver/
    include/nursesolver/   Public headers (model, roster, parser, evaluator, validator, solver, io).
    src/                   Implementations, including the local-search backend.
    apps/                  Command-line front end.
    tests/                 Unit, regression, and integration tests (vendored doctest).
    benchmarks/            Objective and runtime vs published best-known and lower bound.
    docs/                  Problem formulation and design notes.
    cmake/                 Package config and helper modules.
```

The evaluator is the single source of truth for constraint semantics. It reports
hard-constraint violations (feasibility) and total soft cost (objective). The
validator, the tests, and every solver backend use it, so the search and the
scoring cannot drift apart.

### Solver strategy

Backends implement one interface and read the same parsed model:

1. Local search (pure C++, no external dependency) is the default and always
   built. Greedy construction followed by simulated annealing over reassignment
   and swap moves, with Large Neighborhood Search on top for large instances.
2. CP-SAT (OR-Tools) is an optional exact backend behind a build flag, using
   per-nurse automaton constraints for the sequence rules. It is intended to
   reach proven optimality on the small and medium instances.
3. HiGHS is an optional MIP backend behind a build flag, used as an independent
   cross-check and lower-bound generator.

The rationale for this ordering, and the research behind it, is in
[`skills/`](skills).

### Validation strategy

- Unit tests confirm each hard and soft constraint in isolation on small
  hand-built cases.
- A cross-check test confirms incremental evaluation matches full evaluation.
- Regression tests parse each shipped instance and its best-known solution file
  and confirm the evaluator reports the published objective with zero hard
  violations. This judges correctness against an external reference rather than
  self-reported metrics.

### Data format

Input and output follow the Curtois text and `.roster` conventions so benchmark
instances are used unmodified and results stay comparable to the literature.

## Repository hygiene standards

This repository is public and held to normal open-source engineering standards:

- No emojis, decorative Unicode, or informal language in code, comments, commit
  messages, or documentation.
- All public functions and classes are documented with a brief description of
  purpose, inputs, and outputs. Comments are sparse and plain.
- Consistent formatting enforced via `clang-format`, with the configuration
  checked into the repository.
- Every constraint implementation has a corresponding unit test before it is
  relied upon.
- No commented-out dead code, debug print statements, or TODO markers on the
  main branch.
- Commit messages follow a consistent imperative style.
- The README and docs are kept in sync with the actual state of the code. Claims
  about what the solver does are not made until the corresponding test exists and
  passes.

## Roadmap

1. Core data model and text-instance parser.
2. Evaluator and validator, tested against the best-known solution files.
3. Roster export and command-line front end.
4. Local-search backend: feasibility on all instances, near best-known on small.
5. Large Neighborhood Search for the large instances; record results.
6. Optional CP-SAT backend behind a build flag.
7. Optional HiGHS backend behind a build flag.
8. Optional: INRC competition formulations.

The full plan, the research behind it, and the changelog are in
[`skills/`](skills).

## References

- Curtois, T., Qu, R. Nurse rostering benchmark instances.
  https://www.schedulingbenchmarks.org/nrp/
- Burke, E. K., Curtois, T. New approaches to nurse rostering benchmark
  instances. European Journal of Operational Research, 237(1), 2014.
- Haspeslagh, S., De Causmaecker, P., Schaerf, A., Stolevik, M. First
  International Nurse Rostering Competition (INRC-I), 2010.
- Ceschia, S., Dang, N. T. T., De Causmaecker, P., Haspeslagh, S., Schaerf, A.
  Second International Nurse Rostering Competition (INRC-II), 2015. arXiv:1501.04177.
- Google OR-Tools CP-SAT solver. https://developers.google.com/optimization/cp
- HiGHS. https://highs.dev

## License

To be determined by the repository owner prior to publishing. A permissive
license (MIT or Apache 2.0) is recommended for a public research and
learning-oriented codebase.
