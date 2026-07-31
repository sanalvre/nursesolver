#include "doctest.h"

#include "nursesolver/evaluator.hpp"
#include "nursesolver/io.hpp"
#include "nursesolver/parser.hpp"

#include <string>

using namespace nursesolver;

#ifndef NURSESOLVER_TEST_DATA_DIR
#define NURSESOLVER_TEST_DATA_DIR "."
#endif

// Writing a roster to XML and parsing it back must yield the same assignments,
// and therefore the same score.
TEST_CASE("roster XML round-trips through the writer and parser") {
    const std::string dir = std::string(NURSESOLVER_TEST_DATA_DIR);
    const Instance in = loadInstanceFile(dir + "/instances/Instance1.txt");
    const Roster original = loadRosterFile(dir + "/solutions/Instance1.607.roster", in);

    const std::string xml = toRosterXml(original, "Instance1.txt");
    const Roster reparsed = parseRosterXml(xml, in);

    for (int e = 0; e < in.numEmployees(); ++e) {
        for (int d = 0; d < in.horizonDays; ++d) {
            REQUIRE(reparsed.at(e, d) == original.at(e, d));
        }
    }
    CHECK(evaluate(reparsed).softCost == evaluate(original).softCost);
}
