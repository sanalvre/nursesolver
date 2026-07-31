# Research: Nurse Rostering Benchmarks and Data Formats

Date: 2026-07-30. Download links checked live on that date.

## Summary

Three benchmark families are conflated under "INRC." They are different
problems. The original plan targeted "INRC-I" but assumed the INRC-II file
structure. This report fixes that and identifies the Curtois and Qu set as the
practical primary target.

## The Curtois and Qu set (schedulingbenchmarks.org) — primary target

- The de-facto modern reference for pure nurse rostering. Instances 1 to 24,
  real-world derived, from Burke and Curtois (EJOR 2014).
- Downloads (live): instances `.../nrp/data/instances1_24.zip`; reference
  solutions `.../nrp/data/instances1_24solutions.zip`. Each instance ships as a
  plain-text `.txt` and an XML `.ros`. Solutions ship as `.roster` XML.
- Best-known values and lower bounds are published per instance
  (`.../nrp/bounds.html`). Sample: Instance 1 = 607; Instance 10 = 4631;
  Instance 24 = 40680 with lower bound 33724 (still an open gap).
- Format guide: `.../nrp/instances1_24.html`. Verified against the shipped
  Instance1.txt and its 607-scoring solution.

### Text format

Sections, each introduced by a `SECTION_` line, `#` for comments:

- `SECTION_HORIZON`: horizon length in days; all instances start on a Monday.
- `SECTION_SHIFTS`: `ShiftID, LengthMinutes, ForbiddenFollowers` where forbidden
  followers are `|`-separated shift ids that cannot be worked the day after this
  shift.
- `SECTION_STAFF`:
  `ID, MaxShifts, MaxTotalMinutes, MinTotalMinutes, MaxConsecutiveShifts, MinConsecutiveShifts, MinConsecutiveDaysOff, MaxWeekends`.
  `MaxShifts` is per shift type, written like `D=14` and `|`-separated for
  multiple types.
- `SECTION_DAYS_OFF`: `EmployeeID, dayIndex...` (days the employee must be off).
- `SECTION_SHIFT_ON_REQUESTS`: `EmployeeID, Day, ShiftID, Weight`.
- `SECTION_SHIFT_OFF_REQUESTS`: `EmployeeID, Day, ShiftID, Weight`.
- `SECTION_COVER`: `Day, ShiftID, Requirement, WeightUnder, WeightOver`.

### Solution format (.roster XML)

`<Roster>` with a `<SchedulingPeriodFile>` reference and one `<Employee ID="...">`
per staff member, each holding `<Assign><Day>d</Day><Shift>s</Shift></Assign>`
entries for worked days.

### Constraints and scoring (authoritative)

Hard: at most one shift per day; forbidden shift succession (day before and
after the horizon are days off); max shifts per type; max total minutes; min
total minutes; max consecutive shifts; min consecutive shifts before a day off;
min consecutive days off before a shift; max weekends; fixed days off.

Soft (objective): shift-on request not honored adds its weight; shift-off
request violated adds its weight; under-coverage `(requirement - assigned) *
weight_under`; over-coverage `(assigned - requirement) * weight_over`.

A weekend counts as worked if there is a shift on its Saturday or Sunday. Max
weekends counts such weeks. All penalty weights are read from the instance file.

## INRC-I (2010)

- Single-stage. One self-contained file per instance (XML `compNN.xml` or text),
  not a scenario/week/history split. Three tracks (sprint, medium, long) differ
  only in size and runtime, not in formulation.
- Exactly two hard constraints (coverage must be met; one shift per day). All
  other requirements are soft, with weights carried per-instance and
  per-contract. Objective is total weighted soft penalty via the "numbering"
  method (Burke et al. 2001).
- Data and Java evaluator (live):
  `https://patat.cs.kuleuven.be/sites/patat.cs.kuleuven.be/files/inrc1/`
  (`instances.zip`, `evaluator-jar.zip`, XSDs, description PDF). Older
  kuleuven-kortrijk and kuleuven-kulak mirrors are defunct.
- Winner: Valouxis et al. Best-known values: take from Burke and Curtois EJOR
  2014, which proved optimality for most instances. A citable full per-instance
  table was not extracted; pull from that paper's appendix.

## INRC-II (2015, arXiv:1501.04177)

- Multi-stage, rolling horizon: the 4- or 8-week horizon is solved week by week,
  online, committing each week without knowledge of future weeks; a Simulator
  feeds weeks sequentially and updates history. Coverage is a hard minimum plus
  a soft optimal level.
- Hard H1-H4: one assignment per day; minimum coverage; legal shift successions;
  skill match. Soft S1-S7 with fixed weights (verify against the arXiv table):
  optimal-coverage shortfall 30; consecutive assignments 15/30; consecutive
  days-off 30; shift-off preference 10; incomplete weekend 30; total-assignment
  bounds 20; total working weekends 30.
- Files are JSON (also txt, xml): Scenario (`Sc-nXXXwY`), Weekly data (`WD-`),
  History (`H0-` then updated). Data and Java Simulator plus validator live at
  `https://mobiz.vives.be/inrc2/`. GitHub mirror: `github.com/triceo/inrc2`.
- The online feasibility checker web service is dead (offline since 2015).
- Winner: NurseOptimizers (Roemer, Mellouli). Static-variant best-known:
  Ceschia et al., Annals of OR 2020.

## Post-2015

- IHTC 2024 (`https://ihtc2024.github.io/`): integrated surgical planning plus
  admission scheduling plus nurse-to-room assignment. Not a drop-in rostering
  replacement, but notable for shipping an official C++ validator
  (`IHTP_Validator.cc`, needs nlohmann json), the most directly reusable checker
  for a C++ project.
- NSPLib (Ghent): large library of randomly generated instances with a
  generator; used for stress and coverage testing rather than as a leaderboard.

## Validators

- INRC-I: Java `evaluator-jar.zip` (live).
- INRC-II: Java `validator.zip` plus `Simulator_withTimeout.zip` (live).
- Curtois set: verify instructions at `.../nrp/verify.html`; RosterViewer GUI.
- IHTC 2024: C++ `IHTP_Validator.cc` (live).

These are the authoritative cost functions; the C++ scoring is confirmed against
them out-of-band.

## Cautions for implementation

- INRC-I is one file per instance; the multi-file structure is INRC-II only.
- Curtois-set weights are read from the file; INRC-II weights are fixed.
- INRC-II total cost is path-dependent; validate with the Simulator, not just
  the per-week validator.
