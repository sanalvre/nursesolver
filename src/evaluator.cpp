#include "nursesolver/evaluator.hpp"

#include <algorithm>
#include <vector>

namespace nursesolver {

namespace {

// Coverage penalty over every day and shift.
long long coverCost(const Instance& inst, const Roster& roster) {
    std::vector<int> assigned(static_cast<std::size_t>(inst.horizonDays) * inst.numShifts(), 0);
    for (int e = 0; e < inst.numEmployees(); ++e) {
        for (int d = 0; d < inst.horizonDays; ++d) {
            const int s = roster.at(e, d);
            if (s != kOff) {
                assigned[static_cast<std::size_t>(d) * inst.numShifts() + s] += 1;
            }
        }
    }

    long long cost = 0;
    for (int d = 0; d < inst.horizonDays; ++d) {
        for (int s = 0; s < inst.numShifts(); ++s) {
            const Cover& c = inst.coverAt(d, s);
            const int have = assigned[static_cast<std::size_t>(d) * inst.numShifts() + s];
            if (have < c.requirement) {
                cost += static_cast<long long>(c.requirement - have) * c.weightUnder;
            } else if (have > c.requirement) {
                cost += static_cast<long long>(have - c.requirement) * c.weightOver;
            }
        }
    }
    return cost;
}

// Sum the request penalty: shift-on requests that are not met and shift-off
// requests that are.
long long requestCost(const Instance& inst, const Roster& roster) {
    long long cost = 0;
    for (const Request& r : inst.shiftOn) {
        if (roster.at(r.employee, r.day) != r.shift) {
            cost += r.weight;
        }
    }
    for (const Request& r : inst.shiftOff) {
        if (roster.at(r.employee, r.day) == r.shift) {
            cost += r.weight;
        }
    }
    return cost;
}

}  // namespace

HardViolations evaluateEmployee(const Roster& roster, int e) {
    const Instance& inst = roster.instance();
    const Employee& emp = inst.employees[e];
    const int days = inst.horizonDays;
    HardViolations hard;

    std::vector<int> shiftCount(inst.numShifts(), 0);
    int totalMinutes = 0;

    for (int d = 0; d < days; ++d) {
        const int s = roster.at(e, d);
        if (s == kOff) {
            continue;
        }
        shiftCount[s] += 1;
        totalMinutes += inst.shifts[s].lengthMinutes;
        if (emp.dayOff[d]) {
            hard.daysOff += 1;
        }
        if (d + 1 < days) {
            const int next = roster.at(e, d + 1);
            if (next != kOff) {
                const std::vector<int>& forbidden = inst.shifts[s].cannotFollow;
                if (std::find(forbidden.begin(), forbidden.end(), next) != forbidden.end()) {
                    hard.forbiddenSuccession += 1;
                }
            }
        }
    }

    for (int s = 0; s < inst.numShifts(); ++s) {
        if (shiftCount[s] > emp.maxShifts[s]) {
            hard.maxShiftsPerType += shiftCount[s] - emp.maxShifts[s];
        }
    }
    if (totalMinutes > emp.maxTotalMinutes) {
        hard.maxTotalMinutes += totalMinutes - emp.maxTotalMinutes;
    }
    if (totalMinutes < emp.minTotalMinutes) {
        hard.minTotalMinutes += emp.minTotalMinutes - totalMinutes;
    }

    // Consecutive working and rest runs. The horizon is isolated: the days
    // before and after it are treated as days off. A maximum limit always
    // applies, but a run that touches either boundary is exempt from its
    // minimum, since it may continue into the days outside the horizon.
    int d = 0;
    while (d < days) {
        const bool working = roster.works(e, d);
        const int start = d;
        while (d < days && roster.works(e, d) == working) {
            ++d;
        }
        const int length = d - start;
        const bool touchesBoundary = start == 0 || d == days;
        if (working) {
            if (length > emp.maxConsecutiveShifts) {
                hard.maxConsecutiveShifts += length - emp.maxConsecutiveShifts;
            }
            if (!touchesBoundary && length < emp.minConsecutiveShifts) {
                hard.minConsecutiveShifts += emp.minConsecutiveShifts - length;
            }
        } else if (!touchesBoundary && length < emp.minConsecutiveDaysOff) {
            hard.minConsecutiveDaysOff += emp.minConsecutiveDaysOff - length;
        }
    }

    int weekends = 0;
    for (int w = 0; w < inst.numWeeks(); ++w) {
        const int saturday = 7 * w + 5;
        const int sunday = 7 * w + 6;
        const bool worked = (saturday < days && roster.works(e, saturday)) ||
                            (sunday < days && roster.works(e, sunday));
        if (worked) {
            weekends += 1;
        }
    }
    if (weekends > emp.maxWeekends) {
        hard.maxWeekends += weekends - emp.maxWeekends;
    }

    return hard;
}

Evaluation evaluate(const Roster& roster) {
    const Instance& inst = roster.instance();
    Evaluation result;
    for (int e = 0; e < inst.numEmployees(); ++e) {
        const HardViolations h = evaluateEmployee(roster, e);
        result.hard.forbiddenSuccession += h.forbiddenSuccession;
        result.hard.maxShiftsPerType += h.maxShiftsPerType;
        result.hard.maxTotalMinutes += h.maxTotalMinutes;
        result.hard.minTotalMinutes += h.minTotalMinutes;
        result.hard.maxConsecutiveShifts += h.maxConsecutiveShifts;
        result.hard.minConsecutiveShifts += h.minConsecutiveShifts;
        result.hard.minConsecutiveDaysOff += h.minConsecutiveDaysOff;
        result.hard.maxWeekends += h.maxWeekends;
        result.hard.daysOff += h.daysOff;
    }
    result.softCost = coverCost(inst, roster) + requestCost(inst, roster);
    return result;
}

}  // namespace nursesolver
