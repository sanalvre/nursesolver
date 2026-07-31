# 0001. Target the Curtois and Qu benchmark

Date: 2026-07-30. Status: accepted.

## Context

The original plan targeted "INRC-I" and assumed a scenario, weekly-data, and
history file split. Research showed that split is INRC-II, not INRC-I. INRC-I is
single-stage with one self-contained file per instance. Separately, the modern
reference benchmark for pure nurse rostering is the Curtois and Qu set at
schedulingbenchmarks.org, which ships instances, per-instance best-known values
and lower bounds, and reference solution files.

## Decision

Target the Curtois and Qu set (instances 1 to 24) as the primary benchmark. Use
its text format for input and its `.roster` XML for solutions, unmodified.

## Consequences

- The parser implements one self-contained format, not a rolling-horizon reader.
- The published solution files give a self-contained correctness oracle: each
  file's name encodes its objective, so scoring it must reproduce that value and
  report feasible. This is the strongest test in the suite.
- INRC-I and INRC-II remain possible later as separate formats and objectives,
  but are out of scope until the single-stage case is solid.
