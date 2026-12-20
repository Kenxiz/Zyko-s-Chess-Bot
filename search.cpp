#include "search.h"
#include "constants.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <optional>
#include <vector>
#include <functional>

extern std::string to_fen(const Position& pos);

std::string get_base_fen(const std::string& full_fen) {
    int spaces = 0;
    std::string base = "";
    base.reserve(64);

    for (char c : full_fen) {
        if (c == ' ') spaces++;
        if (spaces == 2) break;
        base += c;
    }

    return base;
}

static const std::unordered_map<std::string, std::string> OPENING_BOOK = {
    // 1. e4
    {"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w", "e2e4"},

    // ===========================================================
    // --- WHITE: THE ITALIAN GAME (2. Nf3, 3. Bc4) ---
    // ===========================================================
    {"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w", "g1f3"},
    {"r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w", "f1c4"},

    // --- Giuoco Piano (3... Bc5) ---
    {"r1bqkbnr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w", "c2c3"}, // Main Line 4. c3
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
    {"rnbqkb1r/ppp2ppp/4pn2/8/2BP4/4PN2/PP3PPP/RNBQK2R b", "c7c5"}
};

enum class TTFlag { NONE, EXACT, LOWERBOUND, UPPERBOUND };

struct TTEntry {
    std::uint64_t hash_key;
    int score;
    int depth;
    TTFlag flag;
    Move best_move;
};

const int TT_SIZE = 1000000;
const int MAX_PLY = 128;
const int KILLER_SLOTS = 2;

static std::vector<TTEntry> TT(TT_SIZE, {0, 0, 0, TTFlag::NONE, Move()});
static std::array<std::array<Move, KILLER_SLOTS>, MAX_PLY> killer_moves{};
static std::array<std::array<int, 64>, 64> history_heuristic{};

namespace {
void clear_search_heuristics() {
    for (auto& killers_at_ply : killer_moves) {
        killers_at_ply.fill(Move());
    }

    for (auto& from_row : history_heuristic) {
        from_row.fill(0);
    }
}

void register_killer(const Move& move, int ply) {
    if (ply < 0 || ply >= MAX_PLY || !move.is_valid()) return;
    if (killer_moves[ply][0].same_move(move)) return;

    killer_moves[ply][1] = killer_moves[ply][0];
    killer_moves[ply][0] = move;
}

void register_history(const Move& move, int depth) {
    if (!move.is_valid()) return;

    int& history_score = history_heuristic[move.from_sq][move.to_sq];
    history_score += depth * depth;
    if (history_score > 200000) {
        history_score /= 2;
    }
}

std::optional<Move> tt_best_move_for(const TTEntry& entry, std::uint64_t hash_key) {
    if (entry.flag == TTFlag::NONE || entry.hash_key != hash_key || !entry.best_move.is_valid()) {
        return std::nullopt;
    }
    return entry.best_move;
}

std::vector<Move> tactical_moves(const Position& pos, const std::optional<Move>& tt_move = std::nullopt) {
    std::vector<Move> moves;
    moves.reserve(16);

    for (const auto& move : pos.generate_pseudo_legal_moves()) {
        if (move.captured == '.' && !move.is_ep && !move.promotion) {
            continue;
        }

        Position child = pos.make_move(move);
        if (!child.in_check(opponent(child.side))) {
            moves.push_back(move);
        }
    }

    std::stable_sort(
        moves.begin(), moves.end(),
        [&tt_move](const Move& a, const Move& b) {
            return move_order_score(a, 0, tt_move) > move_order_score(b, 0, tt_move);
        }
    );

    return moves;
}
}

int move_order_score(const Move& move, int ply, const std::optional<Move>& tt_move) {
    if (tt_move.has_value() && move.same_move(*tt_move)) {
        return 1000000;
    }

    int score = 0;

    if (move.captured != '.') {
        int victim = piece_value(move.captured);
        int attacker = piece_value(move.piece);
        score += 100000 + (10 * victim - attacker);
    } else if (move.is_ep) {
        score += 100000 + (10 * piece_value('P') - piece_value(move.piece));
    } else {
        if (ply < MAX_PLY) {
            if (killer_moves[ply][0].same_move(move)) {
                score += 9000;
            } else if (killer_moves[ply][1].same_move(move)) {
                score += 8000;
            }
        }
        score += history_heuristic[move.from_sq][move.to_sq];
    }

    if (move.promotion) score += 7000 + piece_value(move.promotion);
    if (move.is_castle) score += 30;

    return score;
}

std::vector<Move> ordered_moves(const Position& pos, int ply, const std::optional<Move>& tt_move) {
    std::vector<Move> moves = pos.legal_moves_list();

    std::stable_sort(
        moves.begin(), moves.end(),
        [ply, &tt_move](const Move& a, const Move& b) {
            return move_order_score(a, ply, tt_move) > move_order_score(b, ply, tt_move);
        }
    );

    return moves;
}

int quiescence(Position& pos, int alpha, int beta) {
    int stand_pat = evaluate(pos);

    if (stand_pat >= beta) return beta;
    if (stand_pat > alpha) alpha = stand_pat;

    std::vector<Move> cap_moves = tactical_moves(pos);

    for (const auto& move : cap_moves) {
        Position child = pos.make_move(move);
        int score = -quiescence(child, -beta, -alpha);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    return alpha;
}

int negamax(Position& pos, int depth, int alpha, int beta, int ply) {
    std::uint64_t hash = pos.position_key();
    int index = static_cast<int>(hash % TT_SIZE);
    const TTEntry& tt_entry = TT[index];
    std::optional<Move> tt_move = tt_best_move_for(tt_entry, hash);

    // Transposition table lookup
    if (tt_entry.flag != TTFlag::NONE &&
        tt_entry.hash_key == hash &&
        tt_entry.depth >= depth) 
    {
        if (tt_entry.flag == TTFlag::EXACT)
            return tt_entry.score;

        if (tt_entry.flag == TTFlag::LOWERBOUND &&
            tt_entry.score >= beta)
            return tt_entry.score;

        if (tt_entry.flag == TTFlag::UPPERBOUND &&
            tt_entry.score <= alpha)
            return tt_entry.score;
    }

    int alpha_orig = alpha;

    auto terminal = pos.terminal_state();
    if (terminal) {
        if (terminal->type == "checkmate")
            return -MATE_SCORE + ply;
        return 0;
    }

    if (depth == 0)
        return quiescence(pos, alpha, beta);

    int best = -INF;
    Move best_move;
    std::vector<Move> moves = ordered_moves(pos, ply, tt_move);

    if (moves.empty())
        return 0;

    for (size_t i = 0; i < moves.size(); ++i) {
        const auto& move = moves[i];
        Position child = pos.make_move(move);

        int score;
        bool is_quiet = (move.captured == '.' &&
                         !move.promotion &&
                         !move.is_castle);

        // Late move reduction
        if (depth >= 4 && i >= 4 && is_quiet) {
            score = -negamax(child, depth - 2, -beta, -alpha, ply + 1);
            if (score > alpha) {
                score = -negamax(child, depth - 1, -beta, -alpha, ply + 1);
            }
        } else {
            score = -negamax(child, depth - 1, -beta, -alpha, ply + 1);
        }

        if (score > best) {
            best = score;
            best_move = move;
        }

        if (best > alpha)
            alpha = best;

        if (alpha >= beta) {
            if (is_quiet) {
                register_killer(move, ply);
                register_history(move, depth);
            }
            break;
        }
    }

    TTFlag flag = TTFlag::EXACT;
    if (best <= alpha_orig)
        flag = TTFlag::UPPERBOUND;
    else if (best >= beta)
        flag = TTFlag::LOWERBOUND;

    TT[index] = {hash, best, depth, flag, best_move};

    return best;
}

std::pair<std::optional<Move>, int> find_best_move(Position& pos, int depth) {
    std::string base_fen = get_base_fen(to_fen(pos));

    // Opening book lookup
    auto book_it = OPENING_BOOK.find(base_fen);
    if (book_it != OPENING_BOOK.end()) {
        std::string book_move_uci = book_it->second;
        std::vector<Move> moves = pos.legal_moves_list();

        for (const auto& move : moves) {
            if (move.uci() == book_move_uci) {
                std::cout << "[" << pos.fullmove_number
                          << "] Bot confidently played book theory: "
                          << book_move_uci << std::endl;
                return {move, 0};
            }
        }
    }

    clear_search_heuristics();

    std::optional<Move> best_move = std::nullopt;
    int best_score = -INF;

    std::vector<Move> root_moves = ordered_moves(pos, 0);
    if (root_moves.empty())
        return {std::nullopt, 0};

    auto search_start = std::chrono::steady_clock::now();

    for (int current_depth = 1; current_depth <= depth; ++current_depth) {
        int alpha = -INF;
        int beta = INF;
        int iteration_best_score = -INF;
        std::optional<Move> iteration_best_move = best_move;

        root_moves = ordered_moves(pos, 0, best_move);

        for (const auto& move : root_moves) {
            Position child = pos.make_move(move);
            int score = -negamax(child, current_depth - 1, -beta, -alpha, 1);

            if (!iteration_best_move.has_value() || score > iteration_best_score) {
                iteration_best_score = score;
                iteration_best_move = move;
            }

            if (score > alpha) {
                alpha = score;
            }
        }

        if (iteration_best_move.has_value()) {
            best_move = iteration_best_move;
            best_score = iteration_best_score;
        }

        auto now = std::chrono::steady_clock::now();
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - search_start).count();

        if (best_move.has_value()) {
            std::cout << "[" << pos.fullmove_number << "] Depth " << current_depth
                      << " best: " << best_move->uci()
                      << " score " << best_score
                      << " (" << elapsed_ms << " ms)" << std::endl;
        }
    }

    return {best_move, best_score};
}