#include "pvsTests.h"
#include "search.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

int referenceNegamax(positionState& pos, int depth, int alpha, int beta, int ply);

namespace {
struct pvsTestCase {
    std::string name;
    std::string fen;
    int depth;
};

void recordPvsTest(std::ostream& output, const std::string& name, const std::string& fen, bool passed, const std::string& details, bool& allPassed, int& passedCount, int& failedCount) {
    output << (passed ? "[PASS] " : "[FAIL] ") << name;

    if (!passed) {
        output << "\n       FEN: " << fen << "\n       " << details;
        allPassed = false;
        failedCount++;
    } else {
        passedCount++;
    }

    output << "\n";
}

std::map<std::string, int> rootScores(positionState& pos, int depth, bool usePvs) {
    clearSearchTables();
    std::map<std::string, int> scores;

    for (const auto& moveData : orderedMoves(pos, 0)) {
        positionState child = pos.makeMove(moveData);
        int score = usePvs ? -negamax(child, depth - 1, -infinity, infinity, 1) : -referenceNegamax(child, depth - 1, -infinity, infinity, 1);
        scores[moveData.uci()] = score;
    }

    return scores;
}

std::set<std::string> bestMoves(const std::map<std::string, int>& scores, int& bestScore) {
    std::set<std::string> moves;
    bestScore = -infinity;

    for (const auto& [uci, score] : scores) {
        if (score > bestScore) {
            bestScore = score;
            moves.clear();
            moves.insert(uci);
        } else if (score == bestScore) {
            moves.insert(uci);
        }
    }

    return moves;
}

std::uint64_t median(std::vector<std::uint64_t> values) {
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

void printBenchmark(std::ostream& output, const pvsTestCase& testCase, int runs) {
    std::vector<std::uint64_t> referenceNodes;
    std::vector<std::uint64_t> pvsNodes;
    std::vector<std::uint64_t> referenceTime;
    std::vector<std::uint64_t> pvsTime;

    for (int run = 0; run < runs; ++run) {
        positionState referencePosition = parseFen(testCase.fen);
        searchRunResult referenceResult = runSearchForTesting(referencePosition, testCase.depth, false);
        referenceNodes.push_back(referenceResult.stats.totalNodes);
        referenceTime.push_back(referenceResult.stats.elapsedMicroseconds);

        positionState pvsPosition = parseFen(testCase.fen);
        searchRunResult pvsResult = runSearchForTesting(pvsPosition, testCase.depth, true);
        pvsNodes.push_back(pvsResult.stats.totalNodes);
        pvsTime.push_back(pvsResult.stats.elapsedMicroseconds);
    }

    output << "[BENCH] " << testCase.name << " depth " << testCase.depth << ": reference median nodes " << median(referenceNodes) << ", PVS median nodes " << median(pvsNodes) << ", reference median time " << median(referenceTime) << " us, PVS median time " << median(pvsTime) << " us\n";
}
}

bool runPvsTests(std::ostream& output) {
    const std::vector<pvsTestCase> testCases = {
        {"opening", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 3},
        {"middlegame", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3},
        {"checking sequence", "4k3/8/8/8/8/8/4R3/4K3 b - - 0 1", 3},
        {"promotion", "7k/P7/8/8/8/8/8/6K1 w - - 0 1", 3},
        {"stalemate", "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", 2},
        {"forced mate", "6k1/5ppp/8/8/8/6Q1/5PPP/6K1 w - - 0 1", 3}};

    bool allPassed = true;
    int passedCount = 0;
    int failedCount = 0;

    for (const auto& testCase : testCases) {
        positionState position = parseFen(testCase.fen);
        std::map<std::string, int> pvsScores = rootScores(position, testCase.depth, true);
        std::map<std::string, int> referenceScores = rootScores(position, testCase.depth, false);
        int pvsBestScore = 0;
        int referenceBestScore = 0;
        std::set<std::string> pvsBestMoves = bestMoves(pvsScores, pvsBestScore);
        std::set<std::string> referenceBestMoves = bestMoves(referenceScores, referenceBestScore);
        bool scoresMatch = pvsScores == referenceScores;
        bool bestMovesMatch = pvsBestMoves == referenceBestMoves;
        bool passed = scoresMatch && bestMovesMatch && pvsBestScore == referenceBestScore;
        recordPvsTest(output, testCase.name, testCase.fen, passed, "PVS best score " + std::to_string(pvsBestScore) + ", reference best score " + std::to_string(referenceBestScore), allPassed, passedCount, failedCount);
    }

    positionState reSearchPosition = parseFen(testCases[0].fen);
    searchRunResult reSearchResult = runSearchForTesting(reSearchPosition, 4, true);
    bool reSearchPassed = reSearchResult.stats.pvsNullWindowSearches > 0 && reSearchResult.stats.pvsFullWindowResearches > 0;
    recordPvsTest(output, "null-window and full-window re-search diagnostics", testCases[0].fen, reSearchPassed, "null-window searches " + std::to_string(reSearchResult.stats.pvsNullWindowSearches) + ", full-window re-searches " + std::to_string(reSearchResult.stats.pvsFullWindowResearches), allPassed, passedCount, failedCount);

    for (const auto& testCase : {testCases[0], testCases[1], testCases[3]}) {
        printBenchmark(output, testCase, 5);
    }

    output << "PVS test suite: " << (allPassed ? "PASS" : "FAIL") << " (" << passedCount << " passed, " << failedCount << " failed)\n";
    return allPassed;
}
