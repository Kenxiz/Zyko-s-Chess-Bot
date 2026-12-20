#pragma once
#include "core.h"
#include <string>
#include <vector>
#include <map>

std::string sanForMove(const positionState& pos, const moveType& moveData);
std::string movesToPgn(const std::vector<std::string>& sanMoves, const std::string& result, const std::map<std::string, std::string>& headers = {}, int lineWidth = 80);
