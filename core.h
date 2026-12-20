#pragma once
#include <string>
#include <vector>
#include <optional>
#include <unordered_map>
#include <cstdint>
#include "constants.h"

std::string sq_to_str(int sq);
int str_to_sq(const std::string& s);
int mirror_sq(int sq);
char opponent(char side);
int piece_value(char piece);
std::optional<char> piece_side(char piece);
bool on_board(int sq);
int file_of(int sq);
int rank_of(int sq);
bool step_ok(int from_sq, int to_sq, int delta);

struct Move {
    int from_sq;
    int to_sq;
    char promotion;
    bool is_ep;
    bool is_castle;
    char captured;
    char piece;

    Move(int f = -1, int t = -1, char promo = 0, bool ep = false, bool castle = false, char cap = '.', char p = '.')
        : from_sq(f), to_sq(t), promotion(promo), is_ep(ep), is_castle(castle), captured(cap), piece(p) {}

    std::string uci() const;
    bool is_valid() const;
    bool same_move(const Move& other) const;
};

struct TerminalState {
    std::string type;
    std::string result;
    std::string reason;
};

class Position {
public:
    std::vector<char> board;
    char side;
    std::string castling;
    std::optional<int> ep_square;
    int halfmove_clock;
    int fullmove_number;
    std::vector<std::uint64_t> history;

    Position();
    Position(std::vector<char> b, char s, std::string c, std::optional<int> ep, int hc, int fn, std::vector<std::uint64_t> hist);

    static std::vector<char> start_board();
    Position copy() const;
    std::uint64_t position_key() const;
    std::string repetition_key() const;
    std::optional<int> king_square(char side) const;
    bool attacked_by(int sq, char attacker_side) const;
    bool in_check(std::optional<char> side_opt = std::nullopt) const;

    std::vector<Move> generate_pseudo_legal_moves() const;
    void _pawn_moves(int sq, char piece, std::vector<Move>& moves) const;
    void _jump_moves(int sq, char piece, const std::vector<int>& deltas, std::vector<Move>& moves) const;
    void _slider_moves(int sq, char piece, const std::vector<int>& deltas, std::vector<Move>& moves) const;
    void _castle_moves(int sq, char piece, std::vector<Move>& moves) const;

    Position make_move(const Move& move) const;
    std::vector<Move> legal_moves() const;
    std::vector<Move> legal_moves_list() const;

    bool is_checkmate() const;
    bool is_stalemate() const;
    bool is_threefold_repetition() const;
    bool is_fifty_move_rule() const;
    bool is_insufficient_material() const;

    std::optional<TerminalState> terminal_state() const;
};

int evaluate_pawn_structure(const std::vector<int>& white_pawns, const std::vector<int>& black_pawns);
int king_centrality(int sq);
int count_pseudo_moves(const Position& pos);
int evaluate(Position& pos);

Position parse_fen(const std::string& fen);
std::string to_fen(const Position& pos);