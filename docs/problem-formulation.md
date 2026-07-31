# Problem Formulation

This document states the Nurse Rostering Problem as implemented, following the
Curtois and Qu instance format (schedulingbenchmarks.org). It is the reference
the code is written against; the evaluator in `src/evaluator.cpp` is the
authoritative implementation.

## Horizon and assignment

The planning horizon is a whole number of days starting on a Monday, so day
index `d = 0` is a Monday and `d % 7` gives the weekday. Each employee is
assigned at most one shift on each day. The decision is:

```
x[n][d][s] = 1 if nurse n works shift s on day d, else 0
```

with the implicit rule that `sum over s of x[n][d][s] <= 1`. The code represents
this directly as a grid holding one shift index or `kOff` per employee-day, so
the one-shift-per-day rule holds by construction.

## Hard constraints

A roster is feasible only if all of the following hold. Amounts in parentheses
are the breach magnitudes the evaluator reports; all are zero for a feasible
roster.

1. At most one shift per employee per day.
2. Forbidden shift succession: if shift `s` lists shift `t` as a forbidden
   follower, then `t` may not be worked on the day after `s`. The day before and
   the day after the horizon are treated as days off (count of violating
   adjacent pairs).
3. Maximum shifts of each type per employee (sum of the excess over the cap).
4. Maximum total working minutes per employee (excess minutes).
5. Minimum total working minutes per employee (shortfall minutes).
6. Maximum consecutive working days (excess days over the longest allowed run).
7. Minimum consecutive working days before a day off (shortfall days). A working
   run that touches the start or end of the horizon is exempt, since it may
   continue outside the horizon.
8. Minimum consecutive days off before a shift (shortfall days). A rest run that
   touches a horizon boundary is likewise exempt.
9. Maximum weekends worked per employee (excess weekends).
10. Fixed days off: the employee must not be assigned on a listed day (count of
    violations).

The boundary exemptions for the minimum-run constraints are not an assumption:
they are required for the published best-known solutions to score as feasible,
which is confirmed by the regression test over the shipped solution files.

## Soft constraints and objective

The objective is the total weighted soft penalty. All weights are read from the
instance file.

- Shift-on request not honored: add the request weight when the requested shift
  is not assigned on that day.
- Shift-off request violated: add the request weight when the undesired shift is
  assigned on that day.
- Under-coverage: for each day and shift, `(requirement - assigned) *
  weight_under` when fewer than required are assigned.
- Over-coverage: `(assigned - requirement) * weight_over` when more than required
  are assigned.

```
minimize   sum of the four soft penalties above
subject to all hard constraints satisfied
```

## Weekend definition

A weekend for week `w` consists of its Saturday, day `7*w + 5`, and its Sunday,
day `7*w + 6`. The weekend is worked if the employee has a shift on either day.
The maximum-weekends constraint bounds the number of worked weekends per
employee.

## Correctness anchor

The published best-known objective for Instance 1 is 607, and the shipped
best-known solution scores exactly that with zero hard violations. Every shipped
solution file is checked this way by the regression test, which validates the
parser, the model, and the cost function together against an external reference.
