#pragma once
#include "core.h"
#include <string>
#include <vector>
#include <map>
#include <optional>

struct gameResult {
    std::string result;
    std::string reason;
    std::string finalFen;
    std::vector<std::string> sanMoves;
    std::vector<std::string> uciMoves;
    std::string pgn;
};

gameResult simulateGame(int maxFullmoves = 100, int depth = 2, const std::optional<std::string>& startFen = std::nullopt, const std::map<std::string, std::string>& headers = {}, const std::string& humanSide = "none");
