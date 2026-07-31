# Original Plan (Preserved Verbatim)

> This is the original project plan as it existed before the research-backed
> revamp. It is preserved here unchanged for historical reference. The current
> plan of record is [`01-revamped-plan.md`](01-revamped-plan.md).
>
> Preserved: 2026-07-30.

---

# Nurse Rostering Optimizer

A constraint-based scheduling solver for nurse shift assignment, built in C++, benchmarked against published academic results from the International Nurse Rostering Competition (INRC).

## Motivation

Nurse scheduling is not a solved administrative task. It is a well-documented driver of workforce attrition in healthcare, and attrition is expensive.

- Poor scheduling practices are linked to 30.4% of nurse resignations, based on industry workforce research (WorldHealth.net, 2026).
- More than half of full-time nurses currently work approximately seven hours of unpaid or unplanned overtime per week, largely as a result of understaffed or inflexible schedules.
- Each nurse who leaves a role costs an estimated 40,000 to 60,000 USD to replace, once recruitment, onboarding, and lost productivity are accounted for.
- Poor scheduling and the resulting overtime burden feed a self-reinforcing cycle: understaffing increases overtime, overtime increases burnout, burnout increases turnover, and turnover increases understaffing for the staff who remain.

Scheduling is difficult to solve well by hand or with simple heuristics because it is a dense, multi-constraint combinatorial problem, not a simple allocation problem. A valid schedule must simultaneously satisfy:

- Legally mandated minimum staffing ratios per shift and per unit
- Required skill and certification mix per shift (for example, minimum number of RNs present)
- Minimum rest periods between shifts and maximum consecutive working days, typically set by labor law or union contract
- Nurse-specific contracted hours, availability, and approved time off
- Fluctuating patient census and acuity, which changes staffing demand day to day
- Fairness in the distribution of undesirable shifts (nights, weekends, holidays) across the staff pool

These constraints interact. A change that satisfies one constraint can violate another, which is exactly the kind of problem combinatorial optimization solvers are designed to handle and manual or spreadsheet-based scheduling is not.

This project treats nurse scheduling as a formal constraint satisfaction and optimization problem, referred to in the operations research literature as the Nurse Rostering Problem (NRP).

## Project Goals

1. Implement a correct, from-scratch solver for the Nurse Rostering Problem in C++.
2. Validate the solver against the First International Nurse Rostering Competition (INRC-I) benchmark instances and published best-known results.
3. Produce a clean, inspectable codebase suitable for public review, with no hidden dependencies on proprietary data or services.
4. Optionally extend to the INRC-II multi-stage formulation once the single-stage case is solved correctly and efficiently.

This is a technical and research project. It is not intended as a commercial product, and the codebase should be read and evaluated on that basis.

## Problem Formulation

### Decision Variable

```
x[n][d][s] = 1 if nurse n is assigned to shift s on day d, otherwise 0
```

### Hard Constraints (must always hold)

- Minimum staffing level and required skill mix are met for every shift
- A nurse is assigned to at most one shift per day
- Minimum rest time between consecutive shifts is respected
- Maximum consecutive working days is not exceeded
- Contracted hours (minimum and maximum) are respected over the planning horizon
- Only nurses holding the required certification are assigned to shifts that require it

### Soft Constraints (penalized in the objective, not forbidden)

- Requested days off are honored where possible
- Unpopular shifts (nights, weekends) are distributed fairly across staff
- Isolated single shifts surrounded by days off are avoided
- Understaffing beyond the hard minimum is penalized proportionally

### Objective

```
minimize: sum of (penalty_weight_i * violation_amount_i) over all soft constraints
subject to: all hard constraints satisfied
```

## Technical Architecture

### High-level components

```
nurse-rostering-optimizer/
    src/
        core/
            model.hpp / model.cpp        Problem data structures (Nurse, Shift, Roster, Constraint)
            parser.hpp / parser.cpp      INRC scenario/history/weekdata file parsing
            solver_highs.hpp / .cpp      MIP formulation using HiGHS
            solver_cpsat.hpp / .cpp      Constraint programming formulation using OR-Tools CP-SAT
            objective.hpp / .cpp         Soft constraint penalty computation
            validator.hpp / .cpp         Post-solve feasibility and score verification
        io/
            output_writer.hpp / .cpp     Roster export (CSV, INRC solution format)
    tests/
        unit/                           Unit tests per constraint type
        instances/                      INRC-I benchmark instance files
        regression/                     Known-answer tests against published best solutions
    benchmarks/
        results.md                      Solver performance and score vs. published best-known results
    docs/
        problem-formulation.md          Full mathematical formulation
        architecture.md                 Design decisions and module boundaries
    CMakeLists.txt
    README.md
    LICENSE
```

### Solver strategy

Two independent solver backends are implemented against the same problem model, to compare formulation approaches on identical input:

1. **MIP formulation (HiGHS)** — the problem is expressed as a mixed-integer linear program: binary decision variables, linear hard constraints, and a linear objective combining weighted soft-constraint penalties. HiGHS is used as the underlying solver via its C++ API.

2. **Constraint programming formulation (OR-Tools CP-SAT)** — the same problem is expressed using CP-SAT's native constraint primitives (interval constraints for shift patterns, cumulative constraints for staffing minimums), which tend to express scheduling-style rules more directly than pure linear formulations.

Both backends read the same parsed problem model and write to the same output and validation format, so their results, runtimes, and objective scores can be compared directly.

### Validation strategy

Correctness is validated in two stages:

1. **Unit tests** confirm that each individual hard and soft constraint is enforced or penalized correctly in isolation, using small hand-constructed test cases with known correct output.
2. **Regression tests against INRC-I instances** confirm that the solver reproduces or approaches the published best-known objective scores for the standard competition benchmark instances, which allows solution quality to be judged against an external, independent reference rather than self-reported metrics.

### Data format

Input and output formats follow the INRC-I file conventions (scenario file, weekly demand file, nurse history file) so that benchmark instances can be used unmodified and results remain comparable to published literature.

## Repository Hygiene Standards

This repository is intended to be public and held to normal open-source engineering standards:

- No emojis, decorative Unicode, or informal language in code, comments, commit messages, or documentation.
- All public functions and classes are documented with a brief description of purpose, inputs, and outputs.
- Consistent formatting enforced via `clang-format`, with the configuration checked into the repository.
- Every constraint implementation has a corresponding unit test before being merged.
- No commented-out dead code, debug print statements, or TODO markers left in code merged to the main branch; use issue tracking instead.
- Commit messages follow a consistent imperative style (for example, "Add rest-period constraint validation", not "fixed stuff").
- The README and docs are kept in sync with the actual state of the code. Claims about what the solver does or has validated are not made until the corresponding test exists and passes.

## Roadmap

1. Define core data model and INRC-I file parser.
2. Implement hard constraints only, HiGHS backend, validate feasibility on smallest INRC-I instance.
3. Add soft constraints and objective function, validate score against published best-known result on the same instance.
4. Scale to full INRC-I instance set, record runtime and score in `benchmarks/results.md`.
5. Implement CP-SAT backend against the same problem model, compare against the HiGHS backend.
6. Optional: extend to INRC-II multi-stage formulation with rolling history data.

## References

- Haspeslagh, S., De Causmaecker, P., Schaerf, A., Stolevik, M. First International Nurse Rostering Competition (INRC-I), 2010.
- Ceschia, S., Dang, N. T. T., De Causmaecker, P., Haspeslagh, S., Schaerf, A. Second International Nurse Rostering Competition (INRC-II), Problem Description and Rules, 2015. Available at arXiv:1501.04177.
- HiGHS: high performance serial and parallel solver for large scale sparse linear optimization problems. https://highs.dev
- Google OR-Tools CP-SAT Solver. https://developers.google.com/optimization/cp

## License

To be determined by the repository owner prior to publishing. A permissive license (MIT or Apache 2.0) is recommended for a public research/learning-oriented codebase.
