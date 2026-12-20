#pragma once
#include "core.h"
#include <string>
#include <vector>
#include <map>

std::string san_for_move(const Position& pos, const Move& move);
std::string moves_to_pgn(const std::vector<std::string>& san_moves, const std::string& result, 
                         const std::map<std::string, std::string>& headers = {}, int line_width = 80);