#include "aspirationTests.h"
#include "search.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {
struct aspirationTestCase {
    std::string name;
    std::string fen;
    int depth;
};

void recordAspirationTest(std::ostream& output, const std::string& name, const std::string& fen, bool passed, const std::string& details, bool& allPassed, int& passedCount, int& failedCount) {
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

std::uint64_t median(std::vector<std::uint64_t> values) {
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

bool hasLegalMove(const positionState& pos, const std::optional<moveType>& moveData) {
    if (!moveData.has_value()) {
        return pos.legalMovesList().empty();
    }

    for (const auto& legalMove : pos.legalMovesList()) {
        if (legalMove.sameMove(*moveData)) {
            return true;
        }
    }

    return false;
}

void printBenchmark(std::ostream& output, const aspirationTestCase& testCase, int runs) {
    std::vector<std::uint64_t> enabledNodes;
    std::vector<std::uint64_t> disabledNodes;
    std::vector<std::uint64_t> enabledTime;
    std::vector<std::uint64_t> disabledTime;
    std::vector<std::uint64_t> enabledResearches;
    std::vector<std::uint64_t> enabledTtHits;

    for (int run = 0; run < runs; ++run) {
        positionState enabledPosition = parseFen(testCase.fen);
        searchRunResult enabledResult = runIterativeSearchForTesting(enabledPosition, testCase.depth, true);
        enabledNodes.push_back(enabledResult.stats.totalNodes);
        enabledTime.push_back(enabledResult.stats.elapsedMicroseconds);
        enabledResearches.push_back(enabledResult.stats.aspirationResearches);
        enabledTtHits.push_back(enabledResult.stats.ttHits);

        positionState disabledPosition = parseFen(testCase.fen);
        searchRunResult disabledResult = runIterativeSearchForTesting(disabledPosition, testCase.depth, false);
        disabledNodes.push_back(disabledResult.stats.totalNodes);
        disabledTime.push_back(disabledResult.stats.elapsedMicroseconds);
    }

    output << "[BENCH] " << testCase.name << " depth " << testCase.depth << ": enabled median nodes " << median(enabledNodes) << ", disabled median nodes " << median(disabledNodes) << ", enabled median time " << median(enabledTime) << " us, disabled median time " << median(disabledTime) << " us, enabled median re-searches " << median(enabledResearches) << ", enabled median TT hits " << median(enabledTtHits) << "\n";
}
}

bool runAspirationTests(std::ostream& output) {
    const std::vector<aspirationTestCase> testCases = {
        {"opening", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4},
        {"kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3},
        {"promotion race", "7k/P7/8/8/8/8/1p6/6K1 w - - 0 1", 4},
        {"forced mate", "6k1/5ppp/8/8/8/6Q1/5PPP/6K1 w - - 0 1", 4},
        {"checking position", "4k3/8/8/8/8/8/4R3/4K3 b - - 0 1", 3}};

    bool allPassed = true;
    int passedCount = 0;
    int failedCount = 0;
    std::uint64_t totalFailLow = 0;
    std::uint64_t totalFailHigh = 0;
    std::uint64_t maximumExpansions = 0;

    for (const auto& testCase : testCases) {
        positionState enabledPosition = parseFen(testCase.fen);
        searchRunResult enabledResult = runIterativeSearchForTesting(enabledPosition, testCase.depth, true);
        positionState disabledPosition = parseFen(testCase.fen);
        searchRunResult disabledResult = runIterativeSearchForTesting(disabledPosition, testCase.depth, false);
        bool enabledMoveIsLegal = hasLegalMove(enabledPosition, enabledResult.bestMove);
        bool disabledMoveIsLegal = hasLegalMove(disabledPosition, disabledResult.bestMove);
        bool equivalentScore = enabledResult.bestScore == disabledResult.bestScore;
        bool equivalentTerminalMoveState = enabledResult.bestMove.has_value() == disabledResult.bestMove.has_value();
        bool passed = equivalentScore && equivalentTerminalMoveState && enabledMoveIsLegal && disabledMoveIsLegal && enabledResult.stats.deepestCompletedIteration == testCase.depth;
        std::string details = "enabled score " + std::to_string(enabledResult.bestScore) + ", disabled score " + std::to_string(disabledResult.bestScore) + ", enabled move " + (enabledResult.bestMove.has_value() ? enabledResult.bestMove->uci() : "none") + ", disabled move " + (disabledResult.bestMove.has_value() ? disabledResult.bestMove->uci() : "none");
        recordAspirationTest(output, "enabled and disabled search equivalence: " + testCase.name, testCase.fen, passed, details, allPassed, passedCount, failedCount);
        totalFailLow += enabledResult.stats.aspirationFailLow;
        totalFailHigh += enabledResult.stats.aspirationFailHigh;
        maximumExpansions = std::max(maximumExpansions, enabledResult.stats.aspirationWindowExpansions);
    }

    const aspirationTestCase terminalCase = {"terminal stalemate", "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", 3};
    positionState terminalPosition = parseFen(terminalCase.fen);
    searchRunResult terminalResult = runIterativeSearchForTesting(terminalPosition, terminalCase.depth, true);
    bool terminalPassed = !terminalResult.bestMove.has_value() && terminalResult.bestScore == 0 && terminalResult.stats.deepestCompletedIteration == 0;
    recordAspirationTest(output, "terminal position handling", terminalCase.fen, terminalPassed, "best move " + (terminalResult.bestMove.has_value() ? terminalResult.bestMove->uci() : "none") + ", score " + std::to_string(terminalResult.bestScore) + ", completed depth " + std::to_string(terminalResult.stats.deepestCompletedIteration), allPassed, passedCount, failedCount);

    const aspirationTestCase mateCase = {"mate transition", "6k1/5ppp/8/8/8/6Q1/5PPP/6K1 w - - 0 1", 4};
    positionState aspirationMatePosition = parseFen(mateCase.fen);
    searchRunResult aspirationMateResult = runIterativeSearchForTesting(aspirationMatePosition, mateCase.depth, true);
    positionState disabledMatePosition = parseFen(mateCase.fen);
    searchRunResult disabledMateResult = runIterativeSearchForTesting(disabledMatePosition, mateCase.depth, false);
    bool matePassed = aspirationMateResult.bestScore == disabledMateResult.bestScore && std::abs(aspirationMateResult.bestScore) >= mateScore - mateCase.depth;
    recordAspirationTest(output, "mate-score transition", mateCase.fen, matePassed, "enabled score " + std::to_string(aspirationMateResult.bestScore) + ", disabled score " + std::to_string(disabledMateResult.bestScore), allPassed, passedCount, failedCount);

    const aspirationTestCase swingCase = {"evaluation swing", "7k/P7/8/8/8/8/1p6/6K1 w - - 0 1", 3};
    positionState shallowPosition = parseFen(swingCase.fen);
    searchRunResult shallowResult = runIterativeSearchForTesting(shallowPosition, 1, true);
    positionState deepPosition = parseFen(swingCase.fen);
    searchRunResult deepResult = runIterativeSearchForTesting(deepPosition, swingCase.depth, true);
    bool swingPassed = shallowResult.bestScore != deepResult.bestScore && deepResult.stats.deepestCompletedIteration == swingCase.depth;
    recordAspirationTest(output, "evaluation change between completed depths", swingCase.fen, swingPassed, "depth 1 score " + std::to_string(shallowResult.bestScore) + ", depth " + std::to_string(swingCase.depth) + " score " + std::to_string(deepResult.bestScore), allPassed, passedCount, failedCount);

    bool failLowPassed = totalFailLow > 0;
    bool failHighPassed = totalFailHigh > 0;
    bool expansionPassed = maximumExpansions > 1;
    recordAspirationTest(output, "fail-low detection", "multiple aspiration test positions", failLowPassed, "fail-low events " + std::to_string(totalFailLow), allPassed, passedCount, failedCount);
    recordAspirationTest(output, "fail-high detection", "multiple aspiration test positions", failHighPassed, "fail-high events " + std::to_string(totalFailHigh), allPassed, passedCount, failedCount);
    recordAspirationTest(output, "repeated aspiration widening", "multiple aspiration test positions", expansionPassed, "maximum window expansions " + std::to_string(maximumExpansions), allPassed, passedCount, failedCount);

    for (const auto& testCase : {testCases[0], testCases[1], testCases[2]}) {
        printBenchmark(output, testCase, 5);
    }

    output << "Aspiration test suite: " << (allPassed ? "PASS" : "FAIL") << " (" << passedCount << " passed, " << failedCount << " failed)\n";
    return allPassed;
}
