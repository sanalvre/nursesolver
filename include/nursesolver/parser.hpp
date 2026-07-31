#pragma once

#include "nursesolver/model.hpp"
#include "nursesolver/roster.hpp"

#include <stdexcept>
#include <string>

namespace nursesolver {

// Thrown when input does not conform to the expected format.
class ParseError : public std::runtime_error {
  public:
    explicit ParseError(const std::string& message) : std::runtime_error(message) {}
};

// Parse an instance from Curtois text format.
Instance parseInstanceText(const std::string& text);

// Parse an instance file from disk.
Instance loadInstanceFile(const std::string& path);

// Parse a .roster XML solution against a known instance.
Roster parseRosterXml(const std::string& xml, const Instance& instance);

// Parse a .roster solution file from disk.
Roster loadRosterFile(const std::string& path, const Instance& instance);

}  // namespace nursesolver
