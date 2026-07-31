#pragma once

#include "nursesolver/roster.hpp"

#include <string>

namespace nursesolver {

// Serialize a roster to the .roster XML solution format. instancePath is written
// into the SchedulingPeriodFile element for traceability.
std::string toRosterXml(const Roster& roster, const std::string& instancePath);

// Render a roster as a compact text grid, one row per employee and one column
// per day, using shift ids and '-' for a day off. Intended for inspection.
std::string toGrid(const Roster& roster);

// Write a roster to disk in .roster XML format.
void writeRosterFile(const Roster& roster, const std::string& path,
                     const std::string& instancePath);

}  // namespace nursesolver
