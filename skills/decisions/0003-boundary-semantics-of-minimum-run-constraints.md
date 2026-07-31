# 0003. Boundary semantics of the minimum-run constraints

Date: 2026-07-30. Status: accepted.

## Context

The minimum-consecutive-working-days and minimum-consecutive-days-off
constraints need a rule for runs that touch the start or end of the horizon. A
run at a boundary may continue outside the horizon, so whether the minimum
applies there is ambiguous from the format guide alone. Getting this wrong makes
feasible rosters look infeasible or the reverse.

## Decision

A working or rest run that touches the first or last day of the horizon is exempt
from its minimum. Maximum-length limits always apply. Interior runs apply both
the minimum and the maximum.

## How it was validated

This was not decided from documentation. The evaluator was run against all 24
published best-known solution files. With the minimum applied to boundary runs,
several best-known solutions scored as infeasible. With boundary runs exempt from
the minimum, all 24 scored feasible and reproduced their published objective
exactly. The regression test enforces this, so the rule cannot silently drift.

## Consequences

- The exemption is encoded in `evaluateEmployee` in `src/evaluator.cpp` and
  documented in `docs/problem-formulation.md`.
- Any future change to run handling is caught by the regression test over the
  shipped solution files.
