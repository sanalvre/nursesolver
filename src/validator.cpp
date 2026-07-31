#include "nursesolver/validator.hpp"

#include <sstream>

namespace nursesolver {

namespace {

// Append one line for a hard constraint whose breach magnitude is non-zero.
void line(std::ostringstream& out, const char* name, int magnitude) {
    if (magnitude > 0) {
        out << "  " << name << ": " << magnitude << "\n";
    }
}

}  // namespace

std::string report(const Roster& roster) {
    const Evaluation ev = evaluate(roster);
    std::ostringstream out;
    if (ev.feasible()) {
        out << "feasible\n";
        out << "objective: " << ev.softCost << "\n";
        return out.str();
    }

    out << "infeasible\n";
    out << "hard violations (total " << ev.hard.total() << "):\n";
    line(out, "forbidden succession", ev.hard.forbiddenSuccession);
    line(out, "max shifts per type", ev.hard.maxShiftsPerType);
    line(out, "max total minutes", ev.hard.maxTotalMinutes);
    line(out, "min total minutes", ev.hard.minTotalMinutes);
    line(out, "max consecutive shifts", ev.hard.maxConsecutiveShifts);
    line(out, "min consecutive shifts", ev.hard.minConsecutiveShifts);
    line(out, "min consecutive days off", ev.hard.minConsecutiveDaysOff);
    line(out, "max weekends", ev.hard.maxWeekends);
    line(out, "days off", ev.hard.daysOff);
    out << "soft cost if repaired: " << ev.softCost << "\n";
    return out.str();
}

}  // namespace nursesolver
