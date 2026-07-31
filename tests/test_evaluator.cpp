#include "doctest.h"

#include "nursesolver/evaluator.hpp"
#include "nursesolver/model.hpp"
#include "nursesolver/roster.hpp"

using namespace nursesolver;

namespace {

// A permissive one-shift instance: no roster violates any hard constraint or
// carries any soft cost unless a test deliberately tightens one field. Each test
// then changes a single limit or adds a single request or cover row so it
// exercises exactly one rule.
Instance permissive(int horizon, int employees) {
    Instance in;
    in.horizonDays = horizon;
    in.shifts.push_back(Shift{"D", 480, {}});
    for (int i = 0; i < employees; ++i) {
        Employee e;
        e.id = std::string(1, static_cast<char>('A' + i));
        e.maxShifts = {horizon};
        e.maxTotalMinutes = horizon * 480;
        e.minTotalMinutes = 0;
        e.maxConsecutiveShifts = horizon;
        e.minConsecutiveShifts = 1;
        e.minConsecutiveDaysOff = 1;
        e.maxWeekends = horizon;
        e.dayOff.assign(horizon, 0);
        in.employees.push_back(std::move(e));
    }
    in.cover.assign(static_cast<std::size_t>(horizon), Cover{0, 0, 0});
    return in;
}

}  // namespace

TEST_CASE("a permissive empty roster is feasible with zero cost") {
    Instance in = permissive(7, 2);
    Roster r(in);
    const Evaluation ev = evaluate(r);
    CHECK(ev.feasible());
    CHECK(ev.softCost == 0);
}

TEST_CASE("max shifts per type is enforced") {
    Instance in = permissive(7, 1);
    in.employees[0].maxShifts[0] = 2;
    Roster r(in);
    for (int d = 0; d < 3; ++d) {
        r.set(0, d, 0);
    }
    CHECK(evaluate(r).hard.maxShiftsPerType == 1);
}

TEST_CASE("total minute bounds are enforced on both sides") {
    Instance in = permissive(7, 1);
    in.employees[0].minTotalMinutes = 960;
    in.employees[0].maxTotalMinutes = 960;
    Roster under(in);
    CHECK(evaluate(under).hard.minTotalMinutes == 960);

    Roster over(in);
    for (int d = 0; d < 3; ++d) {
        over.set(0, d, 0);
    }
    CHECK(evaluate(over).hard.maxTotalMinutes == 480);
}

TEST_CASE("max consecutive shifts is enforced") {
    Instance in = permissive(7, 1);
    in.employees[0].maxConsecutiveShifts = 2;
    Roster r(in);
    for (int d = 0; d < 3; ++d) {
        r.set(0, d, 0);
    }
    CHECK(evaluate(r).hard.maxConsecutiveShifts == 1);
}

TEST_CASE("min consecutive shifts penalizes interior runs but exempts boundaries") {
    Instance in = permissive(7, 1);
    in.employees[0].minConsecutiveShifts = 2;

    Roster interior(in);
    interior.set(0, 3, 0);  // isolated working day, days off on both sides
    CHECK(evaluate(interior).hard.minConsecutiveShifts == 1);

    Roster boundary(in);
    boundary.set(0, 0, 0);  // single working day at the start of the horizon
    CHECK(evaluate(boundary).hard.minConsecutiveShifts == 0);
}

TEST_CASE("min consecutive days off penalizes interior gaps but exempts boundaries") {
    Instance in = permissive(7, 1);
    in.employees[0].minConsecutiveDaysOff = 2;

    Roster interior(in);
    for (int d = 0; d < 7; ++d) {
        interior.set(0, d, 0);
    }
    interior.set(0, 3, kOff);  // single day off surrounded by working days
    CHECK(evaluate(interior).hard.minConsecutiveDaysOff == 1);

    Roster boundary(in);
    for (int d = 1; d < 7; ++d) {
        boundary.set(0, d, 0);  // only day 0 is off, at the boundary
    }
    CHECK(evaluate(boundary).hard.minConsecutiveDaysOff == 0);
}

TEST_CASE("forbidden shift succession is enforced") {
    Instance in = permissive(3, 1);
    in.shifts.push_back(Shift{"N", 480, {}});
    in.shifts[1].cannotFollow.push_back(0);  // D may not follow N
    in.employees[0].maxShifts = {3, 3};
    in.cover.assign(static_cast<std::size_t>(3) * 2, Cover{0, 0, 0});

    Roster r(in);
    r.set(0, 0, 1);  // N
    r.set(0, 1, 0);  // D follows N
    CHECK(evaluate(r).hard.forbiddenSuccession == 1);
}

TEST_CASE("max weekends is enforced and counts a weekend once") {
    Instance in = permissive(7, 1);
    in.employees[0].maxWeekends = 0;

    Roster r(in);
    r.set(0, 5, 0);  // Saturday
    r.set(0, 6, 0);  // Sunday, same weekend
    CHECK(evaluate(r).hard.maxWeekends == 1);
}

TEST_CASE("forced days off are enforced") {
    Instance in = permissive(7, 1);
    in.employees[0].dayOff[2] = 1;
    Roster r(in);
    r.set(0, 2, 0);
    CHECK(evaluate(r).hard.daysOff == 1);
}

TEST_CASE("coverage under and over staffing are penalized asymmetrically") {
    Instance in = permissive(1, 3);
    in.coverAt(0, 0) = Cover{2, 100, 5};

    Roster under(in);
    under.set(0, 0, 0);  // one assigned, need two
    CHECK(evaluate(under).softCost == 100);

    Roster over(in);
    for (int e = 0; e < 3; ++e) {
        over.set(e, 0, 0);  // three assigned, need two
    }
    CHECK(evaluate(over).softCost == 5);
}

TEST_CASE("shift-on and shift-off requests are scored") {
    Instance in = permissive(3, 1);
    in.shiftOn.push_back(Request{0, 1, 0, 7});
    in.shiftOff.push_back(Request{0, 2, 0, 4});

    Roster empty(in);
    CHECK(evaluate(empty).softCost == 7);  // on request unmet

    Roster both(in);
    both.set(0, 1, 0);  // on request met
    both.set(0, 2, 0);  // off request violated
    CHECK(evaluate(both).softCost == 4);
}
