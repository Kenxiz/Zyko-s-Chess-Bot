#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <array>

extern const std::string FILES;
extern const std::string RANKS;

extern const char WHITE;
extern const char BLACK;

extern const std::unordered_map<char, int> PIECE_VALUES;

extern const std::array<int, 64> PST_PAWN;
extern const std::array<int, 64> PST_KNIGHT;
extern const std::array<int, 64> PST_BISHOP;
extern const std::array<int, 64> PST_ROOK;
extern const std::array<int, 64> PST_QUEEN;
extern const std::array<int, 64> PST_KING_MID;
extern const std::array<int, 64> PST_KING_END;

extern const std::unordered_map<char, const std::array<int, 64>*> PST;

extern const std::vector<int> KNIGHT_DELTAS;
extern const std::vector<int> KING_DELTAS;
extern const std::vector<int> BISHOP_DELTAS;
extern const std::vector<int> ROOK_DELTAS;
extern const std::vector<int> QUEEN_DELTAS;

extern const int INF;
extern const int MATE_SCORE;