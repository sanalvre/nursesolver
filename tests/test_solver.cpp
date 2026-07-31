#include "doctest.h"

#include "nursesolver/evaluator.hpp"
#include "nursesolver/local_search.hpp"
#include "nursesolver/parser.hpp"

#include <string>

using namespace nursesolver;

#ifndef NURSESOLVER_TEST_DATA_DIR
#define NURSESOLVER_TEST_DATA_DIR "."
#endif

// The result a solver reports must be the true score of the roster it returns.
TEST_CASE("solver result is consistent with a fresh evaluation") {
    const std::string path = std::string(NURSESOLVER_TEST_DATA_DIR) + "/instances/Instance1.txt";
    const Instance in = loadInstanceFile(path);

    LocalSearchSolver solver;
    SolveParams params;
    params.seed = 1;
    params.timeLimitSeconds = 3.0;
    const SolveResult result = solver.solve(in, params);

    const Evaluation fresh = evaluate(result.roster);
    CHECK(fresh.hard.total() == result.evaluation.hard.total());
    CHECK(fresh.softCost == result.evaluation.softCost);
}

// On the smallest instance the local search reliably reaches a feasible roster.
TEST_CASE("solver reaches a feasible roster on the smallest instance") {
    const std::string path = std::string(NURSESOLVER_TEST_DATA_DIR) + "/instances/Instance1.txt";
    const Instance in = loadInstanceFile(path);

    LocalSearchSolver solver;
    SolveParams params;
    params.seed = 1;
    params.timeLimitSeconds = 5.0;
    const SolveResult result = solver.solve(in, params);

    CHECK(result.evaluation.feasible());
}
