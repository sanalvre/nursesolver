#pragma once

#include "nursesolver/evaluator.hpp"
#include "nursesolver/roster.hpp"

#include <string>

namespace nursesolver {

// Produce a human-readable report of a roster's feasibility and objective. Each
// breached hard constraint is listed with its magnitude; a feasible roster
// reports its soft cost as the objective.
std::string report(const Roster& roster);

// Convenience wrapper that scores a roster and reports whether it is feasible.
inline bool isFeasible(const Roster& roster) {
    return evaluate(roster).feasible();
}

}  // namespace nursesolver
