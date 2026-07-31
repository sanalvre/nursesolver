# Benchmark Results

This records the local-search backend's results on the bundled Curtois and Qu
instances, against the published best-known objective values. It is updated as
the solver changes. Results are reported honestly, including where the solver
does not reach feasibility or trails the best-known by a wide margin.

## Method

- Backend: the default pure-C++ local search (simulated annealing with restarts
  and variable-neighborhood descent).
- One run per instance, seed 1, time limit 10 seconds, on a Windows laptop.
- Best known values are from schedulingbenchmarks.org. The gap is
  `(this solver - best known) / best known` for feasible results.
- Every "feasible" result below is confirmed by the evaluator, which is itself
  pinned to the published best-known solution files by the regression test.

## Results (seed 1, 10 s per instance)

| Instance | Nurses | Days | Shifts | Best known | This solver | Feasible | Gap |
|---|---|---|---|---|---|---|---|
| 1 | 8 | 14 | 1 | 607 | 712 | yes | 17.3% |
| 2 | 14 | 14 | 2 | 828 | 1043 | yes | 26.0% |
| 3 | 20 | 14 | 3 | 1001 | 1228 | yes | 22.7% |
| 4 | 10 | 28 | 2 | 1716 | 2162 | yes | 26.0% |
| 5 | 16 | 28 | 2 | 1143 | infeasible | no | n/a |
| 6 | 18 | 28 | 3 | 1950 | infeasible | no | n/a |
| 7 | 20 | 28 | 3 | 1056 | 1821 | yes | 72.4% |
| 8 | 30 | 28 | 4 | 1308 | infeasible | no | n/a |
| 9 | 36 | 28 | 4 | 439 | 781 | yes | 77.9% |
| 10 | 40 | 28 | 5 | 4631 | 6550 | yes | 41.4% |
| 11 | 50 | 28 | 6 | 3443 | 6780 | yes | 96.9% |
| 12 | 60 | 28 | 10 | 4040 | infeasible | no | n/a |

For infeasible runs the solver returns its lowest-infeasibility roster; the
residual hard breach in those cases is small (single digits), concentrated in the
coupled minimum-consecutive-rest and maximum-consecutive-work rules.

## Reading these numbers

The local search reaches feasibility on the sprint instances and several medium
ones, and lands within roughly 17 to 26 percent of best-known on the small
instances. On the larger medium instances it either leaves a small residual
infeasibility or trails best-known by a wide margin. Results also vary with the
seed and time budget; longer budgets and more restarts improve them.

This matches expectations set out in the research (`skills/research`). A
from-scratch simulated-annealing solver is a genuine but not state-of-the-art
method for this problem. The published best-known values on this set were set by
branch-and-price with ejection chains and by large-neighborhood simulated
annealing over much longer runtimes. Closing the gap, and reaching feasibility
reliably on every instance, is what the planned CP-SAT backend (proven optimality
on small and medium instances) and the Large Neighborhood Search layer are for.
Those are optional backends behind build flags and are the documented next step.

## Reproducing

```
cmake --preset default
cmake --build --preset default
./build/nursesolver solve tests/data/instances/Instance1.txt --seed 1 --time 10
```
