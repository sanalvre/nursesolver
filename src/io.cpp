#include "nursesolver/io.hpp"

#include "nursesolver/parser.hpp"

#include <fstream>
#include <sstream>

namespace nursesolver {

std::string toRosterXml(const Roster& roster, const std::string& instancePath) {
    const Instance& inst = roster.instance();
    std::ostringstream out;
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<Roster>\n";
    out << " <SchedulingPeriodFile>" << instancePath << "</SchedulingPeriodFile>\n";
    for (int e = 0; e < inst.numEmployees(); ++e) {
        out << "<Employee ID=\"" << inst.employees[e].id << "\">";
        for (int d = 0; d < inst.horizonDays; ++d) {
            const int s = roster.at(e, d);
            if (s != kOff) {
                out << "<Assign><Day>" << d << "</Day><Shift>" << inst.shifts[s].id
                    << "</Shift></Assign>";
            }
        }
        out << "</Employee>\n";
    }
    out << "</Roster>\n";
    return out.str();
}

std::string toGrid(const Roster& roster) {
    const Instance& inst = roster.instance();
    std::ostringstream out;
    for (int e = 0; e < inst.numEmployees(); ++e) {
        out << inst.employees[e].id << " ";
        for (int d = 0; d < inst.horizonDays; ++d) {
            const int s = roster.at(e, d);
            out << (s == kOff ? std::string("-") : inst.shifts[s].id);
        }
        out << "\n";
    }
    return out.str();
}

void writeRosterFile(const Roster& roster, const std::string& path,
                     const std::string& instancePath) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw ParseError("cannot write file: " + path);
    }
    out << toRosterXml(roster, instancePath);
}

}  // namespace nursesolver
