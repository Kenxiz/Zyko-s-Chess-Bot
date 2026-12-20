#pragma once
#include "core.h"
#include <string>
#include <vector>
#include <map>
#include <optional>

struct GameResult {
    std::string result;
    std::string reason;
    std::string final_fen;
    std::vector<std::string> san_moves;
    std::vector<std::string> uci_moves;
    std::string pgn;
};

// Added human_side parameter
GameResult simulate_game(int max_fullmoves = 100, int depth = 2, 
                         const std::optional<std::string>& start_fen = std::nullopt, 
                         const std::map<std::string, std::string>& headers = {},
                         const std::string& human_side = "none");