#include "doctest.h"

#include "nursesolver/evaluator.hpp"
#include "nursesolver/local_search.hpp"
#include "nursesolver/parser.hpp"

#include <random>
#include <string>

using namespace nursesolver;

#ifndef NURSESOLVER_TEST_DATA_DIR
#define NURSESOLVER_TEST_DATA_DIR "."
#endif

// The incremental totals kept by SearchState must always agree with a full
// evaluation of the same roster. Drift here would let the search optimize a
// score that does not match the real objective.
TEST_CASE("incremental scoring matches full evaluation after random changes") {
    const std::string path = std::string(NURSESOLVER_TEST_DATA_DIR) + "/instances/Instance3.txt";
    const Instance in = loadInstanceFile(path);
    SearchState state(in, 100000);

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> day(0, in.horizonDays - 1);
    std::uniform_int_distribution<int> emp(0, in.numEmployees() - 1);
    std::uniform_int_distribution<int> shift(-1, in.numShifts() - 1);

    for (int i = 0; i < 4000; ++i) {
        state.apply(emp(rng), day(rng), shift(rng));
        if (i % 200 == 0) {
            const Evaluation full = evaluate(state.roster());
            REQUIRE(state.hardTotal() == full.hard.total());
            REQUIRE(state.softCost() == full.softCost);
        }
    }
}
