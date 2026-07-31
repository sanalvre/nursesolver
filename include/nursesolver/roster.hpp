#pragma once

#include "nursesolver/model.hpp"

#include <vector>

namespace nursesolver {

// Value used in the assignment grid to mark a day on which an employee works no
// shift.
constexpr int kOff = -1;

// A candidate solution. assign is indexed [employee][day] and holds a shift
// index or kOff. Because the grid stores at most one value per employee-day,
// the one-shift-per-day hard constraint is enforced by construction.
class Roster {
public:
    Roster() = default;

    explicit Roster(const Instance& instance)
        : inst_(&instance),
          assign_(instance.numEmployees(),
                  std::vector<int>(instance.horizonDays, kOff)) {}

    const Instance& instance() const { return *inst_; }

    int at(int employee, int day) const { return assign_[employee][day]; }
    void set(int employee, int day, int shift) { assign_[employee][day] = shift; }

    bool works(int employee, int day) const { return assign_[employee][day] != kOff; }

private:
    const Instance* inst_ = nullptr;
    std::vector<std::vector<int>> assign_;
};

}  // namespace nursesolver
