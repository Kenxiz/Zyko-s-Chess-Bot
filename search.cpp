#include "search.h"
#include "constants.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <optional>
#include <vector>
#include <functional>

extern std::string toFen(const positionState& pos);

std::string getBaseFen(const std::string& fullFen) {
    int spaces = 0;
    std::string base = "";
    base.reserve(64);

    for (char c : fullFen) {
        if (c == ' ') {
            spaces++;
        }

        if (spaces == 2) {
            break;
        }

        base += c;
    }

    return base;
}

static const std::unordered_map<std::string, std::string> openingBook = {
    // 1. e4
    {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w", "e2e4"},

    // ===========================================================
    // --- WHITE: THE ITALIAN GAME (2. Nf3, 3. Bc4) ---
    // ===========================================================
    {"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w", "g1f3"},
    {"r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w", "f1c4"},

    // --- Giuoco Piano (3... Bc5) ---
    {"r1bqkbnr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w", "c2c3"},  // Main Line 4. c3
    {"r1bqk2r/pppp1ppp/2n2n2/2b1p3/2BPP3/2P2N2/PP3PPP/RNBQK2R w", "d2d4"}, // 5. d4
    {"r1bqk2r/pp1p1ppp/2n2n2/2b1p3/2BPP3/2P2N2/PP3PPP/RNBQK2R b", "e5d4"},
    {"r1bqk2r/pp1p1ppp/2n2n2/2b5/2BpP3/2P2N2/PP3PPP/RNBQK2R w", "c3d4"},
    {"r1bqk2r/pp1p1ppp/2n2n2/8/2BpP3/5N2/PP3PPP/RNBQK2R b", "c5b4"},

    // --- Giuoco Pianissimo (4. d3) ---
    {"r1bqkbnr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w", "d2d3"},
    {"r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/3P1N2/PPP2PPP/RNBQK2R b", "g8f6"},
    {"r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/3P1N2/PPP2PPP/RNBQK2R w", "c2c3"},
    {"r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/2PP1N2/PP3PPP/RNBQK2R b", "d7d6"},
    {"r1bqk2r/ppp2ppp/2np1n2/2b1p3/2B1P3/2PP1N2/PP3PPP/RNBQK2R w", "e1g1"},

    // --- Two Knights Defense (3... Nf6) ---
    {"r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w", "f3g5"}, // Knight Attack
    {"r1bqkb1r/pppp1ppp/2n2n2/6N1/2B1P3/8/PPPP1PPP/RNBQK2R b", "d7d5"},
    {"r1bqkb1r/ppp2ppp/2n5/3pp1N1/2B1P3/8/PPPP1PPP/RNBQK2R w", "e4d5"},
    {"r1bqkb1r/ppp2ppp/2n5/3Pp1N1/2B5/8/PPPP1PPP/RNBQK2R b", "c6a5"},
    {"rn1qkb1r/ppp2ppp/8/j3p1N1/2B5/8/PPPP1PPP/RNBQK2R w", "c4b5"}, // 6. Bb5+

    // --- Two Knights Modern (4. d3) ---
    {"r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w", "d2d3"},
    {"r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/3P1N2/PPP2PPP/RNBQK2R b", "f8c5"},
    {"r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/3P1N2/PPP2PPP/RNBQK2R w", "c2c3"},

    // --- Evans Gambit (4. b4) ---
    {"r1bqkbnr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w", "b2b4"},
    {"r1bqkbnr/pppp1ppp/2n5/8/1PB1P3/5N2/P1PP1PPP/RNBQK2R b", "c5b4"},
    {"r1bqkbnr/pppp1ppp/2n5/8/1PB1P3/5N2/P1PP1PPP/RNBQK2R w", "c2c3"},

    // ===========================================================
    // --- BLACK: AGAINST 1. e4 (CARO-KANN) ---
    // ===========================================================
    {"rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b", "c7c6"},
    {"rnbqkbnr/pp1ppppp/2p5/8/3PP3/8/PPP2PPP/RNBQKBNR b", "d7d5"},

    // --- Advance Variation (3. e5) ---
    {"rn1qkbnr/pp2pppp/2p5/3pP3/3P4/8/PPP2PPP/RNBQKBNR b", "c8f5"},
    {"rn1qkbnr/pp2pppp/2p5/3pPb2/3P4/8/PPP2PPP/RNBQKBNR w", "g1f3"},
    {"rn1qkbnr/pp2pppp/2p5/3pPb2/3P4/5N2/PPP2PPP/RNBQKB1R b", "e7e6"},
    {"rn1qkbnr/pp3ppp/2p1p3/3pPb2/3P4/5N2/PPP2PPP/RNBQKB1R w", "f1e2"},
    {"rn1qkbnr/pp3ppp/2p1p3/3pPb2/3P4/5N2/PPP1BPPP/RNBQK2R b", "c6c5"},

    // --- Advance Variation: Tal Attack (4. h4) ---
    {"rn1qkbnr/pp2pppp/2p5/3pPb2/3P3P/8/PPP2PPP/RNBQKBNR b", "h7h5"},
    {"rn1qkbnr/pp2ppp1/2p5/3pPb1p/3P3P/8/PPP2PPP/RNBQKBNR w", "c2c4"},
    {"rn1qkbnr/pp2ppp1/2p5/3pPb1p/2PP3P/8/PP3PPP/RNBQKBNR b", "e7e6"},

    // --- Classical/Main Line (3. Nc3) ---
    {"rnbqkbnr/pp2pppp/2p5/3p4/3PP3/2N5/PPP2PPP/R1BQKBNR b", "d5e4"},
    {"rn1qkbnr/pp2pppp/2p5/8/3PN3/8/PPP2PPP/R1BQKBNR b", "c8f5"},
    {"rn1qkbnr/pp2pppp/2p5/5b2/3PN3/8/PPP2PPP/R1BQKBNR w", "e4g3"},
    {"rn1qkbnr/pp2pppp/2p5/6b1/3P4/6N1/PPP2PPP/R1BQKBNR b", "g6g6"},
    {"rn1qkbnr/pp2ppp1/2p3b1/8/3P4/6N1/PPP2PPP/R1BQKBNR w", "h2h4"}, // Classical Main

    // --- Classical/Main Line (4. Nxe4) ---
    {"rnbqkbnr/pp2pppp/2p5/8/3PN3/8/PPP2PPP/R1BQKBNR b", "g8f6"},
    {"rnbqkb1r/pp2pppp/2p2N2/8/3P4/8/PPP2PPP/R1BQKBNR b", "e7f6"},
    {"rnbqkb1r/pp3ppp/2p2p2/8/3P4/2P5/PP3PPP/R1BQKBNR b", "f8d6"},
    {"rnbqk2r/pp3ppp/2pb1p2/8/3P4/2PB4/PP3PPP/R1BQK1NR b", "e8g8"},

    // --- Exchange Variation (3. exd5) ---
    {"rnbqkbnr/pp2pppp/2p5/3P4/3P4/8/PPP2PPP/RNBQKBNR b", "c6d5"},
    {"rnbqkbnr/pp2pppp/8/3p4/3P4/8/PPP2PPP/RNBQKBNR w", "c2c4"}, // Panov Attack
    {"rnbqkbnr/pp2pppp/8/3p4/2PP4/8/PP3PPP/RNBQKBNR b", "g8f6"},
    {"rnbqkb1r/pp2pppp/5n2/3p4/2PP4/2N5/PP3PPP/R1BQKBNR b", "e7e6"},

    // --- Exchange: Modern (4. Bd3) ---
    {"rnbqkbnr/pp2pppp/8/3p4/3P4/3B4/PPP2PPP/RNBQKBNR b", "b8c6"},
    {"r1bqkbnr/pp2pppp/2n5/3p4/3P4/3B4/PPP2PPP/RNBQKBNR w", "c2c3"},
    {"r1bqkbnr/pp2pppp/2n5/3p4/3P4/2PB4/PP3PPP/RNBQKBNR b", "g8f6"},

    // --- Fantasy Variation (3. f3) ---
    {"rnbqkbnr/pp2pppp/2p5/3p4/3PP3/5P2/PPP3PP/RNBQKBNR b", "d5e4"},
    {"rnbqkbnr/pp2pppp/2p5/8/3Pp3/5P2/PPP3PP/RNBQKBNR w", "f3e4"},
    {"rnbqkbnr/pp2pppp/2p5/8/3PP3/8/PPP3PP/RNBQKBNR b", "e7e5"},

    // ===========================================================
    // --- BLACK: AGAINST 1. d4 (UNCHANGED) ---
    // ===========================================================

    // King's Indian Defense
    {"rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b", "g8f6"},
    {"rnbqkb1r/pppppppp/5n2/8/2PP4/8/PP2PPPP/RNBQKBNR b", "g7g6"},
    {"rnbqkb1r/pppppp1p/5np1/8/2PP4/2N5/PP2PPPP/R1BQKBNR b", "f8g7"},
    {"rnbqk2r/ppppppbp/5np1/8/2PP4/2N2P2/PP2P1PP/R1BQKBNR b", "d7d6"},

    // Nimzo-Indian Defense
    {"rnbqkb1r/pppppppp/5n2/8/2PP4/2N5/PP2PPPP/R1BQKBNR b", "f8b4"},
    {"rn1qk2r/ppp1bppp/4pn2/3p4/2PP4/2N1P3/PP3PPP/R1BQKBNR b", "e8g8"},
    {"rnbq1rk1/ppp1bppp/4pn2/3p4/2PP4/2N1PN2/PP3PPP/R1BQKB1R b", "b7b6"},
    {"rnbq1rk1/p1p1bppp/1p2pn2/3p4/2PP4/2N1PN2/PP1B1PPP/R2QKB1R b", "c8b7"},

    // Slav Defense
    {"rnbqkbnr/ppp1pppp/8/3p4/2PP4/8/PP2PPPP/RNBQKBNR b", "c7c6"},
    {"rnbqkbnr/pp2pppp/2p5/3p4/2PP4/5N2/PP2PPPP/RNBQKB1R b", "g8f6"},
    {"rnbqkb1r/pp2pppp/2p2n2/3p4/2PP4/2N5/PP2PPPP/R1BQKBNR b", "d5c4"},
    {"rnbqkb1r/pp2pppp/2p2n2/8/2pP4/4PN2/PP3PPP/RNBQKB1R b", "e7e6"},

    // Queen's Gambit Accepted
    {"rnbqkbnr/ppp1pppp/8/3p4/2PP4/8/PP2PPPP/RNBQKBNR b", "d5c4"},
    {"rnbqkbnr/ppp1pppp/8/8/2pP4/5N2/PP2PPPP/RNBQKB1R b", "g8f6"},
    {"rnbqkb1r/ppp1pppp/5n2/8/2pP4/4PN2/PP3PPP/RNBQKB1R b", "e7e6"},
    {"rnbqkb1r/ppp2ppp/4pn2/8/2BP4/4PN2/PP3PPP/RNBQK2R b", "c7c5"}};

enum class ttFlag { none,
                    exact,
                    lowerBound,
                    upperBound };

struct ttEntry {
    std::uint64_t hashKey;
    int score;
    int depth;
    ttFlag flag;
    moveType bestMove;
};

const int ttSize = 1000000;
const int maxPly = 128;
const int killerSlots = 2;
const int maxQuiescencePly = 64;
const int aspirationInitialWindow = 35;

static std::vector<ttEntry> transpositionTable(ttSize, {0, 0, 0, ttFlag::none, moveType()});
static std::array<std::array<moveType, killerSlots>, maxPly> killerMoves{};
static std::array<std::array<int, 64>, 64> historyHeuristic{};
static searchStats lastSearchStats;
static searchStats* activeSearchStats = nullptr;

namespace {
using searchClock = std::chrono::steady_clock;

void countRegularSearchNode() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->regularSearchNodes++;
    activeSearchStats->totalNodes++;
}

void countQuiescenceNode() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->quiescenceNodes++;
    activeSearchStats->totalNodes++;
}

void countTtProbe(bool hit) {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->ttProbes++;

    if (hit) {
        activeSearchStats->ttHits++;
    }
}

void countBetaCutoff() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->betaCutoffs++;
}

void countPvsNullWindowSearch() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->pvsNullWindowSearches++;
}

void countPvsFullWindowResearch() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->pvsFullWindowResearches++;
}

void countAspirationFailLow() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->aspirationFailLow++;
}

void countAspirationFailHigh() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->aspirationFailHigh++;
}

void countAspirationResearch() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->aspirationResearches++;
}

void countAspirationExpansion() {
    if (!activeSearchStats) {
        return;
    }

    activeSearchStats->aspirationWindowExpansions++;
}

void updateSearchMetrics(searchStats& stats, searchClock::time_point start, searchClock::time_point end) {
    stats.elapsedMicroseconds = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(end - start).count());

    if (stats.elapsedMicroseconds > 0) {
        stats.nodesPerSecond = static_cast<double>(stats.totalNodes) * 1000000.0 / stats.elapsedMicroseconds;
    } else {
        stats.nodesPerSecond = 0.0;
    }

    if (stats.ttProbes > 0) {
        stats.ttHitPercentage = 100.0 * static_cast<double>(stats.ttHits) / stats.ttProbes;
    } else {
        stats.ttHitPercentage = 0.0;
    }
}

searchStats subtractSearchStats(const searchStats& current, const searchStats& previous) {
    searchStats difference;
    difference.regularSearchNodes = current.regularSearchNodes - previous.regularSearchNodes;
    difference.quiescenceNodes = current.quiescenceNodes - previous.quiescenceNodes;
    difference.totalNodes = current.totalNodes - previous.totalNodes;
    difference.ttProbes = current.ttProbes - previous.ttProbes;
    difference.ttHits = current.ttHits - previous.ttHits;
    difference.betaCutoffs = current.betaCutoffs - previous.betaCutoffs;
    difference.pvsNullWindowSearches = current.pvsNullWindowSearches - previous.pvsNullWindowSearches;
    difference.pvsFullWindowResearches = current.pvsFullWindowResearches - previous.pvsFullWindowResearches;
    difference.aspirationFailLow = current.aspirationFailLow - previous.aspirationFailLow;
    difference.aspirationFailHigh = current.aspirationFailHigh - previous.aspirationFailHigh;
    difference.aspirationResearches = current.aspirationResearches - previous.aspirationResearches;
    difference.aspirationWindowExpansions = current.aspirationWindowExpansions - previous.aspirationWindowExpansions;
    return difference;
}

void printSearchStatsLine(const std::string& label, const searchStats& stats) {
    std::cout << "  " << label << ": nodes " << stats.totalNodes << " (regular " << stats.regularSearchNodes << ", quiescence " << stats.quiescenceNodes << ")" << ", nps " << static_cast<std::uint64_t>(stats.nodesPerSecond) << ", elapsed " << (stats.elapsedMicroseconds / 1000.0) << " ms" << ", TT " << std::fixed << std::setprecision(1) << stats.ttHitPercentage << "% (" << stats.ttHits << "/" << stats.ttProbes << ")" << ", PVS null " << stats.pvsNullWindowSearches << ", PVS re-search " << stats.pvsFullWindowResearches << ", aspiration fail-low " << stats.aspirationFailLow << ", aspiration fail-high " << stats.aspirationFailHigh << ", aspiration re-search " << stats.aspirationResearches << ", window expansions " << stats.aspirationWindowExpansions << ", beta cutoffs " << stats.betaCutoffs << std::defaultfloat << std::setprecision(6) << std::endl;
}

void printSearchReport(int fullmoveNumber, int depth, const moveType& bestMove, int bestScore, const searchStats& iterationStats, const searchStats& cumulativeStats) {
    std::cout << "[" << fullmoveNumber << "] Depth " << depth << " best: " << bestMove.uci() << " score " << bestScore << " cp" << std::endl;
    printSearchStatsLine("Iteration", iterationStats);
    printSearchStatsLine("Cumulative", cumulativeStats);
}

void clearSearchHeuristics() {
    for (auto& killersAtPly : killerMoves) {
        killersAtPly.fill(moveType());
    }

    for (auto& fromRow : historyHeuristic) {
        fromRow.fill(0);
    }
}

void registerKiller(const moveType& moveData, int ply) {
    if (ply < 0 || ply >= maxPly || !moveData.isValid()) {
        return;
    }

    if (killerMoves[ply][0].sameMove(moveData)) {
        return;
    }

    killerMoves[ply][1] = killerMoves[ply][0];
    killerMoves[ply][0] = moveData;
}

void registerHistory(const moveType& moveData, int depth) {
    if (!moveData.isValid()) {
        return;
    }

    int& historyScore = historyHeuristic[moveData.fromSq][moveData.toSq];
    historyScore += depth * depth;

    if (historyScore > 200000) {
        historyScore /= 2;
    }
}

std::optional<moveType> ttBestMoveFor(const ttEntry& entry, std::uint64_t hashKey) {
    if (entry.flag == ttFlag::none || entry.hashKey != hashKey || !entry.bestMove.isValid()) {
        return std::nullopt;
    }

    return entry.bestMove;
}

std::vector<moveType> tacticalMoves(const positionState& pos, const std::optional<moveType>& ttMove = std::nullopt) {
    std::vector<moveType> moves;
    moves.reserve(16);

    for (const auto& moveData : pos.generatePseudoLegalMoves()) {
        if (moveData.captured == '.' && !moveData.isEp && !moveData.promotion) {
            continue;
        }

        positionState child = pos.makeMove(moveData);

        if (!child.inCheck(opponent(child.side))) {
            moves.push_back(moveData);
        }
    }

    std::stable_sort(moves.begin(), moves.end(), [&ttMove](const moveType& a, const moveType& b) { return moveOrderScore(a, 0, ttMove) > moveOrderScore(b, 0, ttMove); });

    return moves;
}
} // namespace

int moveOrderScore(const moveType& moveData, int ply, const std::optional<moveType>& ttMove) {
    if (ttMove.has_value() && moveData.sameMove(*ttMove)) {
        return 1000000;
    }

    int score = 0;

    if (moveData.captured != '.') {
        int victim = pieceValue(moveData.captured);
        int attacker = pieceValue(moveData.piece);
        score += 100000 + (10 * victim - attacker);
    } else if (moveData.isEp) {
        score += 100000 + (10 * pieceValue('P') - pieceValue(moveData.piece));
    } else {
        if (ply < maxPly) {
            if (killerMoves[ply][0].sameMove(moveData)) {
                score += 9000;
            } else if (killerMoves[ply][1].sameMove(moveData)) {
                score += 8000;
            }
        }

        score += historyHeuristic[moveData.fromSq][moveData.toSq];
    }

    if (moveData.promotion) {
        score += 7000 + pieceValue(moveData.promotion);
    }

    if (moveData.isCastle) {
        score += 30;
    }

    return score;
}

std::vector<moveType> orderedMoves(const positionState& pos, int ply, const std::optional<moveType>& ttMove) {
    std::vector<moveType> moves = pos.legalMovesList();

    std::stable_sort(moves.begin(), moves.end(), [ply, &ttMove](const moveType& a, const moveType& b) { return moveOrderScore(a, ply, ttMove) > moveOrderScore(b, ply, ttMove); });

    return moves;
}

int quiescence(positionState& pos, int alpha, int beta, int ply) {
    countQuiescenceNode();

    if (pos.inCheck()) {
        std::vector<moveType> evasions = pos.legalMovesList();

        if (evasions.empty()) {
            return -mateScore + ply;
        }

        if (ply >= maxQuiescencePly) {
            return alpha;
        }

        std::stable_sort(evasions.begin(), evasions.end(), [ply](const moveType& a, const moveType& b) { return moveOrderScore(a, ply) > moveOrderScore(b, ply); });

        for (const auto& moveData : evasions) {
            positionState child = pos.makeMove(moveData);
            int score = -quiescence(child, -beta, -alpha, ply + 1);

            if (score >= beta) {
                countBetaCutoff();
                return beta;
            }

            if (score > alpha) {
                alpha = score;
            }
        }

        return alpha;
    }

    int standPat = evaluate(pos);

    if (standPat >= beta) {
        countBetaCutoff();
        return beta;
    }

    if (standPat > alpha) {
        alpha = standPat;
    }

    std::vector<moveType> capMoves = tacticalMoves(pos);

    for (const auto& moveData : capMoves) {
        positionState child = pos.makeMove(moveData);
        int score = -quiescence(child, -beta, -alpha, ply + 1);

        if (score >= beta) {
            countBetaCutoff();
            return beta;
        }

        if (score > alpha) {
            alpha = score;
        }
    }

    return alpha;
}

int negamaxSearch(positionState& pos, int depth, int alpha, int beta, int ply, bool usePvs) {
    countRegularSearchNode();

    std::uint64_t hash = pos.positionKey();
    int index = static_cast<int>(hash % ttSize);
    const ttEntry& ttData = transpositionTable[index];
    std::optional<moveType> ttMove = ttBestMoveFor(ttData, hash);
    bool ttMatch = ttData.flag != ttFlag::none && ttData.hashKey == hash;
    countTtProbe(ttMatch);

    if (ttMatch && ttData.depth >= depth) {
        if (ttData.flag == ttFlag::exact) {
            return ttData.score;
        }

        if (ttData.flag == ttFlag::lowerBound && ttData.score >= beta) {
            return ttData.score;
        }

        if (ttData.flag == ttFlag::upperBound && ttData.score <= alpha) {
            return ttData.score;
        }
    }

    int alphaOrig = alpha;

    auto terminal = pos.terminalState();

    if (terminal) {
        if (terminal->type == "checkmate") {
            return -mateScore + ply;
        }

        return 0;
    }

    if (depth == 0) {
        return quiescence(pos, alpha, beta, ply);
    }

    int best = -infinity;
    moveType bestMove;
    std::vector<moveType> moves = orderedMoves(pos, ply, ttMove);

    if (moves.empty()) {
        return 0;
    }

    for (size_t i = 0; i < moves.size(); ++i) {
        const auto& moveData = moves[i];
        positionState child = pos.makeMove(moveData);

        int score;
        bool isQuiet = moveData.captured == '.' && !moveData.promotion && !moveData.isCastle;
        bool isFirstMove = i == 0;
        bool useLateMoveReduction = depth >= 4 && i >= 4 && isQuiet;

        if (!usePvs || isFirstMove) {
            if (useLateMoveReduction) {
                score = -negamaxSearch(child, depth - 2, -beta, -alpha, ply + 1, usePvs);

                if (score > alpha) {
                    score = -negamaxSearch(child, depth - 1, -beta, -alpha, ply + 1, usePvs);
                }
            } else {
                score = -negamaxSearch(child, depth - 1, -beta, -alpha, ply + 1, usePvs);
            }
        } else {
            int searchDepth = useLateMoveReduction ? depth - 2 : depth - 1;
            countPvsNullWindowSearch();
            score = -negamaxSearch(child, searchDepth, -alpha - 1, -alpha, ply + 1, true);

            if (score > alpha && score < beta) {
                countPvsFullWindowResearch();
                score = -negamaxSearch(child, depth - 1, -beta, -alpha, ply + 1, true);
            }
        }

        if (score > best) {
            best = score;
            bestMove = moveData;
        }

        if (best > alpha) {
            alpha = best;
        }

        if (alpha >= beta) {
            countBetaCutoff();

            if (isQuiet) {
                registerKiller(moveData, ply);
                registerHistory(moveData, depth);
            }

            break;
        }
    }

    ttFlag flag = ttFlag::exact;

    if (best <= alphaOrig) {
        flag = ttFlag::upperBound;
    } else if (best >= beta) {
        flag = ttFlag::lowerBound;
    }

    transpositionTable[index] = {hash, best, depth, flag, bestMove};

    return best;
}

int negamax(positionState& pos, int depth, int alpha, int beta, int ply) {
    return negamaxSearch(pos, depth, alpha, beta, ply, true);
}

int referenceNegamax(positionState& pos, int depth, int alpha, int beta, int ply) {
    return negamaxSearch(pos, depth, alpha, beta, ply, false);
}

searchRunResult runSearchForTesting(positionState& pos, int depth, bool usePvs) {
    clearSearchTables();

    searchRunResult result;
    searchClock::time_point searchStart = searchClock::now();
    activeSearchStats = &result.stats;
    std::vector<moveType> rootMoves = orderedMoves(pos, 0);

    for (const auto& moveData : rootMoves) {
        positionState child = pos.makeMove(moveData);
        int score = -negamaxSearch(child, depth - 1, -infinity, infinity, 1, usePvs);

        if (!result.bestMove.has_value() || score > result.bestScore) {
            result.bestMove = moveData;
            result.bestScore = score;
        }
    }

    searchClock::time_point searchEnd = searchClock::now();
    result.stats.deepestCompletedIteration = depth;
    updateSearchMetrics(result.stats, searchStart, searchEnd);
    activeSearchStats = nullptr;
    lastSearchStats = result.stats;
    return result;
}

std::pair<std::optional<moveType>, int> searchRoot(positionState& pos, int depth, int alpha, int beta, const std::vector<moveType>& rootMoves) {
    std::optional<moveType> bestMove = std::nullopt;
    int bestScore = -infinity;
    int currentAlpha = alpha;

    for (const auto& moveData : rootMoves) {
        positionState child = pos.makeMove(moveData);
        int score = -negamaxSearch(child, depth - 1, -beta, -currentAlpha, 1, true);

        if (!bestMove.has_value() || score > bestScore) {
            bestMove = moveData;
            bestScore = score;
        }

        if (score > currentAlpha) {
            currentAlpha = score;
        }
    }

    return {bestMove, bestScore};
}

std::pair<std::optional<moveType>, int> runIterativeSearch(positionState& pos, int depth, bool useAspiration, bool printReports) {
    clearSearchHeuristics();

    std::optional<moveType> bestMove = std::nullopt;
    int bestScore = -infinity;
    searchStats cumulativeStats;
    searchClock::time_point searchStart = searchClock::now();
    activeSearchStats = &cumulativeStats;
    std::vector<moveType> rootMoves = orderedMoves(pos, 0);

    if (rootMoves.empty()) {
        searchClock::time_point searchEnd = searchClock::now();
        updateSearchMetrics(cumulativeStats, searchStart, searchEnd);
        activeSearchStats = nullptr;
        lastSearchStats = cumulativeStats;
        return {std::nullopt, 0};
    }

    for (int currentDepth = 1; currentDepth <= depth; ++currentDepth) {
        searchStats iterationStartStats = cumulativeStats;
        searchClock::time_point iterationStart = searchClock::now();
        rootMoves = orderedMoves(pos, 0, bestMove);
        bool fullWindow = !useAspiration || currentDepth == 1 || !bestMove.has_value();
        int aspirationWindow = aspirationInitialWindow;
        int alpha = -infinity;
        int beta = infinity;

        if (!fullWindow) {
            long long lowerBound = static_cast<long long>(bestScore) - aspirationWindow;
            long long upperBound = static_cast<long long>(bestScore) + aspirationWindow;
            alpha = static_cast<int>(std::max<long long>(-infinity, lowerBound));
            beta = static_cast<int>(std::min<long long>(infinity, upperBound));
        }

        std::pair<std::optional<moveType>, int> iterationResult;

        while (true) {
            iterationResult = searchRoot(pos, currentDepth, alpha, beta, rootMoves);

            if (fullWindow) {
                break;
            }

            bool failedLow = iterationResult.second <= alpha;
            bool failedHigh = iterationResult.second >= beta;

            if (!failedLow && !failedHigh) {
                break;
            }

            if (failedLow) {
                countAspirationFailLow();
            }

            if (failedHigh) {
                countAspirationFailHigh();
            }

            countAspirationResearch();
            countAspirationExpansion();

            if (aspirationWindow >= infinity / 2) {
                alpha = -infinity;
                beta = infinity;
                fullWindow = true;
            } else {
                aspirationWindow = std::min(infinity / 2, aspirationWindow * 2);
                long long lowerBound = static_cast<long long>(bestScore) - aspirationWindow;
                long long upperBound = static_cast<long long>(bestScore) + aspirationWindow;
                alpha = static_cast<int>(std::max<long long>(-infinity, lowerBound));
                beta = static_cast<int>(std::min<long long>(infinity, upperBound));
            }
        }

        if (iterationResult.first.has_value()) {
            bestMove = iterationResult.first;
            bestScore = iterationResult.second;
        }

        searchClock::time_point now = searchClock::now();
        searchStats iterationStats = subtractSearchStats(cumulativeStats, iterationStartStats);
        updateSearchMetrics(iterationStats, iterationStart, now);
        cumulativeStats.deepestCompletedIteration = currentDepth;
        updateSearchMetrics(cumulativeStats, searchStart, now);

        if (printReports && bestMove.has_value()) {
            printSearchReport(pos.fullmoveNumber, currentDepth, *bestMove, bestScore, iterationStats, cumulativeStats);
        }
    }

    activeSearchStats = nullptr;
    lastSearchStats = cumulativeStats;
    return {bestMove, bestScore};
}

std::pair<std::optional<moveType>, int> findBestMove(positionState& pos, int depth) {
    lastSearchStats = searchStats{};

    std::string baseFen = getBaseFen(toFen(pos));

    // Opening book lookup
    auto bookIt = openingBook.find(baseFen);

    if (bookIt != openingBook.end()) {
        std::string bookMoveUci = bookIt->second;
        std::vector<moveType> moves = pos.legalMovesList();

        for (const auto& moveData : moves) {
            if (moveData.uci() == bookMoveUci) {
                std::cout << "[" << pos.fullmoveNumber << "] Bot confidently played book theory: " << bookMoveUci << std::endl;
                return {moveData, 0};
            }
        }
    }

    return runIterativeSearch(pos, depth, true, true);
}

searchRunResult runIterativeSearchForTesting(positionState& pos, int depth, bool useAspiration) {
    clearSearchTables();

    std::pair<std::optional<moveType>, int> searchResult = runIterativeSearch(pos, depth, useAspiration, false);
    searchRunResult result;
    result.bestMove = searchResult.first;
    result.bestScore = searchResult.second;
    result.stats = lastSearchStats;
    return result;
}

searchStats getLastSearchStats() {
    return lastSearchStats;
}

void clearSearchTables() {
    for (auto& entry : transpositionTable) {
        entry = {0, 0, 0, ttFlag::none, moveType()};
    }

    clearSearchHeuristics();
    lastSearchStats = searchStats{};
    activeSearchStats = nullptr;
}
