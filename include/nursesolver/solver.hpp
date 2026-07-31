#pragma once

#include "nursesolver/evaluator.hpp"
#include "nursesolver/roster.hpp"

#include <string>

namespace nursesolver {

// Parameters common to all solver backends.
struct SolveParams {
    unsigned seed = 1;
    double timeLimitSeconds = 5.0;
    // Optional hard cap on iterations for a backend that iterates; a negative
    // value means the backend stops on the time limit alone.
    long long maxIterations = -1;
};

// A solved roster and its evaluation.
struct SolveResult {
    Roster roster;
    Evaluation evaluation;
};

// Common interface for every solver backend. Backends read a parsed instance
// and return a roster scored by the shared evaluator.
class Solver {
  public:
    virtual ~Solver() = default;
    virtual SolveResult solve(const Instance& instance, const SolveParams& params) = 0;
    virtual std::string name() const = 0;
};

}  // namespace nursesolver
