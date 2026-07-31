#pragma once

#include <climits>
#include <string>
#include <vector>

// Data structures for a single-stage nurse rostering instance in the Curtois
// and Qu format. All indices are zero based. Day 0 is a Monday.

namespace nursesolver {

// A shift type. cannotFollow lists shift indices that may not be worked on the
// day immediately after this shift.
struct Shift {
    std::string id;
    int lengthMinutes = 0;
    std::vector<int> cannotFollow;
};

// A shift-on or shift-off preference. weight is the penalty applied when the
// preference is not met.
struct Request {
    int employee = 0;
    int day = 0;
    int shift = 0;
    int weight = 0;
};

// An employee and their contractual limits. maxShifts is indexed by shift and
// holds the maximum number of shifts of that type; an unconstrained type is set
// to the horizon length. dayOff is indexed by day and marks forced days off.
struct Employee {
    std::string id;
    std::vector<int> maxShifts;
    int maxTotalMinutes = 0;
    int minTotalMinutes = 0;
    int maxConsecutiveShifts = 0;
    int minConsecutiveShifts = 0;
    int minConsecutiveDaysOff = 0;
    int maxWeekends = 0;
    std::vector<char> dayOff;
};

// A coverage requirement for one day and shift, with separate penalty weights
// for staffing below and above the requirement.
struct Cover {
    int requirement = 0;
    int weightUnder = 0;
    int weightOver = 0;
};

// A complete instance. cover is a dense day-by-shift grid; an unlisted cell has
// requirement zero and zero weights, so it is never penalized.
struct Instance {
    int horizonDays = 0;
    std::vector<Shift> shifts;
    std::vector<Employee> employees;
    std::vector<Cover> cover;
    std::vector<Request> shiftOn;
    std::vector<Request> shiftOff;

    int numShifts() const { return static_cast<int>(shifts.size()); }
    int numEmployees() const { return static_cast<int>(employees.size()); }
    int numWeeks() const { return (horizonDays + 6) / 7; }

    const Cover& coverAt(int day, int shift) const {
        return cover[static_cast<std::size_t>(day) * numShifts() + shift];
    }
    Cover& coverAt(int day, int shift) {
        return cover[static_cast<std::size_t>(day) * numShifts() + shift];
    }
};

}  // namespace nursesolver
