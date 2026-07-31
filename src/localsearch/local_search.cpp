#include "nursesolver/local_search.hpp"

#include "nursesolver/evaluator.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <utility>
#include <vector>

namespace nursesolver {

SearchState::SearchState(const Instance& instance, long long hardWeight)
    : inst_(&instance),
      hardWeight_(hardWeight),
      roster_(instance),
      coverCount_(static_cast<std::size_t>(instance.horizonDays) * instance.numShifts(), 0),
      empHard_(instance.numEmployees(), 0),
      empSoft_(instance.numEmployees(), 0),
      onByEmployee_(instance.numEmployees()),
      offByEmployee_(instance.numEmployees()) {
    for (const Request& r : instance.shiftOn) {
        onByEmployee_[r.employee].push_back(r);
    }
    for (const Request& r : instance.shiftOff) {
        offByEmployee_[r.employee].push_back(r);
    }

    // The roster starts empty. Seed the caches from that state: no coverage is
    // met, so every cell is under-staffed, and each employee's costs reflect an
    // all-off schedule.
    for (int d = 0; d < inst_->horizonDays; ++d) {
        for (int s = 0; s < inst_->numShifts(); ++s) {
            coverTotal_ += cellCost(d, s, 0);
        }
    }
    for (int e = 0; e < inst_->numEmployees(); ++e) {
        empHard_[e] = evaluateEmployee(roster_, e).total();
        empSoft_[e] = employeeRequestCost(e);
        hardTotal_ += empHard_[e];
        employeeSoftTotal_ += empSoft_[e];
    }
}

long long SearchState::cellCost(int day, int shift, int count) const {
    const Cover& c = inst_->coverAt(day, shift);
    if (count < c.requirement) {
        return static_cast<long long>(c.requirement - count) * c.weightUnder;
    }
    if (count > c.requirement) {
        return static_cast<long long>(count - c.requirement) * c.weightOver;
    }
    return 0;
}

long long SearchState::employeeRequestCost(int e) const {
    long long cost = 0;
    for (const Request& r : onByEmployee_[e]) {
        if (roster_.at(e, r.day) != r.shift) {
            cost += r.weight;
        }
    }
    for (const Request& r : offByEmployee_[e]) {
        if (roster_.at(e, r.day) == r.shift) {
            cost += r.weight;
        }
    }
    return cost;
}

int SearchState::apply(int e, int d, int shift) {
    const int old = roster_.at(e, d);
    if (old == shift) {
        return old;
    }

    const int numShifts = inst_->numShifts();
    if (old != kOff) {
        int& count = coverCount_[static_cast<std::size_t>(d) * numShifts + old];
        coverTotal_ -= cellCost(d, old, count);
        count -= 1;
        coverTotal_ += cellCost(d, old, count);
    }
    roster_.set(e, d, shift);
    if (shift != kOff) {
        int& count = coverCount_[static_cast<std::size_t>(d) * numShifts + shift];
        coverTotal_ -= cellCost(d, shift, count);
        count += 1;
        coverTotal_ += cellCost(d, shift, count);
    }

    hardTotal_ -= empHard_[e];
    empHard_[e] = evaluateEmployee(roster_, e).total();
    hardTotal_ += empHard_[e];

    employeeSoftTotal_ -= empSoft_[e];
    empSoft_[e] = employeeRequestCost(e);
    employeeSoftTotal_ += empSoft_[e];

    return old;
}

namespace {

constexpr long long kHardWeight = 100000;

bool improveEmployee(SearchState& state, const Instance& inst, int e, int windowStart,
                     int windowLength);

bool isWeekendDay(int day) { return day % 7 == 5 || day % 7 == 6; }

// Greedy construction: for each day and shift, assign free employees until the
// coverage requirement is met. Selection avoids forced days off, prefers
// employees with fewer assignments to spread the load, and does not push an
// employee onto a new weekend once they have reached their weekend limit, since
// weekend breaches are the hardest for the local search to repair afterwards.
// Employees are visited in a shuffled order so that repeated restarts build
// different starting rosters.
void construct(SearchState& state, const Instance& inst, std::mt19937& rng) {
    const int n = inst.numEmployees();
    std::vector<int> load(n, 0);
    std::vector<int> weekends(n, 0);
    std::vector<char> workedThisWeekend(n, 0);
    std::vector<char> busy(n, 0);
    std::vector<int> order(n);
    for (int e = 0; e < n; ++e) {
        order[e] = e;
    }
    std::shuffle(order.begin(), order.end(), rng);

    for (int d = 0; d < inst.horizonDays; ++d) {
        if (d % 7 == 0) {
            std::fill(workedThisWeekend.begin(), workedThisWeekend.end(), 0);
        }
        std::fill(busy.begin(), busy.end(), 0);
        const bool weekend = isWeekendDay(d);
        for (int s = 0; s < inst.numShifts(); ++s) {
            int need = inst.coverAt(d, s).requirement;
            while (need > 0) {
                int best = -1;
                for (int e : order) {
                    if (busy[e] || inst.employees[e].dayOff[d]) {
                        continue;
                    }
                    if (weekend && !workedThisWeekend[e] &&
                        weekends[e] >= inst.employees[e].maxWeekends) {
                        continue;
                    }
                    if (best == -1 || load[e] < load[best]) {
                        best = e;
                    }
                }
                if (best == -1) {
                    break;
                }
                state.apply(best, d, s);
                busy[best] = 1;
                load[best] += 1;
                if (weekend && !workedThisWeekend[best]) {
                    workedThisWeekend[best] = 1;
                    weekends[best] += 1;
                }
                need -= 1;
            }
        }
    }
}

// Variable-neighborhood descent: sweep every employee, applying the best
// improving action, until a full sweep changes nothing or the deadline passes.
// Because each step is monotone, this converges to a local optimum where no
// single employee can be improved in isolation.
template <typename Clock>
void descend(SearchState& state, const Instance& inst,
             const std::chrono::time_point<Clock>& deadline) {
    bool improved = true;
    while (improved) {
        improved = false;
        for (int e = 0; e < inst.numEmployees(); ++e) {
            if (improveEmployee(state, inst, e, 0, inst.horizonDays)) {
                improved = true;
            }
            if (Clock::now() >= deadline) {
                return;
            }
        }
    }
}

// One change to a single employee: a list of (day, shift) cells to set. A single
// reassignment is one cell; clearing a weekend is two.
using Action = std::vector<std::pair<int, int>>;

// Apply an action, returning the cells' previous values so it can be reverted by
// applying them back.
Action applyAction(SearchState& state, int e, const Action& action) {
    Action previous;
    previous.reserve(action.size());
    for (const auto& [day, shift] : action) {
        previous.emplace_back(day, state.apply(e, day, shift));
    }
    return previous;
}

// Hold every other employee fixed and improve one employee's schedule by the
// action that most reduces the roster's hard cost, breaking ties on soft cost.
// Candidate actions are every single day reassignment and clearing each whole
// weekend; the latter is the only action that can lower the worked-weekend
// count. Only a strictly improving action is applied, so this never worsens the
// roster. Evaluating each candidate against the employee's whole line escapes
// the sequence traps that independent random moves cannot.
bool improveEmployee(SearchState& state, const Instance& inst, int e, int windowStart,
                     int windowLength) {
    long long bestHard = state.hardTotal();
    long long bestPenalty = state.penalty();
    Action best;

    const auto consider = [&](const Action& action) {
        const Action previous = applyAction(state, e, action);
        const long long hard = state.hardTotal();
        const long long penalty = state.penalty();
        if (hard < bestHard || (hard == bestHard && penalty < bestPenalty)) {
            bestHard = hard;
            bestPenalty = penalty;
            best = action;
        }
        applyAction(state, e, previous);
    };

    const int end = std::min(inst.horizonDays, windowStart + windowLength);
    for (int d = windowStart; d < end; ++d) {
        const int current = state.at(e, d);
        const int lastShift = inst.employees[e].dayOff[d] ? kOff : inst.numShifts() - 1;
        for (int cand = kOff; cand <= lastShift; ++cand) {
            if (cand != current) {
                consider({{d, cand}});
            }
        }
    }
    for (int w = 0; w < inst.numWeeks(); ++w) {
        const int saturday = 7 * w + 5;
        const int sunday = 7 * w + 6;
        Action clear;
        if (saturday < inst.horizonDays && state.at(e, saturday) != kOff) {
            clear.emplace_back(saturday, kOff);
        }
        if (sunday < inst.horizonDays && state.at(e, sunday) != kOff) {
            clear.emplace_back(sunday, kOff);
        }
        if (clear.size() == 2) {
            consider(clear);
        }
    }

    // Slide each working run one day left or right, preserving its length. This
    // relocates a block without shortening it, which is the move that opens up a
    // too-short rest gap when trimming a day would instead break a working run's
    // minimum length.
    const auto free = [&](int day) {
        return day >= 0 && day < inst.horizonDays && state.at(e, day) == kOff &&
               !inst.employees[e].dayOff[day];
    };
    int d = 0;
    while (d < inst.horizonDays) {
        if (state.at(e, d) == kOff) {
            ++d;
            continue;
        }
        const int a = d;
        while (d < inst.horizonDays && state.at(e, d) != kOff) {
            ++d;
        }
        const int b = d - 1;
        if (free(a - 1)) {
            consider({{a - 1, state.at(e, a)}, {b, kOff}});
        }
        if (free(b + 1)) {
            consider({{b + 1, state.at(e, b)}, {a, kOff}});
        }
    }

    if (!best.empty()) {
        applyAction(state, e, best);
        return true;
    }
    return false;
}

}  // namespace

// Run simulated annealing on one constructed roster until the slice deadline,
// keeping the caller's running best up to date. Temperature follows a reheating
// sawtooth so the search repeatedly climbs out of local minima.
template <typename Clock>
void anneal(SearchState& state, const Instance& instance, std::mt19937& rng,
            const std::chrono::time_point<Clock>& deadline, double cycleSeconds,
            const std::chrono::time_point<Clock>& sliceStart, Roster& best, long long& bestHard,
            long long& bestSoft) {
    std::uniform_int_distribution<int> dayDist(0, instance.horizonDays - 1);
    std::uniform_int_distribution<int> empDist(0, instance.numEmployees() - 1);
    std::uniform_int_distribution<int> shiftDist(-1, instance.numShifts() - 1);
    std::uniform_int_distribution<int> weekDist(0, instance.numWeeks() - 1);
    std::uniform_real_distribution<double> unit(0.0, 1.0);

    const double t0 = 8.0;
    const double tMin = 0.05;
    double temperature = t0;
    long long iter = 0;
    while (true) {
        if ((iter & 1023) == 0) {
            const auto now = Clock::now();
            if (now >= deadline) {
                return;
            }
            const double elapsed = std::chrono::duration<double>(now - sliceStart).count();
            const double phase = std::fmod(elapsed, cycleSeconds) / cycleSeconds;
            temperature = t0 * std::pow(tMin / t0, phase);
        }
        ++iter;

        const long long before = state.penalty();
        const auto accept = [&](long long delta) {
            return delta <= 0 ||
                   unit(rng) < std::exp(-static_cast<double>(delta) / temperature);
        };
        const double roll = unit(rng);

        if (roll < 0.6) {
            // Reassign one employee-day. A forced day off may only be cleared.
            const int e = empDist(rng);
            const int d = dayDist(rng);
            int shift = shiftDist(rng);
            if (instance.employees[e].dayOff[d]) {
                shift = kOff;
            }
            const int old = state.apply(e, d, shift);
            if (!accept(state.penalty() - before)) {
                state.apply(e, d, old);
            }
        } else if (roll < 0.85) {
            // Swap two employees' assignments on one day, unless it would place a
            // shift on a forced day off.
            const int d = dayDist(rng);
            const int e1 = empDist(rng);
            const int e2 = empDist(rng);
            if (e1 == e2) {
                continue;
            }
            const int o1 = state.at(e1, d);
            const int o2 = state.at(e2, d);
            if ((o2 != kOff && instance.employees[e1].dayOff[d]) ||
                (o1 != kOff && instance.employees[e2].dayOff[d])) {
                continue;
            }
            state.apply(e1, d, o2);
            state.apply(e2, d, o1);
            if (!accept(state.penalty() - before)) {
                state.apply(e1, d, o1);
                state.apply(e2, d, o2);
            }
        } else {
            // Clear an entire weekend for one employee, the only move that lowers
            // the worked-weekend count.
            const int e = empDist(rng);
            const int w = weekDist(rng);
            const int saturday = 7 * w + 5;
            const int sunday = 7 * w + 6;
            const int oSat = saturday < instance.horizonDays ? state.apply(e, saturday, kOff) : kOff;
            const int oSun = sunday < instance.horizonDays ? state.apply(e, sunday, kOff) : kOff;
            if (!accept(state.penalty() - before)) {
                if (saturday < instance.horizonDays) {
                    state.apply(e, saturday, oSat);
                }
                if (sunday < instance.horizonDays) {
                    state.apply(e, sunday, oSun);
                }
            }
        }

        const long long hard = state.hardTotal();
        const long long soft = state.softCost();
        if (hard < bestHard || (hard == bestHard && soft < bestSoft)) {
            bestHard = hard;
            bestSoft = soft;
            best = state.roster();
        }
    }
}

SolveResult LocalSearchSolver::solve(const Instance& instance, const SolveParams& params) {
    using Clock = std::chrono::steady_clock;
    std::mt19937 rng(params.seed);
    const auto start = Clock::now();
    const auto deadline = start + std::chrono::duration_cast<Clock::duration>(
                                      std::chrono::duration<double>(params.timeLimitSeconds));

    Roster best(instance);
    long long bestHard = -1;
    long long bestSoft = -1;

    // Restarts diversify the search: each builds a fresh roster, anneals it, and
    // then runs descent to a local optimum. The global best across all restarts
    // is returned. A restart is given a slice of the remaining time, followed by
    // a descent that is allowed to run to convergence.
    while (Clock::now() < deadline) {
        SearchState state(instance, kHardWeight);
        construct(state, instance, rng);
        if (bestHard < 0) {
            best = state.roster();
            bestHard = state.hardTotal();
            bestSoft = state.softCost();
        }

        const auto sliceStart = Clock::now();
        const double remaining = std::chrono::duration<double>(deadline - sliceStart).count();
        const double slice = std::max(0.25, std::min(remaining, params.timeLimitSeconds / 5.0));
        const auto sliceDeadline =
            sliceStart + std::chrono::duration_cast<Clock::duration>(
                             std::chrono::duration<double>(slice * 0.7));
        const double cycleSeconds = std::max(0.2, slice / 4.0);

        anneal(state, instance, rng, sliceDeadline, cycleSeconds, sliceStart, best, bestHard,
               bestSoft);
        descend(state, instance, deadline);

        const long long hard = state.hardTotal();
        const long long soft = state.softCost();
        if (hard < bestHard || (hard == bestHard && soft < bestSoft)) {
            bestHard = hard;
            bestSoft = soft;
            best = state.roster();
        }
    }

    return SolveResult{best, evaluate(best)};
}

}  // namespace nursesolver
