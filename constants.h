#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <array>

extern const std::string files;
extern const std::string ranks;

extern const char white;
extern const char black;

extern const std::unordered_map<char, int> pieceValues;

extern const std::array<int, 64> pstPawn;
extern const std::array<int, 64> pstKnight;
extern const std::array<int, 64> pstBishop;
extern const std::array<int, 64> pstRook;
extern const std::array<int, 64> pstQueen;
extern const std::array<int, 64> pstKingMid;
extern const std::array<int, 64> pstKingEnd;

extern const std::unordered_map<char, const std::array<int, 64>*> pst;

extern const std::vector<int> knightDeltas;
extern const std::vector<int> kingDeltas;
extern const std::vector<int> bishopDeltas;
extern const std::vector<int> rookDeltas;
extern const std::vector<int> queenDeltas;

extern const int infinity;
extern const int mateScore;
