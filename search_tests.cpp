#include "search_tests.h"
#include "search.h"
#include <iostream>
#include <string>
#include <vector>

namespace {
void recordSearchTest(std::ostream& output, const std::string& name, const std::string& fen, bool passed, const std::string& details, bool& allPassed, int& passedCount, int& failedCount) {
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

bool hasMove(const std::vector<moveType>& moves, const std::string& uci, bool quiet, bool capture) {
    for (const auto& moveData : moves) {
        if (moveData.uci() == uci && (!quiet || moveData.captured == '.') && (!capture || moveData.captured != '.')) {
            return true;
        }
    }

    return false;
}
} // namespace

bool runSearchRegressionTests(std::ostream& output) {
    bool allPassed = true;
    int passedCount = 0;
    int failedCount = 0;

    const std::string checkmateFen = "7k/6Q1/6K1/8/8/8/8/8 b - - 0 1";
    positionState checkmate = parseFen(checkmateFen);
    int expectedMateScore = -mateScore + 4;
    int quiescenceMateScore = quiescence(checkmate, -infinity, infinity, 4);
    int negamaxMateScore = negamax(checkmate, 0, -infinity, infinity, 4);
    bool mateScorePassed = quiescenceMateScore == expectedMateScore && negamaxMateScore == expectedMateScore;
    recordSearchTest(output, "checkmate score consistency", checkmateFen, mateScorePassed, "expected " + std::to_string(expectedMateScore) + ", quiescence " + std::to_string(quiescenceMateScore) + ", negamax " + std::to_string(negamaxMateScore), allPassed, passedCount, failedCount);

    const std::string kingMoveFen = "4k3/4R3/8/8/8/8/8/4K3 b - - 0 1";
    positionState kingMove = parseFen(kingMoveFen);
    std::vector<moveType> kingMoveList = kingMove.legalMoves();
    int kingMoveStatic = evaluate(kingMove);
    int kingMoveScore = quiescence(kingMove, -infinity, infinity, 4);
    bool kingMovePassed = kingMove.inCheck() && !kingMoveList.empty() && kingMoveScore != kingMoveStatic;
    recordSearchTest(output, "direct check quiet king evasions", kingMoveFen, kingMovePassed, "stand-pat " + std::to_string(kingMoveStatic) + ", quiescence " + std::to_string(kingMoveScore), allPassed, passedCount, failedCount);

    const std::string quietBlockFen = "3qk3/8/8/8/8/8/4R3/3QK3 b - - 0 1";
    positionState quietBlock = parseFen(quietBlockFen);
    std::vector<moveType> quietBlockMoves = quietBlock.legalMoves();
    int quietBlockStatic = evaluate(quietBlock);
    int quietBlockScore = quiescence(quietBlock, -infinity, infinity, 4);
    bool quietBlockPassed = quietBlock.inCheck() && hasMove(quietBlockMoves, "d8e7", true, false) && quietBlockScore != quietBlockStatic;
    recordSearchTest(output, "quiet check interposition", quietBlockFen, quietBlockPassed, "stand-pat " + std::to_string(quietBlockStatic) + ", quiescence " + std::to_string(quietBlockScore), allPassed, passedCount, failedCount);

    const std::string doubleCheckFen = "4k3/8/8/1B6/8/8/4R3/4K3 b - - 0 1";
    positionState doubleCheck = parseFen(doubleCheckFen);
    std::vector<moveType> doubleCheckMoves = doubleCheck.legalMoves();
    int doubleCheckStatic = evaluate(doubleCheck);
    int doubleCheckScore = quiescence(doubleCheck, -infinity, infinity, 4);
    bool onlyKingMoves = !doubleCheckMoves.empty();

    for (const auto& moveData : doubleCheckMoves) {
        if (moveData.fromSq != *doubleCheck.kingSquare(black)) {
            onlyKingMoves = false;
        }
    }

    bool doubleCheckPassed = doubleCheck.inCheck() && onlyKingMoves && doubleCheckScore != doubleCheckStatic;
    recordSearchTest(output, "double check king-only evasions", doubleCheckFen, doubleCheckPassed, "legal moves " + std::to_string(doubleCheckMoves.size()) + ", stand-pat " + std::to_string(doubleCheckStatic) + ", quiescence " + std::to_string(doubleCheckScore), allPassed, passedCount, failedCount);

    const std::string captureEvasionFen = "4k3/4R3/8/8/8/8/8/K7 b - - 0 1";
    positionState captureEvasion = parseFen(captureEvasionFen);
    std::vector<moveType> captureEvasionMoves = captureEvasion.legalMoves();
    bool captureEvasionPassed = captureEvasion.inCheck() && hasMove(captureEvasionMoves, "e8e7", false, true);
    recordSearchTest(output, "checking-piece capture evasion", captureEvasionFen, captureEvasionPassed, "e8e7 was not found as a legal capture evasion", allPassed, passedCount, failedCount);

    const std::string discoveredCheckFen = "4k3/8/8/8/8/8/4B3/4R2K w - - 0 1";
    positionState discoveredCheck = parseFen(discoveredCheckFen);
    std::vector<moveType> discoveredMoves = discoveredCheck.legalMoves();
    bool discoveredMoveFound = false;
    bool discoveredResponseResolved = false;

    for (const auto& moveData : discoveredMoves) {
        if (moveData.uci() == "e2f3") {
            positionState child = discoveredCheck.makeMove(moveData);
            int childStatic = evaluate(child);
            int childQuiescence = quiescence(child, -infinity, infinity, 5);
            discoveredMoveFound = child.inCheck(black);
            discoveredResponseResolved = childQuiescence != childStatic;
            break;
        }
    }

    bool discoveredCheckPassed = discoveredMoveFound && discoveredResponseResolved;
    recordSearchTest(output, "discovered check response", discoveredCheckFen, discoveredCheckPassed, "the e2f3 discovered check was not resolved by quiescence", allPassed, passedCount, failedCount);

    int boundedAlpha = -100;
    int boundedBeta = 100;
    int boundedScore = quiescence(quietBlock, boundedAlpha, boundedBeta, 4);
    bool boundsPassed = boundedScore >= boundedAlpha && boundedScore <= boundedBeta;
    recordSearchTest(output, "quiescence alpha-beta bounds", quietBlockFen, boundsPassed, "expected score within [-100, 100], actual " + std::to_string(boundedScore), allPassed, passedCount, failedCount);

    int guardAlpha = -123;
    int guardScore = quiescence(quietBlock, guardAlpha, 456, 64);
    bool guardPassed = guardScore == guardAlpha;
    recordSearchTest(output, "unresolved-check recursion guard", quietBlockFen, guardPassed, "expected alpha bound -123 at the guard, actual " + std::to_string(guardScore), allPassed, passedCount, failedCount);

    output << "Search regression suite: " << (allPassed ? "PASS" : "FAIL") << " (" << passedCount << " passed, " << failedCount << " failed)\n";
    return allPassed;
}
