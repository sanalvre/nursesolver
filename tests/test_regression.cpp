#include "doctest.h"

#include "nursesolver/evaluator.hpp"
#include "nursesolver/parser.hpp"

#include <filesystem>
#include <string>

using namespace nursesolver;
namespace fs = std::filesystem;

#ifndef NURSESOLVER_TEST_DATA_DIR
#define NURSESOLVER_TEST_DATA_DIR "."
#endif

// Each bundled solution file is a published best-known roster whose objective is
// encoded in its name (Instance<N>.<value>.roster). Scoring it must reproduce
// that value exactly and report the roster feasible. This validates the parser,
// the model, and the cost function together against an external reference.
TEST_CASE("published best-known solutions score their reported objective") {
    const fs::path dir = std::string(NURSESOLVER_TEST_DATA_DIR);
    const fs::path solutions = dir / "solutions";
    REQUIRE(fs::exists(solutions));

    int checked = 0;
    for (const auto& entry : fs::directory_iterator(solutions)) {
        const std::string name = entry.path().filename().string();
        const std::size_t firstDot = name.find('.');
        const std::size_t secondDot = name.find('.', firstDot + 1);
        const std::string instanceName = name.substr(0, firstDot);
        const long long expected =
            std::stoll(name.substr(firstDot + 1, secondDot - firstDot - 1));

        const Instance in = loadInstanceFile((dir / "instances" / (instanceName + ".txt")).string());
        const Roster roster = loadRosterFile(entry.path().string(), in);
        const Evaluation ev = evaluate(roster);

        CAPTURE(name);
        CHECK(ev.feasible());
        CHECK(ev.softCost == expected);
        ++checked;
    }
    CHECK(checked >= 12);
}
