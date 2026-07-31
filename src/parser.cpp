#include "nursesolver/parser.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace nursesolver {

namespace {

std::string trim(const std::string& s) {
    std::size_t begin = 0;
    std::size_t end = s.size();
    while (begin < end && (s[begin] == ' ' || s[begin] == '\t' || s[begin] == '\r')) {
        ++begin;
    }
    while (end > begin && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        --end;
    }
    return s.substr(begin, end - begin);
}

std::vector<std::string> split(const std::string& s, char delimiter) {
    std::vector<std::string> parts;
    std::string current;
    std::istringstream stream(s);
    while (std::getline(stream, current, delimiter)) {
        parts.push_back(trim(current));
    }
    return parts;
}

int toInt(const std::string& s, const std::string& context) {
    try {
        return std::stoi(s);
    } catch (const std::exception&) {
        throw ParseError("expected integer in " + context + ", got '" + s + "'");
    }
}

// Lines grouped by the SECTION_ header that introduced them.
using Sections = std::unordered_map<std::string, std::vector<std::string>>;

Sections bucketBySection(const std::string& text) {
    Sections sections;
    std::vector<std::string>* current = nullptr;
    std::istringstream stream(text);
    std::string raw;
    while (std::getline(stream, raw)) {
        std::string line = trim(raw);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (line.rfind("SECTION_", 0) == 0) {
            current = &sections[line];
            continue;
        }
        if (current != nullptr) {
            current->push_back(line);
        }
    }
    return sections;
}

int requireSingleInt(const Sections& sections, const std::string& name) {
    auto it = sections.find(name);
    if (it == sections.end() || it->second.empty()) {
        throw ParseError("missing section " + name);
    }
    return toInt(it->second.front(), name);
}

const std::vector<std::string>& sectionLines(const Sections& sections, const std::string& name) {
    static const std::vector<std::string> empty;
    auto it = sections.find(name);
    return it == sections.end() ? empty : it->second;
}

}  // namespace

Instance parseInstanceText(const std::string& text) {
    const Sections sections = bucketBySection(text);
    Instance inst;
    inst.horizonDays = requireSingleInt(sections, "SECTION_HORIZON");
    if (inst.horizonDays <= 0) {
        throw ParseError("horizon must be positive");
    }

    std::unordered_map<std::string, int> shiftIndex;
    for (const std::string& line : sectionLines(sections, "SECTION_SHIFTS")) {
        const std::vector<std::string> f = split(line, ',');
        if (f.size() < 2) {
            throw ParseError("malformed shift line: " + line);
        }
        Shift shift;
        shift.id = f[0];
        shift.lengthMinutes = toInt(f[1], "shift length");
        shiftIndex[shift.id] = static_cast<int>(inst.shifts.size());
        inst.shifts.push_back(std::move(shift));
    }
    if (inst.shifts.empty()) {
        throw ParseError("instance has no shifts");
    }
    // Resolve forbidden successions once all shift ids are known.
    {
        std::size_t index = 0;
        for (const std::string& line : sectionLines(sections, "SECTION_SHIFTS")) {
            const std::vector<std::string> f = split(line, ',');
            if (f.size() >= 3 && !f[2].empty()) {
                for (const std::string& other : split(f[2], '|')) {
                    if (other.empty()) {
                        continue;
                    }
                    auto it = shiftIndex.find(other);
                    if (it == shiftIndex.end()) {
                        throw ParseError("unknown shift in succession list: " + other);
                    }
                    inst.shifts[index].cannotFollow.push_back(it->second);
                }
            }
            ++index;
        }
    }

    std::unordered_map<std::string, int> employeeIndex;
    for (const std::string& line : sectionLines(sections, "SECTION_STAFF")) {
        const std::vector<std::string> f = split(line, ',');
        if (f.size() != 8) {
            throw ParseError("staff line needs 8 fields: " + line);
        }
        Employee e;
        e.id = f[0];
        e.maxShifts.assign(inst.shifts.size(), inst.horizonDays);
        for (const std::string& token : split(f[1], '|')) {
            const std::vector<std::string> kv = split(token, '=');
            if (kv.size() != 2) {
                throw ParseError("malformed max-shifts entry: " + token);
            }
            auto it = shiftIndex.find(kv[0]);
            if (it == shiftIndex.end()) {
                throw ParseError("unknown shift in max-shifts: " + kv[0]);
            }
            e.maxShifts[it->second] = toInt(kv[1], "max shifts");
        }
        e.maxTotalMinutes = toInt(f[2], "max total minutes");
        e.minTotalMinutes = toInt(f[3], "min total minutes");
        e.maxConsecutiveShifts = toInt(f[4], "max consecutive shifts");
        e.minConsecutiveShifts = toInt(f[5], "min consecutive shifts");
        e.minConsecutiveDaysOff = toInt(f[6], "min consecutive days off");
        e.maxWeekends = toInt(f[7], "max weekends");
        e.dayOff.assign(inst.horizonDays, 0);
        employeeIndex[e.id] = static_cast<int>(inst.employees.size());
        inst.employees.push_back(std::move(e));
    }
    if (inst.employees.empty()) {
        throw ParseError("instance has no staff");
    }

    auto findEmployee = [&](const std::string& id) {
        auto it = employeeIndex.find(id);
        if (it == employeeIndex.end()) {
            throw ParseError("unknown employee: " + id);
        }
        return it->second;
    };
    auto findShift = [&](const std::string& id) {
        auto it = shiftIndex.find(id);
        if (it == shiftIndex.end()) {
            throw ParseError("unknown shift: " + id);
        }
        return it->second;
    };
    auto checkDay = [&](int day, const std::string& context) {
        if (day < 0 || day >= inst.horizonDays) {
            throw ParseError("day out of range in " + context);
        }
        return day;
    };

    for (const std::string& line : sectionLines(sections, "SECTION_DAYS_OFF")) {
        const std::vector<std::string> f = split(line, ',');
        if (f.size() < 2) {
            throw ParseError("malformed days-off line: " + line);
        }
        Employee& e = inst.employees[findEmployee(f[0])];
        for (std::size_t i = 1; i < f.size(); ++i) {
            e.dayOff[checkDay(toInt(f[i], "day off"), "days off")] = 1;
        }
    }

    auto parseRequests = [&](const std::string& name, std::vector<Request>& out) {
        for (const std::string& line : sectionLines(sections, name)) {
            const std::vector<std::string> f = split(line, ',');
            if (f.size() != 4) {
                throw ParseError("request line needs 4 fields: " + line);
            }
            Request r;
            r.employee = findEmployee(f[0]);
            r.day = checkDay(toInt(f[1], "request day"), name);
            r.shift = findShift(f[2]);
            r.weight = toInt(f[3], "request weight");
            out.push_back(r);
        }
    };
    parseRequests("SECTION_SHIFT_ON_REQUESTS", inst.shiftOn);
    parseRequests("SECTION_SHIFT_OFF_REQUESTS", inst.shiftOff);

    inst.cover.assign(static_cast<std::size_t>(inst.horizonDays) * inst.numShifts(), Cover{});
    for (const std::string& line : sectionLines(sections, "SECTION_COVER")) {
        const std::vector<std::string> f = split(line, ',');
        if (f.size() != 5) {
            throw ParseError("cover line needs 5 fields: " + line);
        }
        const int day = checkDay(toInt(f[0], "cover day"), "cover");
        const int shift = findShift(f[1]);
        Cover& c = inst.coverAt(day, shift);
        c.requirement = toInt(f[2], "cover requirement");
        c.weightUnder = toInt(f[3], "cover weight under");
        c.weightOver = toInt(f[4], "cover weight over");
    }

    return inst;
}

namespace {

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw ParseError("cannot open file: " + path);
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

}  // namespace

Instance loadInstanceFile(const std::string& path) {
    return parseInstanceText(readFile(path));
}

Roster parseRosterXml(const std::string& xml, const Instance& instance) {
    std::unordered_map<std::string, int> employeeIndex;
    for (int i = 0; i < instance.numEmployees(); ++i) {
        employeeIndex[instance.employees[i].id] = i;
    }
    std::unordered_map<std::string, int> shiftIndex;
    for (int i = 0; i < instance.numShifts(); ++i) {
        shiftIndex[instance.shifts[i].id] = i;
    }

    Roster roster(instance);
    const std::string openTag = "<Employee ID=\"";
    std::size_t pos = xml.find(openTag);
    while (pos != std::string::npos) {
        const std::size_t idStart = pos + openTag.size();
        const std::size_t idEnd = xml.find('"', idStart);
        if (idEnd == std::string::npos) {
            throw ParseError("unterminated employee id in roster");
        }
        const std::string employeeId = xml.substr(idStart, idEnd - idStart);
        auto empIt = employeeIndex.find(employeeId);
        if (empIt == employeeIndex.end()) {
            throw ParseError("roster references unknown employee: " + employeeId);
        }

        std::size_t blockEnd = xml.find("</Employee>", idEnd);
        if (blockEnd == std::string::npos) {
            blockEnd = xml.size();
        }

        std::size_t dayPos = xml.find("<Day>", idEnd);
        while (dayPos != std::string::npos && dayPos < blockEnd) {
            const std::size_t dayEnd = xml.find("</Day>", dayPos);
            const std::size_t shiftPos = xml.find("<Shift>", dayEnd);
            const std::size_t shiftEnd = xml.find("</Shift>", shiftPos);
            if (dayEnd == std::string::npos || shiftPos == std::string::npos ||
                shiftEnd == std::string::npos || shiftPos > blockEnd) {
                throw ParseError("malformed assignment in roster");
            }
            const int day =
                toInt(trim(xml.substr(dayPos + 5, dayEnd - (dayPos + 5))), "roster day");
            const std::string shiftId = trim(xml.substr(shiftPos + 7, shiftEnd - (shiftPos + 7)));
            auto shiftIt = shiftIndex.find(shiftId);
            if (shiftIt == shiftIndex.end()) {
                throw ParseError("roster references unknown shift: " + shiftId);
            }
            if (day < 0 || day >= instance.horizonDays) {
                throw ParseError("roster day out of range");
            }
            roster.set(empIt->second, day, shiftIt->second);
            dayPos = xml.find("<Day>", shiftEnd);
        }
        pos = xml.find(openTag, blockEnd);
    }
    return roster;
}

Roster loadRosterFile(const std::string& path, const Instance& instance) {
    return parseRosterXml(readFile(path), instance);
}

}  // namespace nursesolver
