#pragma once
#include "core.h"
#include <cstdint>
#include <vector>
#include <optional>
#include <utility>

struct searchStats {
    std::uint64_t regularSearchNodes = 0;
    std::uint64_t quiescenceNodes = 0;
    std::uint64_t totalNodes = 0;
    std::uint64_t ttProbes = 0;
    std::uint64_t ttHits = 0;
    std::uint64_t betaCutoffs = 0;
    std::uint64_t pvsNullWindowSearches = 0;
    std::uint64_t pvsFullWindowResearches = 0;
    std::uint64_t aspirationFailLow = 0;
    std::uint64_t aspirationFailHigh = 0;
    std::uint64_t aspirationResearches = 0;
    std::uint64_t aspirationWindowExpansions = 0;
    std::uint64_t elapsedMicroseconds = 0;
    double nodesPerSecond = 0.0;
    double ttHitPercentage = 0.0;
    int deepestCompletedIteration = 0;
};

struct searchRunResult {
    std::optional<moveType> bestMove;
    int bestScore = 0;
    searchStats stats;
};

int moveOrderScore(const moveType& moveData, int ply, const std::optional<moveType>& ttMove = std::nullopt);
std::vector<moveType> orderedMoves(const positionState& pos, int ply, const std::optional<moveType>& ttMove = std::nullopt);
int quiescence(positionState& pos, int alpha, int beta, int ply = 0);
int negamax(positionState& pos, int depth, int alpha, int beta, int ply = 0);
std::pair<std::optional<moveType>, int> findBestMove(positionState& pos, int depth);
searchStats getLastSearchStats();
void clearSearchTables();
searchRunResult runSearchForTesting(positionState& pos, int depth, bool usePvs);
searchRunResult runIterativeSearchForTesting(positionState& pos, int depth, bool useAspiration);
