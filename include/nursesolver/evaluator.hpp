#pragma once

#include "nursesolver/roster.hpp"

namespace nursesolver {

// Magnitude of each hard-constraint breach in a roster. Every field is zero for
// a feasible roster. Amount-based fields hold the total breach in natural units
// (minutes for the total-minutes limits, days for the consecutive limits, a
// count otherwise), which lets a search measure how far a roster is from
// feasibility rather than only whether it is feasible.
struct HardViolations {
    int forbiddenSuccession = 0;
    int maxShiftsPerType = 0;
    int maxTotalMinutes = 0;
    int minTotalMinutes = 0;
    int maxConsecutiveShifts = 0;
    int minConsecutiveShifts = 0;
    int minConsecutiveDaysOff = 0;
    int maxWeekends = 0;
    int daysOff = 0;

    long long total() const {
        return static_cast<long long>(forbiddenSuccession) + maxShiftsPerType + maxTotalMinutes +
               minTotalMinutes + maxConsecutiveShifts + minConsecutiveShifts +
               minConsecutiveDaysOff + maxWeekends + daysOff;
    }
};

// The result of scoring a roster: its hard-constraint breaches and its soft
// cost, which is the objective value when the roster is feasible.
struct Evaluation {
    HardViolations hard;
    long long softCost = 0;

    bool feasible() const { return hard.total() == 0; }
};

// Score a roster against its instance. This is the single definition of the
// constraint semantics used by the validator, the tests, and every solver.
Evaluation evaluate(const Roster& roster);

// Hard-constraint breaches for a single employee's schedule. All per-employee
// constraints are independent of other employees, so a search can recompute one
// employee after a change instead of rescoring the whole roster.
HardViolations evaluateEmployee(const Roster& roster, int employee);

}  // namespace nursesolver
