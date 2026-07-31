#include "nursesolver/io.hpp"
#include "nursesolver/local_search.hpp"
#include "nursesolver/parser.hpp"
#include "nursesolver/validator.hpp"

#include <cstring>
#include <iostream>
#include <string>

namespace {

using namespace nursesolver;

void printUsage() {
    std::cerr << "usage:\n"
              << "  nursesolver solve <instance> [--seed N] [--time S] [--out FILE]\n"
              << "  nursesolver validate <instance> <solution>\n"
              << "  nursesolver score <instance> <solution>\n";
}

int runSolve(int argc, char** argv) {
    if (argc < 3) {
        printUsage();
        return 2;
    }
    SolveParams params;
    std::string outPath;
    const std::string instancePath = argv[2];
    for (int i = 3; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--seed" && i + 1 < argc) {
            params.seed = static_cast<unsigned>(std::stoul(argv[++i]));
        } else if (arg == "--time" && i + 1 < argc) {
            params.timeLimitSeconds = std::stod(argv[++i]);
        } else if (arg == "--out" && i + 1 < argc) {
            outPath = argv[++i];
        } else {
            std::cerr << "unknown option: " << arg << "\n";
            return 2;
        }
    }

    const Instance instance = loadInstanceFile(instancePath);
    LocalSearchSolver solver;
    const SolveResult result = solver.solve(instance, params);

    std::cout << "solver: " << solver.name() << "\n";
    std::cout << (result.evaluation.feasible() ? "feasible" : "infeasible") << "\n";
    std::cout << "objective: " << result.evaluation.softCost << "\n";
    if (!result.evaluation.feasible()) {
        std::cout << "hard violations: " << result.evaluation.hard.total() << "\n";
    }
    if (!outPath.empty()) {
        writeRosterFile(result.roster, outPath, instancePath);
        std::cout << "written: " << outPath << "\n";
    }
    return 0;
}

int runReport(int argc, char** argv, bool scoreOnly) {
    if (argc < 4) {
        printUsage();
        return 2;
    }
    const Instance instance = loadInstanceFile(argv[2]);
    const Roster roster = loadRosterFile(argv[3], instance);
    if (scoreOnly) {
        std::cout << evaluate(roster).softCost << "\n";
    } else {
        std::cout << report(roster);
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage();
        return 2;
    }
    try {
        const std::string command = argv[1];
        if (command == "solve") {
            return runSolve(argc, argv);
        }
        if (command == "validate") {
            return runReport(argc, argv, false);
        }
        if (command == "score") {
            return runReport(argc, argv, true);
        }
        printUsage();
        return 2;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
