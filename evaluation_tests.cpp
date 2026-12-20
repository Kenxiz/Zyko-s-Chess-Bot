#include "evaluation_tests.h"
#include "constants.h"
#include "core.h"
#include <iostream>
#include <string>
#include <vector>

namespace {
void recordEvaluationTest(std::ostream& output, const std::string& name, bool passed, const std::string& details, bool& allPassed, int& passedCount, int& failedCount) {
    output << (passed ? "[PASS] " : "[FAIL] ") << name;

    if (!passed) {
        output << "\n       " << details;
        allPassed = false;
        failedCount++;
    } else {
        passedCount++;
    }

    output << "\n";
}

} // namespace

bool runEvaluationTests(std::ostream& output) {
    bool allPassed = true;
    int passedCount = 0;
    int failedCount = 0;

    clearEvaluationCache();

    int d4 = strToSq("d4");
    int d2 = strToSq("d2");
    int e4 = strToSq("e4");
    int e5 = strToSq("e5");
    int e6 = strToSq("e6");
    int d5 = strToSq("d5");
    int f4 = strToSq("f4");
    int e3 = strToSq("e3");
    int a4 = strToSq("a4");

    int doubledScore = evaluatePawnStructure({d4, d5}, {});
    int separatedScore = evaluatePawnStructure({d4, e5}, {});
    recordEvaluationTest(output, "doubled pawn penalty", doubledScore < separatedScore, "doubled score " + std::to_string(doubledScore) + ", separated score " + std::to_string(separatedScore), allPassed, passedCount, failedCount);

    int isolatedScore = evaluatePawnStructure({d4, f4}, {});
    int connectedScore = evaluatePawnStructure({d4, e4}, {});
    recordEvaluationTest(output, "connected pawns avoid isolation penalties", connectedScore > isolatedScore, "connected score " + std::to_string(connectedScore) + ", isolated score " + std::to_string(isolatedScore), allPassed, passedCount, failedCount);

    int passedScore = evaluatePawnStructure({d2, e4}, {e3});
    int blockedScore = evaluatePawnStructure({d2, e4}, {e5});
    recordEvaluationTest(output, "enemy pawn behind does not block passed status", passedScore > blockedScore, "behind score " + std::to_string(passedScore) + ", ahead score " + std::to_string(blockedScore), allPassed, passedCount, failedCount);

    int earlierPassedScore = evaluatePawnStructure({e4}, {});
    int advancedScore = evaluatePawnStructure({e6}, {});
    recordEvaluationTest(output, "advanced passed pawn receives a larger bonus", advancedScore > earlierPassedScore, "advanced score " + std::to_string(advancedScore) + ", earlier score " + std::to_string(earlierPassedScore), allPassed, passedCount, failedCount);

    int endgameScore = evaluatePawnStructure({e6}, {}, true);
    recordEvaluationTest(output, "endgame passed pawn incentive", endgameScore > advancedScore, "endgame score " + std::to_string(endgameScore) + ", normal score " + std::to_string(advancedScore), allPassed, passedCount, failedCount);

    const std::string whiteFen = "4k3/8/8/8/4P3/8/8/4K3 w - - 0 1";
    const std::string mirroredFen = "4k3/8/8/4p3/8/8/8/4K3 b - - 0 1";
    positionState whitePosition = parseFen(whiteFen);
    positionState mirroredPosition = parseFen(mirroredFen);
    int whiteScore = evaluate(whitePosition);
    int mirroredScore = evaluate(mirroredPosition);
    mirroredPosition.side = white;
    int fixedSideMirroredScore = evaluate(mirroredPosition);
    bool mirrorPassed = whiteScore == mirroredScore && whiteScore == -fixedSideMirroredScore;
    recordEvaluationTest(output, "mirrored pawn evaluation", mirrorPassed, "white score " + std::to_string(whiteScore) + ", mirrored side score " + std::to_string(mirroredScore) + ", fixed side score " + std::to_string(fixedSideMirroredScore), allPassed, passedCount, failedCount);

    const std::string edgePawnFen = "4k3/8/8/8/P7/8/8/4K3 w - - 0 1";
    positionState edgePawn = parseFen(edgePawnFen);
    int edgePawnScore = evaluate(edgePawn);
    int expectedPstDifference = pstPawn[e4] - pstPawn[a4];
    int actualPstDifference = whiteScore - edgePawnScore;
    bool pstPassed = actualPstDifference == expectedPstDifference;
    recordEvaluationTest(output, "pawn piece-square table contribution", pstPassed, "expected difference " + std::to_string(expectedPstDifference) + ", actual difference " + std::to_string(actualPstDifference), allPassed, passedCount, failedCount);

    const std::string materialFen = "3qk3/8/8/8/8/8/4P3/4K3 w - - 0 1";
    positionState materialPosition = parseFen(materialFen);
    int materialScore = evaluate(materialPosition);
    recordEvaluationTest(output, "passed pawn does not outweigh queen material", materialScore < 0, "material score " + std::to_string(materialScore), allPassed, passedCount, failedCount);

    positionState cachePosition = parseFen(whiteFen);
    clearEvaluationCache();
    int cachedFirstScore = evaluate(cachePosition);
    cachePosition.board[e4] = '.';
    cachePosition.board[e5] = 'P';
    int cachedChangedScore = evaluate(cachePosition);
    int cachedRepeatScore = evaluate(cachePosition);
    bool cachePassed = cachedChangedScore != cachedFirstScore && cachedRepeatScore == cachedChangedScore;
    recordEvaluationTest(output, "evaluation cache follows changed position keys", cachePassed, "first score " + std::to_string(cachedFirstScore) + ", changed score " + std::to_string(cachedChangedScore) + ", repeated score " + std::to_string(cachedRepeatScore), allPassed, passedCount, failedCount);

    output << "Evaluation test suite: " << (allPassed ? "PASS" : "FAIL") << " (" << passedCount << " passed, " << failedCount << " failed)\n";
    return allPassed;
}
