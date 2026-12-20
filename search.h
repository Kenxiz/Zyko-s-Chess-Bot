#pragma once
#include "core.h"
#include <cstdint>
#include <vector>
#include <optional>

struct SearchStats {
    std::uint64_t regular_search_nodes = 0;
    std::uint64_t quiescence_nodes = 0;
    std::uint64_t total_nodes = 0;
    std::uint64_t tt_probes = 0;
    std::uint64_t tt_hits = 0;
    std::uint64_t beta_cutoffs = 0;
    std::uint64_t elapsed_microseconds = 0;
    double nodes_per_second = 0.0;
    double tt_hit_percentage = 0.0;
    int deepest_completed_iteration = 0;
};

int move_order_score(const Move& move, int ply, const std::optional<Move>& tt_move = std::nullopt);
std::vector<Move> ordered_moves(const Position& pos, int ply, const std::optional<Move>& tt_move = std::nullopt);
int quiescence(Position& pos, int alpha, int beta);
int negamax(Position& pos, int depth, int alpha, int beta, int ply = 0);
std::pair<std::optional<Move>, int> find_best_move(Position& pos, int depth);
SearchStats get_last_search_stats();
