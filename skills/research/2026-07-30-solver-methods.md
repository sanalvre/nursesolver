# Research: NRP Solution Methods (2020-2026)

Date: 2026-07-30. Prepared to inform the revamped plan.

## Summary

The single most important finding is that the current two-backend plan (HiGHS
MIP as the primary workhorse, CP-SAT second) is strategically backwards for a
project whose goal is to approach published best-known results. HiGHS is the
weak link. The strongest open-source engine is OR-Tools CP-SAT, and the methods
that actually hold best-known values on these benchmarks are matheuristics and
Large Neighborhood Search, not monolithic MIP.

## The benchmark landscape

Three distinct benchmark families get conflated under the "INRC" label, and they
reward different methods:

- **INRC-I (2010)** — the classic single-stage competition.
- **Curtois and Qu instances (2014)**, hosted at schedulingbenchmarks.org — 24
  instances from tiny (2 weeks, 8 nurses, 1 shift) to very large (52 weeks, 150
  nurses, 32 shifts). This set has the cleanest published best-known values,
  lower bounds, and solution files, and is what most modern papers benchmark
  against. This should be the primary target, not "INRC-I" in the abstract.
- **INRC-II (2015, arXiv:1501.04177)** — a genuinely harder multi-stage problem
  with rolling-horizon history. Different objective and evaluation.

## Exact methods (MIP)

- The standard binary formulation is well-trodden and correct, but plain
  branch-and-bound on the LP relaxation is exactly the technique that struggles
  with logic-heavy constraints (consecutive-day counts, forbidden transitions,
  minimum rest).
- On the Curtois set, small and medium instances are provably solved to
  optimality, but usually with column generation or work-pattern enumeration,
  not the naive model. The largest instances remain open (Instance 24:
  best-known 40,680 vs lower bound 33,724).
- Solver strength: Gurobi and CPLEX lead; HiGHS, SCIP, and GLPK are roughly an
  order of magnitude slower on general MIP benchmarks. HiGHS is an excellent LP
  solver and a decent MIP solver for clean numeric MIPs; nurse rostering is
  neither.
- The strongest published result on the Curtois set is not a monolithic MIP: it
  is Burke and Curtois (2014), a branch-and-price plus ejection-chain hybrid
  that outperformed Gurobi on most of the 24 instances.

## Constraint programming (OR-Tools CP-SAT)

- CP-SAT is the strongest open-source scheduling engine available and won gold
  in every category of the MiniZinc Challenge 2024. It is a hybrid: a CDCL SAT
  core, CP propagation over integer and interval variables, and a global simplex
  LP relaxation in one solver. It gives much of what a MIP would, plus SAT-style
  learning that handles logical constraints well.
- High-value modeling primitives:
  - `AddAutomaton` (regular/automaton constraint) is the key primitive for nurse
    rostering. Consecutive-work limits, forbidden shift transitions, min/max
    consecutive same-shift, and no-isolated-shift are all naturally a DFA over
    each nurse's day-by-day shift sequence. One automaton per nurse propagates
    far better than ad-hoc big-M inequalities.
  - Coverage as linear `sum(x) >= demand` with slack variables for soft
    under-coverage.
  - `AddReservoirConstraint` for running balances (contracted hours, INRC-II
    history carry-over).
  - Interval variables are often overkill for the discrete daily grid; plain
    Booleans plus arithmetic are cleaner unless modeling real start times.
- Honest gap: there is no peer-reviewed CP-SAT-on-full-INRC results table.
  Practitioner evidence is strong, but the published best-knowns were set by
  branch-and-price and simulated annealing. Establishing CP-SAT's INRC numbers
  is itself a worthwhile contribution.

## Metaheuristics and hybrids (the record-holders)

- INRC-II best-known: simulated annealing over large neighborhoods (Ceschia and
  Schaerf, Annals of OR 2020). Also strong: rotation-based branch-and-price
  embedded in ALNS (Legrain, Omer, Rosat 2020); hyperheuristics (Kheiri 2021).
- Curtois/INRC-I best-known: Burke and Curtois (2014) branch-and-price plus
  ejection chain. Reinforced by VNS/VDS and matheuristics that use an IP solver
  to search large neighborhoods.
- The unifying pattern, and the most important architectural takeaway: the best
  modern methods are matheuristics / Large Neighborhood Search. Fix most of the
  roster, re-optimize the freed fragment (a subset of nurses or a window of
  days) to optimality with an exact solver, accept or reject, and repeat. This
  is what scales exact-quality to the large instances that no monolithic exact
  solve can touch.

## Recommendation adopted

1. Build the model, parser, objective evaluator, and validator first. The
   validator is ground truth; test it against the published solution files on
   schedulingbenchmarks.org so any roster can be scored independently.
2. Define a single solver-agnostic model and a single penalty/constraint
   evaluator. Constraint semantics are defined once and reused by the validator,
   the heuristic backend, and as a cross-check against the exact backends.
3. Provide multiple backends behind one interface:
   - Local search / LNS in pure C++ (no external dependency): the workhorse for
     large instances and the backend that can be built and tested on any machine
     with only a C++ compiler.
   - CP-SAT (OR-Tools), optional, behind a build flag: the exact backend that
     reaches proven optimality on small and medium instances via per-nurse
     `AddAutomaton`.
   - HiGHS MIP, optional: framed honestly as an open-source MIP reference and
     lower-bound generator, and as an independent cross-check of the model.
4. Sequence CP-SAT before HiGHS in priority; add LNS on top of an exact
   sub-solver for the large instances.
5. INRC-II last, as a separate multi-stage objective reusing the reservoir
   mechanism.

## Expectation setting

Nobody has closed the gap on the largest open instances; those best-knowns came
from tuned metaheuristics with long runtimes. Reproducing the proven-optimal
small and medium instances and getting close on the large ones is a realistic
and defensible target.

## Primary sources

- Curtois benchmark and bounds: https://www.schedulingbenchmarks.org/nrp/ and
  https://www.schedulingbenchmarks.org/nrp/bounds.html
- Burke and Curtois 2014 (branch-and-price plus ejection chain):
  https://www.sciencedirect.com/science/article/abs/pii/S0377221714000605
- Ceschia and Schaerf, INRC-II best-known:
  https://link.springer.com/article/10.1007/s10479-020-03527-6
- Branch-and-price multi-unit NRP (2024), arXiv:2311.05438
- Chvatal-Gomory cuts for NRP (2025): https://www.mdpi.com/2079-8954/13/9/745
- INRC-II problem definition: https://arxiv.org/pdf/1501.04177
- MiniZinc Challenge 2024: https://www.minizinc.org/challenge/2024/results/
- CP-SAT scheduling primitives:
  https://github.com/google/or-tools/blob/stable/ortools/sat/docs/scheduling.md
- CP-SAT Primer: https://d-krupke.github.io/cpsat-primer/
- HiGHS vs commercial gap:
  https://github.com/ERGO-Code/HiGHS/discussions/1683
