#include "core.h"
#include <cctype>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <functional>

namespace {
constexpr std::uint64_t FNV_OFFSET_BASIS = 1469598103934665603ULL;
constexpr std::uint64_t FNV_PRIME = 1099511628211ULL;

inline void hash_combine(std::uint64_t& hash, std::uint64_t value) {
    hash ^= value;
    hash *= FNV_PRIME;
}

const std::array<int, 64>& pst_for_piece(char piece) {
    switch (piece) {
        case 'P': return PST_PAWN;
        case 'N': return PST_KNIGHT;
        case 'B': return PST_BISHOP;
        case 'R': return PST_ROOK;
        case 'Q': return PST_QUEEN;
        default: return PST_PAWN;
    }
}
}

std::string sq_to_str(int sq) {
    return std::string(1, FILES[sq % 8]) + RANKS[sq / 8];
}

int str_to_sq(const std::string& s) {
    return FILES.find(s[0]) + 8 * RANKS.find(s[1]);
}

int mirror_sq(int sq) { return sq ^ 56; }
char opponent(char side) { return side == WHITE ? BLACK : WHITE; }
int piece_value(char piece) {
    switch (std::toupper(static_cast<unsigned char>(piece))) {
        case 'P': return 100;
        case 'N': return 320;
        case 'B': return 330;
        case 'R': return 500;
        case 'Q': return 900;
        default: return 0;
    }
}
std::optional<char> piece_side(char piece) {
    if (piece == '.') return std::nullopt;
    return std::isupper(static_cast<unsigned char>(piece)) ? WHITE : BLACK;
}
bool on_board(int sq) { return 0 <= sq && sq < 64; }
int file_of(int sq) { return sq % 8; }
int rank_of(int sq) { return sq / 8; }

bool step_ok(int from_sq, int to_sq, int delta) {
    int ff = file_of(from_sq), fr = rank_of(from_sq);
    int tf = file_of(to_sq), tr = rank_of(to_sq);
    int df = std::abs(tf - ff), dr = std::abs(tr - fr);
    if (delta == 1 || delta == -1) return dr == 0 && df == 1;
    if (delta == 8 || delta == -8) return df == 0 && dr == 1;
    if (delta == 9 || delta == -9 || delta == 7 || delta == -7) return df == 1 && dr == 1;
    for (int d : KNIGHT_DELTAS) {
        if (delta == d) return (df == 1 && dr == 2) || (df == 2 && dr == 1);
    }
    return true;
}

std::string Move::uci() const {
    std::string s = sq_to_str(from_sq) + sq_to_str(to_sq);
    if (promotion) s += std::tolower(promotion);
    return s;
}

bool Move::is_valid() const {
    return from_sq >= 0 && from_sq < 64 && to_sq >= 0 && to_sq < 64 && from_sq != to_sq;
}

bool Move::same_move(const Move& other) const {
    return from_sq == other.from_sq &&
           to_sq == other.to_sq &&
           promotion == other.promotion &&
           is_ep == other.is_ep &&
           is_castle == other.is_castle;
}

std::vector<char> Position::start_board() {
    std::vector<std::string> rows = {
        "RNBQKBNR", "PPPPPPPP", "........", "........",
        "........", "........", "pppppppp", "rnbqkbnr"
    };
    std::vector<char> b;
    b.reserve(64);
    for (const auto& row : rows) {
        for (char c : row) b.push_back(c);
    }
    return b;
}

Position::Position() : board(start_board()), side(WHITE), castling("KQkq"), ep_square(std::nullopt), halfmove_clock(0), fullmove_number(1) {
    history.push_back(position_key());
}

Position::Position(std::vector<char> b, char s, std::string c, std::optional<int> ep, int hc, int fn, std::vector<std::uint64_t> hist)
    : board(b), side(s), castling(c), ep_square(ep), halfmove_clock(hc), fullmove_number(fn), history(hist) {
    if (history.empty()) history.push_back(position_key());
}

Position Position::copy() const { return *this; }

std::uint64_t Position::position_key() const {
    std::uint64_t hash = FNV_OFFSET_BASIS;

    for (int sq = 0; sq < 64; ++sq) {
        const std::uint64_t encoded_piece = static_cast<unsigned char>(board[sq]);
        hash_combine(hash, encoded_piece + 17ULL * static_cast<std::uint64_t>(sq + 1));
    }

    hash_combine(hash, static_cast<unsigned char>(side));

    std::uint64_t castling_mask = 0;
    if (castling.find('K') != std::string::npos) castling_mask |= 1ULL;
    if (castling.find('Q') != std::string::npos) castling_mask |= 2ULL;
    if (castling.find('k') != std::string::npos) castling_mask |= 4ULL;
    if (castling.find('q') != std::string::npos) castling_mask |= 8ULL;
    hash_combine(hash, castling_mask);

    hash_combine(hash, ep_square ? static_cast<std::uint64_t>(*ep_square + 1) : 0ULL);

    return hash;
}

std::string Position::repetition_key() const {
    std::string ep = ep_square ? sq_to_str(*ep_square) : "-";
    std::string b_str(board.begin(), board.end());
    return b_str + " " + side + " " + castling + " " + ep;
}

std::optional<int> Position::king_square(char side) const {
    char target = (side == WHITE) ? 'K' : 'k';
    for (int sq = 0; sq < 64; ++sq) {
        if (board[sq] == target) return sq;
    }
    return std::nullopt;
}

bool Position::attacked_by(int sq, char attacker_side) const {
    if (attacker_side == WHITE) {
        for (int delta : {-9, -7}) {
            int from_sq = sq + delta;
            if (on_board(from_sq) && step_ok(from_sq, sq, -delta) && board[from_sq] == 'P') return true;
        }
    } else {
        for (int delta : {9, 7}) {
            int from_sq = sq + delta;
            if (on_board(from_sq) && step_ok(from_sq, sq, -delta) && board[from_sq] == 'p') return true;
        }
    }

    char attacker_knight = (attacker_side == WHITE) ? 'N' : 'n';
    for (int d : KNIGHT_DELTAS) {
        int from_sq = sq - d;
        if (on_board(from_sq) && step_ok(from_sq, sq, d) && board[from_sq] == attacker_knight) return true;
    }

    char attacker_king = (attacker_side == WHITE) ? 'K' : 'k';
    for (int d : KING_DELTAS) {
        int from_sq = sq - d;
        if (on_board(from_sq) && step_ok(from_sq, sq, d) && board[from_sq] == attacker_king) return true;
    }

    char attacker_bishop = (attacker_side == WHITE) ? 'B' : 'b';
    char attacker_rook = (attacker_side == WHITE) ? 'R' : 'r';
    char attacker_queen = (attacker_side == WHITE) ? 'Q' : 'q';

    for (int d : BISHOP_DELTAS) {
        int cur = sq - d;
        int prev = sq;
        while (on_board(cur) && step_ok(cur, prev, d)) {
            char p = board[cur];
            if (p != '.') {
                if (p == attacker_bishop || p == attacker_queen) return true;
                break;
            }
            prev = cur;
            cur -= d;
        }
    }

    for (int d : ROOK_DELTAS) {
        int cur = sq - d;
        int prev = sq;
        while (on_board(cur) && step_ok(cur, prev, d)) {
            char p = board[cur];
            if (p != '.') {
                if (p == attacker_rook || p == attacker_queen) return true;
                break;
            }
            prev = cur;
            cur -= d;
        }
    }
    return false;
}

bool Position::in_check(std::optional<char> side_opt) const {
    char s = side_opt.value_or(side);
    auto ksq = king_square(s);
    if (!ksq) return false;
    return attacked_by(*ksq, opponent(s));
}

void Position::_pawn_moves(int sq, char piece, std::vector<Move>& moves) const {
    char s = *piece_side(piece);
    int direction = (s == WHITE) ? 8 : -8;
    int start_rank = (s == WHITE) ? 1 : 6;
    int promotion_rank = (s == WHITE) ? 6 : 1;
    char enemy = opponent(s);

    int one = sq + direction;
    if (on_board(one) && board[one] == '.') {
        if (rank_of(sq) == promotion_rank) {
            for (char promo : {'Q', 'R', 'B', 'N'}) {
                moves.emplace_back(sq, one, s == WHITE ? promo : std::tolower(promo), false, false, '.', piece);
            }
        } else {
            moves.emplace_back(sq, one, 0, false, false, '.', piece);
        }

        int two = sq + 2 * direction;
        if (rank_of(sq) == start_rank && board[two] == '.') {
            moves.emplace_back(sq, two, 0, false, false, '.', piece);
        }
    }

    for (int d : {direction + 1, direction - 1}) {
        int to_sq = sq + d;
        if (!on_board(to_sq) || std::abs(file_of(to_sq) - file_of(sq)) != 1) continue;

        char target = board[to_sq];
        if (target != '.' && piece_side(target) == enemy) {
            if (rank_of(sq) == promotion_rank) {
                for (char promo : {'Q', 'R', 'B', 'N'}) {
                    moves.emplace_back(sq, to_sq, s == WHITE ? promo : std::tolower(promo), false, false, target, piece);
                }
            } else {
                moves.emplace_back(sq, to_sq, 0, false, false, target, piece);
            }
        }

        if (ep_square && to_sq == *ep_square) {
            int cap_sq = to_sq - direction;
            char cap_piece = board[cap_sq];
            if (std::toupper(cap_piece) == 'P' && piece_side(cap_piece) == enemy) {
                moves.emplace_back(sq, to_sq, 0, true, false, cap_piece, piece);
            }
        }
    }
}

void Position::_jump_moves(int sq, char piece, const std::vector<int>& deltas, std::vector<Move>& moves) const {
    char s = *piece_side(piece);
    for (int d : deltas) {
        int to_sq = sq + d;
        if (!on_board(to_sq) || !step_ok(sq, to_sq, d)) continue;
        char target = board[to_sq];
        if (target == '.' || piece_side(target) != s) {
            moves.emplace_back(sq, to_sq, 0, false, false, target, piece);
        }
    }
}

void Position::_slider_moves(int sq, char piece, const std::vector<int>& deltas, std::vector<Move>& moves) const {
    char s = *piece_side(piece);
    for (int d : deltas) {
        int cur = sq + d;
        int prev = sq;
        while (on_board(cur) && step_ok(prev, cur, d)) {
            char target = board[cur];
            if (target == '.') {
                moves.emplace_back(sq, cur, 0, false, false, '.', piece);
            } else {
                if (piece_side(target) != s) moves.emplace_back(sq, cur, 0, false, false, target, piece);
                break;
            }
            prev = cur;
            cur += d;
        }
    }
}

void Position::_castle_moves(int sq, char piece, std::vector<Move>& moves) const {
    char s = *piece_side(piece);
    // Added the missing B1 and B8 constants!
    const int A1=0, B1=1, C1=2, D1=3, E1=4, F1=5, G1=6, H1=7;
    const int A8=56, B8=57, C8=58, D8=59, E8=60, F8=61, G8=62, H8=63;

    if (s == WHITE && sq == E1) {
        if (castling.find('K') != std::string::npos) {
            if (board[F1] == '.' && board[G1] == '.' && !in_check(WHITE) &&
                !attacked_by(F1, BLACK) && !attacked_by(G1, BLACK) && board[H1] == 'R') {
                moves.emplace_back(sq, G1, 0, false, true, '.', piece);
            }
        }
        if (castling.find('Q') != std::string::npos) {
            if (board[D1] == '.' && board[C1] == '.' && board[B1] == '.' &&
                !in_check(WHITE) && !attacked_by(D1, BLACK) && !attacked_by(C1, BLACK) && board[A1] == 'R') {
                moves.emplace_back(sq, C1, 0, false, true, '.', piece);
            }
        }
    } else if (s == BLACK && sq == E8) {
        if (castling.find('k') != std::string::npos) {
            if (board[F8] == '.' && board[G8] == '.' && !in_check(BLACK) &&
                !attacked_by(F8, WHITE) && !attacked_by(G8, WHITE) && board[H8] == 'r') {
                moves.emplace_back(sq, G8, 0, false, true, '.', piece);
            }
        }
        if (castling.find('q') != std::string::npos) {
            if (board[D8] == '.' && board[C8] == '.' && board[B8] == '.' &&
                !in_check(BLACK) && !attacked_by(D8, WHITE) && !attacked_by(C8, WHITE) && board[A8] == 'r') {
                moves.emplace_back(sq, C8, 0, false, true, '.', piece);
            }
        }
    }
}

std::vector<Move> Position::generate_pseudo_legal_moves() const {
    std::vector<Move> moves;
    moves.reserve(40); // Pre-allocate memory to prevent resizing overhead
    for (int sq = 0; sq < 64; ++sq) {
        char piece = board[sq];
        if (piece == '.' || piece_side(piece) != side) continue;

        char up = std::toupper(piece);
        if (up == 'P') _pawn_moves(sq, piece, moves);
        else if (up == 'N') _jump_moves(sq, piece, KNIGHT_DELTAS, moves);
        else if (up == 'B') _slider_moves(sq, piece, BISHOP_DELTAS, moves);
        else if (up == 'R') _slider_moves(sq, piece, ROOK_DELTAS, moves);
        else if (up == 'Q') _slider_moves(sq, piece, QUEEN_DELTAS, moves);
        else if (up == 'K') {
            _jump_moves(sq, piece, KING_DELTAS, moves);
            _castle_moves(sq, piece, moves);
        }
    }
    return moves;
}

void remove_chars(std::string& s, const std::string& chars) {
    s.erase(std::remove_if(s.begin(), s.end(), [&](char c) {
        return chars.find(c) != std::string::npos;
    }), s.end());
}

Position Position::make_move(const Move& move) const {
    Position pos = this->copy();
    char piece = pos.board[move.from_sq];
    char target = pos.board[move.to_sq];

    pos.board[move.from_sq] = '.';
    pos.ep_square = std::nullopt;

    if (std::toupper(piece) == 'P' || target != '.' || move.is_ep) {
        pos.halfmove_clock = 0;
    } else {
        pos.halfmove_clock += 1;
    }

    if (move.is_ep) {
        int direction = (*piece_side(piece) == WHITE) ? 8 : -8;
        int cap_sq = move.to_sq - direction;
        pos.board[cap_sq] = '.';
        pos.board[move.to_sq] = piece;
    } else if (move.is_castle) {
        pos.board[move.to_sq] = piece;
        // Hardcoded integers for speed
        if (move.to_sq == 6) { pos.board[7] = '.'; pos.board[5] = 'R'; }
        else if (move.to_sq == 2) { pos.board[0] = '.'; pos.board[3] = 'R'; }
        else if (move.to_sq == 62) { pos.board[63] = '.'; pos.board[61] = 'r'; }
        else if (move.to_sq == 58) { pos.board[56] = '.'; pos.board[59] = 'r'; }
    } else {
        pos.board[move.to_sq] = piece;
    }

    if (move.promotion) pos.board[move.to_sq] = move.promotion;

    if (std::toupper(piece) == 'P' && std::abs(move.to_sq - move.from_sq) == 16) {
        pos.ep_square = (move.from_sq + move.to_sq) / 2;
    }

    std::string new_castling = pos.castling;
    if (piece == 'K') remove_chars(new_castling, "KQ");
    else if (piece == 'k') remove_chars(new_castling, "kq");

    if (move.from_sq == 7 || move.to_sq == 7) remove_chars(new_castling, "K");
    if (move.from_sq == 0 || move.to_sq == 0) remove_chars(new_castling, "Q");
    if (move.from_sq == 63 || move.to_sq == 63) remove_chars(new_castling, "k");
    if (move.from_sq == 56 || move.to_sq == 56) remove_chars(new_castling, "q");

    pos.castling = new_castling;
    pos.side = opponent(this->side);
    if (this->side == BLACK) pos.fullmove_number += 1;

    pos.history.push_back(pos.position_key());
    return pos;
}

std::vector<Move> Position::legal_moves() const {
    std::vector<Move> legals;
    legals.reserve(40);
    for (const auto& mv : generate_pseudo_legal_moves()) {
        Position new_pos = make_move(mv);
        if (!new_pos.in_check(opponent(new_pos.side))) legals.push_back(mv);
    }
    return legals;
}

std::vector<Move> Position::legal_moves_list() const { return legal_moves(); }

bool Position::is_checkmate() const { return in_check(side) && legal_moves_list().empty(); }
bool Position::is_stalemate() const { return !in_check(side) && legal_moves_list().empty(); }

bool Position::is_threefold_repetition() const {
    int count = 0;
    std::uint64_t key = position_key();
    for (const auto& h : history) {
        if (h == key) count++;
    }
    return count >= 3;
}

bool Position::is_fifty_move_rule() const { return halfmove_clock >= 100; }

bool Position::is_insufficient_material() const {
    std::vector<char> pieces;
    for (char p : board) if (p != '.') pieces.push_back(p);

    auto sort_key = [](char a, char b) {
        if (std::tolower(a) != std::tolower(b)) return std::tolower(a) < std::tolower(b);
        return false;
    };
    std::vector<char> sorted_pieces = pieces;
    std::stable_sort(sorted_pieces.begin(), sorted_pieces.end(), sort_key);
    
    if (sorted_pieces.size() == 2 && sorted_pieces[0] == 'K' && sorted_pieces[1] == 'k') return true;

    std::vector<char> non_kings;
    for (char p : pieces) if (std::toupper(p) != 'K') non_kings.push_back(p);

    if (non_kings.size() == 1 && (std::toupper(non_kings[0]) == 'B' || std::toupper(non_kings[0]) == 'N')) return true;

    if (non_kings.size() == 2 && std::toupper(non_kings[0]) == 'B' && std::toupper(non_kings[1]) == 'B') {
        std::vector<int> bishop_squares;
        for (int i = 0; i < 64; ++i) if (std::toupper(board[i]) == 'B') bishop_squares.push_back(i);
        if (bishop_squares.size() == 2) {
            int c1 = (file_of(bishop_squares[0]) + rank_of(bishop_squares[0])) % 2;
            int c2 = (file_of(bishop_squares[1]) + rank_of(bishop_squares[1])) % 2;
            if (c1 == c2) return true;
        }
    }
    return false;
}

std::optional<TerminalState> Position::terminal_state() const {
    bool checked = in_check(side);
    std::vector<Move> moves = legal_moves();

    if (moves.empty()) {
        if (checked) {
            std::string winner = (side == WHITE) ? "Black" : "White";
            return TerminalState{"checkmate", winner == "Black" ? "0-1" : "1-0", winner + " wins by checkmate"};
        }
        return TerminalState{"stalemate", "1/2-1/2", "Draw by stalemate"};
    }

    if (is_insufficient_material()) return TerminalState{"insufficient_material", "1/2-1/2", "Draw by insufficient material"};
    if (is_fifty_move_rule()) return TerminalState{"fifty_move_rule", "1/2-1/2", "Draw by fifty-move rule"};
    if (is_threefold_repetition()) return TerminalState{"threefold_repetition", "1/2-1/2", "Draw by threefold repetition"};
    return std::nullopt;
}

// OPTIMIZED: Uses fast 2D arrays instead of dynamic map allocations!
int evaluate_pawn_structure(const std::vector<int>& white_pawns, const std::vector<int>& black_pawns) {
    int score = 0;
    
    int w_counts[8] = {0};
    int b_counts[8] = {0};
    int w_ranks[8][8]; 
    int b_ranks[8][8];

    for (int sq : white_pawns) {
        int f = file_of(sq);
        w_ranks[f][w_counts[f]++] = rank_of(sq);
    }
    for (int sq : black_pawns) {
        int f = file_of(sq);
        b_ranks[f][b_counts[f]++] = rank_of(sq);
    }

    for (int f = 0; f < 8; ++f) {
        if (w_counts[f] > 1) score -= 12 * (w_counts[f] - 1);
        if (b_counts[f] > 1) score += 12 * (b_counts[f] - 1);

        bool w_isolated = (f == 0 || w_counts[f-1] == 0) && (f == 7 || w_counts[f+1] == 0);
        bool b_isolated = (f == 0 || b_counts[f-1] == 0) && (f == 7 || b_counts[f+1] == 0);
        
        if (w_isolated) score -= 10 * w_counts[f];
        if (b_isolated) score += 10 * b_counts[f];

        for (int i = 0; i < w_counts[f]; ++i) {
            int r = w_ranks[f][i];
            bool blocked = false;
            for (int ef = std::max(0, f - 1); ef <= std::min(7, f + 1); ++ef) {
                for (int j = 0; j < b_counts[ef]; ++j) {
                    if (b_ranks[ef][j] > r) { blocked = true; break; }
                }
                if (blocked) break;
            }
            if (!blocked) score += 15 + 5 * r;
        }

        for (int i = 0; i < b_counts[f]; ++i) {
            int r = b_ranks[f][i];
            bool blocked = false;
            for (int ef = std::max(0, f - 1); ef <= std::min(7, f + 1); ++ef) {
                for (int j = 0; j < w_counts[ef]; ++j) {
                    if (w_ranks[ef][j] < r) { blocked = true; break; }
                }
                if (blocked) break;
            }
            if (!blocked) score -= 15 + 5 * (7 - r);
        }
    }
    return score;
}

int king_centrality(int sq) {
    int f = file_of(sq), r = rank_of(sq);
    return 14 - (std::abs(3.5 - f) + std::abs(3.5 - r)) * 4;
}

int count_pseudo_moves(const Position& pos) {
    return pos.generate_pseudo_legal_moves().size();
}

// OPTIMIZED: Uses fixed memory to prevent dynamic unordered_map thrashing.
struct EvalCacheEntry { std::uint64_t key; int score; };
const int EVAL_CACHE_SIZE = 500000;
static std::vector<EvalCacheEntry> EVAL_CACHE(EVAL_CACHE_SIZE, {0, 0});

int evaluate(Position& pos) {
    std::uint64_t hash_val = pos.position_key();
    int cache_index = static_cast<int>(hash_val % EVAL_CACHE_SIZE);

    if (EVAL_CACHE[cache_index].key == hash_val) {
        return EVAL_CACHE[cache_index].score;
    }

    int white_material = 0, black_material = 0, white_ps = 0, black_ps = 0;
    int white_bishops = 0, black_bishops = 0, total_non_pawn_material = 0;
    std::vector<int> white_pawns, black_pawns;
    white_pawns.reserve(8); black_pawns.reserve(8);
    std::optional<int> white_king, black_king;

    for (int sq = 0; sq < 64; ++sq) {
        char piece = pos.board[sq];
        if (piece == '.') continue;
        
        int val = piece_value(piece);
        char up = std::toupper(static_cast<unsigned char>(piece));
        if (up != 'P' && up != 'K') total_non_pawn_material += val;

        if (std::isupper(static_cast<unsigned char>(piece))) {
            white_material += val;
            if (up == 'B') white_bishops++;
            if (up == 'P') white_pawns.push_back(sq);
            else if (up == 'K') white_king = sq;
            else white_ps += pst_for_piece(up)[sq];
        } else {
            black_material += val;
            if (up == 'B') black_bishops++;
            if (up == 'P') black_pawns.push_back(sq);
            else if (up == 'K') black_king = sq;
            else black_ps += pst_for_piece(up)[mirror_sq(sq)];
        }
    }

    bool endgame = total_non_pawn_material <= 2600;
    if (white_king) white_ps += endgame ? PST_KING_END[*white_king] : PST_KING_MID[*white_king];
    if (black_king) black_ps += endgame ? PST_KING_END[mirror_sq(*black_king)] : PST_KING_MID[mirror_sq(*black_king)];

    int score = (white_material - black_material) + (white_ps - black_ps);
    if (white_bishops >= 2) score += 30;
    if (black_bishops >= 2) score -= 30;

    score += evaluate_pawn_structure(white_pawns, black_pawns);

    char current_side = pos.side;
    int my_moves = count_pseudo_moves(pos);
    pos.side = opponent(pos.side);
    int opp_moves = count_pseudo_moves(pos);
    pos.side = current_side;
    
    int mobility_bonus = 3 * (my_moves - opp_moves);
    score += (current_side == WHITE) ? mobility_bonus : -mobility_bonus;

    if (endgame && white_king && black_king) {
        score += king_centrality(*white_king);
        score -= king_centrality(*black_king);
    }

    int final_score = (pos.side == WHITE) ? score : -score;
    
    // Save to fixed-size array cache
    EVAL_CACHE[cache_index] = {hash_val, final_score};
    
    return final_score;
}

std::vector<std::string> split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        if (!token.empty()) tokens.push_back(token);
    }
    return tokens;
}

Position parse_fen(const std::string& fen) {
    auto parts = split(fen, ' ');
    std::string board_part = parts[0];
    char side = parts[1][0];
    std::string castling = parts[2] != "-" ? parts[2] : "";
    std::optional<int> ep = parts[3] != "-" ? std::make_optional(str_to_sq(parts[3])) : std::nullopt;
    int halfmove = std::stoi(parts[4]);
    int fullmove = std::stoi(parts[5]);

    std::vector<char> board;
    board.reserve(64);
    auto ranks = split(board_part, '/');
    std::reverse(ranks.begin(), ranks.end());
    for (const auto& rank : ranks) {
        for (char ch : rank) {
            if (std::isdigit(ch)) {
                for (int i = 0; i < ch - '0'; ++i) board.push_back('.');
            } else {
                board.push_back(ch);
            }
        }
    }
    return Position(board, side, castling, ep, halfmove, fullmove, {});
}

std::string to_fen(const Position& pos) {
    std::vector<std::string> rows;
    for (int r = 7; r >= 0; --r) {
        std::string row = "";
        int empty = 0;
        for (int f = 0; f < 8; ++f) {
            char p = pos.board[r * 8 + f];
            if (p == '.') empty++;
            else {
                if (empty) { row += std::to_string(empty); empty = 0; }
                row += p;
            }
        }
        if (empty) row += std::to_string(empty);
        rows.push_back(row);
    }
    std::string board_part = rows[0];
    for (size_t i = 1; i < rows.size(); ++i) board_part += "/" + rows[i];
    
    std::string castling = pos.castling.empty() ? "-" : pos.castling;
    std::string ep = pos.ep_square ? sq_to_str(*pos.ep_square) : "-";
    
    return board_part + " " + pos.side + " " + castling + " " + ep + " " + 
           std::to_string(pos.halfmove_clock) + " " + std::to_string(pos.fullmove_number);
}