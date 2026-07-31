#pragma once

#include "nursesolver/roster.hpp"
#include "nursesolver/solver.hpp"

#include <vector>

namespace nursesolver {

// Mutable roster with incrementally maintained scores. Coverage counts and each
// employee's hard and soft costs are cached, so changing one day of one
// employee updates the totals in time proportional to the horizon rather than
// rescoring the whole roster. The totals it reports must always match a full
// evaluation of the same roster; a test asserts this over random changes.
class SearchState {
  public:
    SearchState(const Instance& instance, long long hardWeight);

    // Set employee e's shift on day d (a shift index or kOff) and update all
    // cached totals. Returns the previous value, so re-applying it reverts the
    // change exactly.
    int apply(int e, int d, int shift);

    int at(int e, int d) const { return roster_.at(e, d); }
    const Roster& roster() const { return roster_; }

    long long hardTotal() const { return hardTotal_; }
    long long softCost() const { return employeeSoftTotal_ + coverTotal_; }
    long long penalty() const { return hardWeight_ * hardTotal_ + softCost(); }

  private:
    long long cellCost(int day, int shift, int count) const;
    long long employeeRequestCost(int e) const;

    const Instance* inst_;
    long long hardWeight_;
    Roster roster_;

    std::vector<int> coverCount_;     // [day * numShifts + shift]
    std::vector<long long> empHard_;  // per-employee hard magnitude
    std::vector<long long> empSoft_;  // per-employee request cost
    std::vector<std::vector<Request>> onByEmployee_;
    std::vector<std::vector<Request>> offByEmployee_;

    long long hardTotal_ = 0;
    long long employeeSoftTotal_ = 0;
    long long coverTotal_ = 0;
};

// Simulated-annealing local search over reassignment and swap moves. This is
// the default backend and depends only on the standard library.
class LocalSearchSolver : public Solver {
  public:
    SolveResult solve(const Instance& instance, const SolveParams& params) override;
    std::string name() const override { return "local-search"; }
};

}  // namespace nursesolver
