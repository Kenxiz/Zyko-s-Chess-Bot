#include "core.h"
#include <cctype>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <functional>

namespace {
constexpr std::uint64_t fnvOffsetBasis = 1469598103934665603ULL;
constexpr std::uint64_t fnvPrime = 1099511628211ULL;

inline void hashCombine(std::uint64_t& hash, std::uint64_t value) {
    hash ^= value;
    hash *= fnvPrime;
}

const std::array<int, 64>& pstForPiece(char piece) {
    switch (piece) {
    case 'P':
        return pstPawn;
    case 'N':
        return pstKnight;
    case 'B':
        return pstBishop;
    case 'R':
        return pstRook;
    case 'Q':
        return pstQueen;
    default:
        return pstPawn;
    }
}
} // namespace

std::string sqToStr(int sq) {
    return std::string(1, files[sq % 8]) + ranks[sq / 8];
}

int strToSq(const std::string& s) {
    return files.find(s[0]) + 8 * ranks.find(s[1]);
}

int mirrorSq(int sq) {
    return sq ^ 56;
}

char opponent(char side) {
    return side == white ? black : white;
}

int pieceValue(char piece) {
    switch (std::toupper(static_cast<unsigned char>(piece))) {
    case 'P':
        return 100;
    case 'N':
        return 320;
    case 'B':
        return 330;
    case 'R':
        return 500;
    case 'Q':
        return 900;
    default:
        return 0;
    }
}

std::optional<char> pieceSide(char piece) {
    if (piece == '.') {
        return std::nullopt;
    }

    return std::isupper(static_cast<unsigned char>(piece)) ? white : black;
}

bool onBoard(int sq) {
    return 0 <= sq && sq < 64;
}

int fileOf(int sq) {
    return sq % 8;
}

int rankOf(int sq) {
    return sq / 8;
}

bool stepOk(int fromSq, int toSq, int delta) {
    int ff = fileOf(fromSq), fr = rankOf(fromSq);
    int tf = fileOf(toSq), tr = rankOf(toSq);
    int df = std::abs(tf - ff), dr = std::abs(tr - fr);

    if (delta == 1 || delta == -1) {
        return dr == 0 && df == 1;
    }

    if (delta == 8 || delta == -8) {
        return df == 0 && dr == 1;
    }

    if (delta == 9 || delta == -9 || delta == 7 || delta == -7) {
        return df == 1 && dr == 1;
    }

    for (int d : knightDeltas) {
        if (delta == d) {
            return (df == 1 && dr == 2) || (df == 2 && dr == 1);
        }
    }

    return true;
}

std::string moveType::uci() const {
    std::string s = sqToStr(fromSq) + sqToStr(toSq);

    if (promotion) {
        s += std::tolower(promotion);
    }

    return s;
}

bool moveType::isValid() const {
    return fromSq >= 0 && fromSq < 64 && toSq >= 0 && toSq < 64 && fromSq != toSq;
}

bool moveType::sameMove(const moveType& other) const {
    return fromSq == other.fromSq && toSq == other.toSq && promotion == other.promotion && isEp == other.isEp && isCastle == other.isCastle;
}

std::vector<char> positionState::startBoard() {
    std::vector<std::string> rows = {
        "RNBQKBNR", "PPPPPPPP", "........", "........",
        "........", "........", "pppppppp", "rnbqkbnr"};
    std::vector<char> b;
    b.reserve(64);

    for (const auto& row : rows) {
        for (char c : row) {
            b.push_back(c);
        }
    }

    return b;
}

positionState::positionState() : board(startBoard()), side(white), castling("KQkq"), epSquare(std::nullopt), halfmoveClock(0), fullmoveNumber(1) {
    history.push_back(positionKey());
}

positionState::positionState(std::vector<char> b, char s, std::string c, std::optional<int> ep, int hc, int fn, std::vector<std::uint64_t> hist) : board(b), side(s), castling(c), epSquare(ep), halfmoveClock(hc), fullmoveNumber(fn), history(hist) {
    if (history.empty()) {
        history.push_back(positionKey());
    }
}

positionState positionState::copy() const {
    return *this;
}

std::uint64_t positionState::positionKey() const {
    std::uint64_t hash = fnvOffsetBasis;

    for (int sq = 0; sq < 64; ++sq) {
        const std::uint64_t encodedPiece = static_cast<unsigned char>(board[sq]);
        hashCombine(hash, encodedPiece + 17ULL * static_cast<std::uint64_t>(sq + 1));
    }

    hashCombine(hash, static_cast<unsigned char>(side));

    std::uint64_t castlingMask = 0;

    if (castling.find('K') != std::string::npos) {
        castlingMask |= 1ULL;
    }

    if (castling.find('Q') != std::string::npos) {
        castlingMask |= 2ULL;
    }

    if (castling.find('k') != std::string::npos) {
        castlingMask |= 4ULL;
    }

    if (castling.find('q') != std::string::npos) {
        castlingMask |= 8ULL;
    }

    hashCombine(hash, castlingMask);

    hashCombine(hash, epSquare ? static_cast<std::uint64_t>(*epSquare + 1) : 0ULL);

    return hash;
}

std::string positionState::repetitionKey() const {
    std::string ep = epSquare ? sqToStr(*epSquare) : "-";
    std::string bStr(board.begin(), board.end());
    return bStr + " " + side + " " + castling + " " + ep;
}

std::optional<int> positionState::kingSquare(char side) const {
    char target = (side == white) ? 'K' : 'k';

    for (int sq = 0; sq < 64; ++sq) {
        if (board[sq] == target) {
            return sq;
        }
    }

    return std::nullopt;
}

bool positionState::attackedBy(int sq, char attackerSide) const {
    if (attackerSide == white) {
        for (int delta : {-9, -7}) {
            int fromSq = sq + delta;

            if (onBoard(fromSq) && stepOk(fromSq, sq, -delta) && board[fromSq] == 'P') {
                return true;
            }
        }
    } else {
        for (int delta : {9, 7}) {
            int fromSq = sq + delta;

            if (onBoard(fromSq) && stepOk(fromSq, sq, -delta) && board[fromSq] == 'p') {
                return true;
            }
        }
    }

    char attackerKnight = (attackerSide == white) ? 'N' : 'n';

    for (int d : knightDeltas) {
        int fromSq = sq - d;

        if (onBoard(fromSq) && stepOk(fromSq, sq, d) && board[fromSq] == attackerKnight) {
            return true;
        }
    }

    char attackerKing = (attackerSide == white) ? 'K' : 'k';

    for (int d : kingDeltas) {
        int fromSq = sq - d;

        if (onBoard(fromSq) && stepOk(fromSq, sq, d) && board[fromSq] == attackerKing) {
            return true;
        }
    }

    char attackerBishop = (attackerSide == white) ? 'B' : 'b';
    char attackerRook = (attackerSide == white) ? 'R' : 'r';
    char attackerQueen = (attackerSide == white) ? 'Q' : 'q';

    for (int d : bishopDeltas) {
        int cur = sq - d;
        int prev = sq;

        while (onBoard(cur) && stepOk(cur, prev, d)) {
            char p = board[cur];

            if (p != '.') {
                if (p == attackerBishop || p == attackerQueen) {
                    return true;
                }

                break;
            }

            prev = cur;
            cur -= d;
        }
    }

    for (int d : rookDeltas) {
        int cur = sq - d;
        int prev = sq;

        while (onBoard(cur) && stepOk(cur, prev, d)) {
            char p = board[cur];

            if (p != '.') {
                if (p == attackerRook || p == attackerQueen) {
                    return true;
                }

                break;
            }

            prev = cur;
            cur -= d;
        }
    }

    return false;
}

bool positionState::inCheck(std::optional<char> sideOpt) const {
    char s = sideOpt.value_or(side);
    auto ksq = kingSquare(s);

    if (!ksq) {
        return false;
    }

    return attackedBy(*ksq, opponent(s));
}

void positionState::pawnMoves(int sq, char piece, std::vector<moveType>& moves) const {
    char s = *pieceSide(piece);
    int direction = (s == white) ? 8 : -8;
    int startRank = (s == white) ? 1 : 6;
    int promotionRank = (s == white) ? 6 : 1;
    char enemy = opponent(s);

    int one = sq + direction;

    if (onBoard(one) && board[one] == '.') {
        if (rankOf(sq) == promotionRank) {
            for (char promo : {'Q', 'R', 'B', 'N'}) {
                moves.emplace_back(sq, one, s == white ? promo : std::tolower(promo), false, false, '.', piece);
            }
        } else {
            moves.emplace_back(sq, one, 0, false, false, '.', piece);
        }

        int two = sq + 2 * direction;

        if (rankOf(sq) == startRank && board[two] == '.') {
            moves.emplace_back(sq, two, 0, false, false, '.', piece);
        }
    }

    for (int d : {direction + 1, direction - 1}) {
        int toSq = sq + d;

        if (!onBoard(toSq) || std::abs(fileOf(toSq) - fileOf(sq)) != 1) {
            continue;
        }

        char target = board[toSq];

        if (target != '.' && pieceSide(target) == enemy) {
            if (rankOf(sq) == promotionRank) {
                for (char promo : {'Q', 'R', 'B', 'N'}) {
                    moves.emplace_back(sq, toSq, s == white ? promo : std::tolower(promo), false, false, target, piece);
                }
            } else {
                moves.emplace_back(sq, toSq, 0, false, false, target, piece);
            }
        }

        if (epSquare && toSq == *epSquare) {
            int capSq = toSq - direction;
            char capPiece = board[capSq];

            if (std::toupper(capPiece) == 'P' && pieceSide(capPiece) == enemy) {
                moves.emplace_back(sq, toSq, 0, true, false, capPiece, piece);
            }
        }
    }
}

void positionState::jumpMoves(int sq, char piece, const std::vector<int>& deltas, std::vector<moveType>& moves) const {
    char s = *pieceSide(piece);

    for (int d : deltas) {
        int toSq = sq + d;

        if (!onBoard(toSq) || !stepOk(sq, toSq, d)) {
            continue;
        }

        char target = board[toSq];

        if (target == '.' || pieceSide(target) != s) {
            moves.emplace_back(sq, toSq, 0, false, false, target, piece);
        }
    }
}

void positionState::sliderMoves(int sq, char piece, const std::vector<int>& deltas, std::vector<moveType>& moves) const {
    char s = *pieceSide(piece);

    for (int d : deltas) {
        int cur = sq + d;
        int prev = sq;

        while (onBoard(cur) && stepOk(prev, cur, d)) {
            char target = board[cur];

            if (target == '.') {
                moves.emplace_back(sq, cur, 0, false, false, '.', piece);
            } else {
                if (pieceSide(target) != s) {
                    moves.emplace_back(sq, cur, 0, false, false, target, piece);
                }

                break;
            }

            prev = cur;
            cur += d;
        }
    }
}

void positionState::castleMoves(int sq, char piece, std::vector<moveType>& moves) const {
    char s = *pieceSide(piece);
    const int a1 = 0;
    const int b1 = 1;
    const int c1 = 2;
    const int d1 = 3;
    const int e1 = 4;
    const int f1 = 5;
    const int g1 = 6;
    const int h1 = 7;
    const int a8 = 56;
    const int b8 = 57;
    const int c8 = 58;
    const int d8 = 59;
    const int e8 = 60;
    const int f8 = 61;
    const int g8 = 62;
    const int h8 = 63;

    if (s == white && sq == e1) {
        if (castling.find('K') != std::string::npos) {
            if (board[f1] == '.' && board[g1] == '.' && !inCheck(white) && !attackedBy(f1, black) && !attackedBy(g1, black) && board[h1] == 'R') {
                moves.emplace_back(sq, g1, 0, false, true, '.', piece);
            }
        }

        if (castling.find('Q') != std::string::npos) {
            if (board[d1] == '.' && board[c1] == '.' && board[b1] == '.' && !inCheck(white) && !attackedBy(d1, black) && !attackedBy(c1, black) && board[a1] == 'R') {
                moves.emplace_back(sq, c1, 0, false, true, '.', piece);
            }
        }
    } else if (s == black && sq == e8) {
        if (castling.find('k') != std::string::npos) {
            if (board[f8] == '.' && board[g8] == '.' && !inCheck(black) && !attackedBy(f8, white) && !attackedBy(g8, white) && board[h8] == 'r') {
                moves.emplace_back(sq, g8, 0, false, true, '.', piece);
            }
        }

        if (castling.find('q') != std::string::npos) {
            if (board[d8] == '.' && board[c8] == '.' && board[b8] == '.' && !inCheck(black) && !attackedBy(d8, white) && !attackedBy(c8, white) && board[a8] == 'r') {
                moves.emplace_back(sq, c8, 0, false, true, '.', piece);
            }
        }
    }
}

std::vector<moveType> positionState::generatePseudoLegalMoves() const {
    std::vector<moveType> moves;
    moves.reserve(40);

    for (int sq = 0; sq < 64; ++sq) {
        char piece = board[sq];

        if (piece == '.' || pieceSide(piece) != side) {
            continue;
        }

        char up = std::toupper(piece);

        if (up == 'P') {
            pawnMoves(sq, piece, moves);
        } else if (up == 'N') {
            jumpMoves(sq, piece, knightDeltas, moves);
        } else if (up == 'B') {
            sliderMoves(sq, piece, bishopDeltas, moves);
        } else if (up == 'R') {
            sliderMoves(sq, piece, rookDeltas, moves);
        } else if (up == 'Q') {
            sliderMoves(sq, piece, queenDeltas, moves);
        } else if (up == 'K') {
            jumpMoves(sq, piece, kingDeltas, moves);
            castleMoves(sq, piece, moves);
        }
    }

    return moves;
}

void removeChars(std::string& s, const std::string& chars) {
    s.erase(std::remove_if(s.begin(), s.end(), [&](char c) {
                return chars.find(c) != std::string::npos;
            }),
            s.end());
}

positionState positionState::makeMove(const moveType& moveData) const {
    positionState pos = this->copy();
    char piece = pos.board[moveData.fromSq];
    char target = pos.board[moveData.toSq];

    pos.board[moveData.fromSq] = '.';
    pos.epSquare = std::nullopt;

    if (std::toupper(piece) == 'P' || target != '.' || moveData.isEp) {
        pos.halfmoveClock = 0;
    } else {
        pos.halfmoveClock += 1;
    }

    if (moveData.isEp) {
        int direction = (*pieceSide(piece) == white) ? 8 : -8;
        int capSq = moveData.toSq - direction;
        pos.board[capSq] = '.';
        pos.board[moveData.toSq] = piece;
    } else if (moveData.isCastle) {
        pos.board[moveData.toSq] = piece;
        // Hardcoded integers for speed
        if (moveData.toSq == 6) {
            pos.board[7] = '.';
            pos.board[5] = 'R';
        } else if (moveData.toSq == 2) {
            pos.board[0] = '.';
            pos.board[3] = 'R';
        } else if (moveData.toSq == 62) {
            pos.board[63] = '.';
            pos.board[61] = 'r';
        } else if (moveData.toSq == 58) {
            pos.board[56] = '.';
            pos.board[59] = 'r';
        }
    } else {
        pos.board[moveData.toSq] = piece;
    }

    if (moveData.promotion) {
        pos.board[moveData.toSq] = moveData.promotion;
    }

    if (std::toupper(piece) == 'P' && std::abs(moveData.toSq - moveData.fromSq) == 16) {
        pos.epSquare = (moveData.fromSq + moveData.toSq) / 2;
    }

    std::string newCastling = pos.castling;

    if (piece == 'K') {
        removeChars(newCastling, "KQ");
    } else if (piece == 'k') {
        removeChars(newCastling, "kq");
    }

    if (moveData.fromSq == 7 || moveData.toSq == 7) {
        removeChars(newCastling, "K");
    }

    if (moveData.fromSq == 0 || moveData.toSq == 0) {
        removeChars(newCastling, "Q");
    }

    if (moveData.fromSq == 63 || moveData.toSq == 63) {
        removeChars(newCastling, "k");
    }

    if (moveData.fromSq == 56 || moveData.toSq == 56) {
        removeChars(newCastling, "q");
    }

    pos.castling = newCastling;
    pos.side = opponent(this->side);

    if (this->side == black) {
        pos.fullmoveNumber += 1;
    }

    pos.history.push_back(pos.positionKey());
    return pos;
}

std::vector<moveType> positionState::legalMoves() const {
    std::vector<moveType> legals;
    legals.reserve(40);

    for (const auto& mv : generatePseudoLegalMoves()) {
        positionState newPos = makeMove(mv);

        if (!newPos.inCheck(opponent(newPos.side))) {
            legals.push_back(mv);
        }
    }

    return legals;
}

std::vector<moveType> positionState::legalMovesList() const {
    return legalMoves();
}

bool positionState::isCheckmate() const {
    return inCheck(side) && legalMovesList().empty();
}

bool positionState::isStalemate() const {
    return !inCheck(side) && legalMovesList().empty();
}

bool positionState::isThreefoldRepetition() const {
    int count = 0;
    std::uint64_t key = positionKey();

    for (const auto& h : history) {
        if (h == key) {
            count++;
        }
    }

    return count >= 3;
}

bool positionState::isFiftyMoveRule() const {
    return halfmoveClock >= 100;
}

bool positionState::isInsufficientMaterial() const {
    std::vector<char> pieces;

    for (char p : board) {
        if (p != '.') {
            pieces.push_back(p);
        }
    }

    auto sortKey = [](char a, char b) {
        if (std::tolower(a) != std::tolower(b)) {
            return std::tolower(a) < std::tolower(b);
        }

        return false;
    };
    std::vector<char> sortedPieces = pieces;
    std::stable_sort(sortedPieces.begin(), sortedPieces.end(), sortKey);

    if (sortedPieces.size() == 2 && sortedPieces[0] == 'K' && sortedPieces[1] == 'k') {
        return true;
    }

    std::vector<char> nonKings;

    for (char p : pieces) {
        if (std::toupper(p) != 'K') {
            nonKings.push_back(p);
        }
    }

    if (nonKings.size() == 1 && (std::toupper(nonKings[0]) == 'B' || std::toupper(nonKings[0]) == 'N')) {
        return true;
    }

    if (nonKings.size() == 2 && std::toupper(nonKings[0]) == 'B' && std::toupper(nonKings[1]) == 'B') {
        std::vector<int> bishopSquares;

        for (int i = 0; i < 64; ++i) {
            if (std::toupper(board[i]) == 'B') {
                bishopSquares.push_back(i);
            }
        }

        if (bishopSquares.size() == 2) {
            int c1 = (fileOf(bishopSquares[0]) + rankOf(bishopSquares[0])) % 2;
            int c2 = (fileOf(bishopSquares[1]) + rankOf(bishopSquares[1])) % 2;

            if (c1 == c2) {
                return true;
            }
        }
    }

    return false;
}

std::optional<terminalStateData> positionState::terminalState() const {
    bool checked = inCheck(side);
    std::vector<moveType> moves = legalMoves();

    if (moves.empty()) {
        if (checked) {
            std::string winner = (side == white) ? "Black" : "White";
            return terminalStateData{"checkmate", winner == "Black" ? "0-1" : "1-0", winner + " wins by checkmate"};
        }

        return terminalStateData{"stalemate", "1/2-1/2", "Draw by stalemate"};
    }

    if (isInsufficientMaterial()) {
        return terminalStateData{"insufficient_material", "1/2-1/2", "Draw by insufficient material"};
    }

    if (isFiftyMoveRule()) {
        return terminalStateData{"fifty_move_rule", "1/2-1/2", "Draw by fifty-move rule"};
    }

    if (isThreefoldRepetition()) {
        return terminalStateData{"threefold_repetition", "1/2-1/2", "Draw by threefold repetition"};
    }

    return std::nullopt;
}

// OPTIMIZED: Uses fast 2D arrays instead of dynamic map allocations!
int evaluatePawnStructure(const std::vector<int>& whitePawns, const std::vector<int>& blackPawns, bool endgame) {
    int score = 0;

    int wCounts[8] = {0};
    int bCounts[8] = {0};
    int wRanks[8][8];
    int bRanks[8][8];

    for (int sq : whitePawns) {
        int f = fileOf(sq);
        wRanks[f][wCounts[f]++] = rankOf(sq);
    }

    for (int sq : blackPawns) {
        int f = fileOf(sq);
        bRanks[f][bCounts[f]++] = rankOf(sq);
    }

    for (int f = 0; f < 8; ++f) {
        if (wCounts[f] > 1) {
            score -= 12 * (wCounts[f] - 1);
        }

        if (bCounts[f] > 1) {
            score += 12 * (bCounts[f] - 1);
        }

        bool wIsolated = (f == 0 || wCounts[f - 1] == 0) && (f == 7 || wCounts[f + 1] == 0);
        bool bIsolated = (f == 0 || bCounts[f - 1] == 0) && (f == 7 || bCounts[f + 1] == 0);

        if (wIsolated) {
            score -= 10 * wCounts[f];
        }

        if (bIsolated) {
            score += 10 * bCounts[f];
        }

        for (int i = 0; i < wCounts[f]; ++i) {
            int r = wRanks[f][i];
            bool passed = true;

            for (int ef = std::max(0, f - 1); ef <= std::min(7, f + 1); ++ef) {
                for (int j = 0; j < bCounts[ef]; ++j) {
                    if (bRanks[ef][j] > r) {
                        passed = false;
                        break;
                    }
                }

                if (!passed) {
                    break;
                }
            }

            if (!passed) {
                continue;
            }

            int advancement = std::max(0, r - 1);
            int passedBonus = 15 + 5 * advancement;

            if (endgame) {
                passedBonus += 5 + 3 * advancement;
            }

            score += passedBonus;
        }

        for (int i = 0; i < bCounts[f]; ++i) {
            int r = bRanks[f][i];
            bool passed = true;

            for (int ef = std::max(0, f - 1); ef <= std::min(7, f + 1); ++ef) {
                for (int j = 0; j < wCounts[ef]; ++j) {
                    if (wRanks[ef][j] < r) {
                        passed = false;
                        break;
                    }
                }

                if (!passed) {
                    break;
                }
            }

            if (!passed) {
                continue;
            }

            int advancement = std::max(0, 6 - r);
            int passedBonus = 15 + 5 * advancement;

            if (endgame) {
                passedBonus += 5 + 3 * advancement;
            }

            score -= passedBonus;
        }
    }

    return score;
}

int kingCentrality(int sq) {
    int f = fileOf(sq), r = rankOf(sq);
    return 14 - (std::abs(3.5 - f) + std::abs(3.5 - r)) * 4;
}

int countPseudoMoves(const positionState& pos) {
    return pos.generatePseudoLegalMoves().size();
}

// OPTIMIZED: Uses fixed memory to prevent dynamic unordered_map thrashing.
struct evalCacheEntry {
    std::uint64_t key;
    int score;
};
const int evalCacheSize = 500000;
static std::vector<evalCacheEntry> evalCache(evalCacheSize, {0, 0});

void clearEvaluationCache() {
    for (auto& entry : evalCache) {
        entry = {0, 0};
    }
}

int evaluate(positionState& pos) {
    std::uint64_t hashVal = pos.positionKey();
    int cacheIndex = static_cast<int>(hashVal % evalCacheSize);

    if (evalCache[cacheIndex].key == hashVal) {
        return evalCache[cacheIndex].score;
    }

    int whiteMaterial = 0, blackMaterial = 0, whitePs = 0, blackPs = 0;
    int whiteBishops = 0, blackBishops = 0, totalNonPawnMaterial = 0;
    std::vector<int> whitePawns, blackPawns;
    whitePawns.reserve(8);
    blackPawns.reserve(8);
    std::optional<int> whiteKing, blackKing;

    for (int sq = 0; sq < 64; ++sq) {
        char piece = pos.board[sq];

        if (piece == '.') {
            continue;
        }

        int val = pieceValue(piece);
        char up = std::toupper(static_cast<unsigned char>(piece));

        if (up != 'P' && up != 'K') {
            totalNonPawnMaterial += val;
        }

        if (std::isupper(static_cast<unsigned char>(piece))) {
            whiteMaterial += val;

            if (up == 'B') {
                whiteBishops++;
            }

            if (up == 'P') {
                whitePawns.push_back(sq);
                whitePs += pstPawn[sq];
            } else if (up == 'K') {
                whiteKing = sq;
            } else {
                whitePs += pstForPiece(up)[sq];
            }
        } else {
            blackMaterial += val;

            if (up == 'B') {
                blackBishops++;
            }

            if (up == 'P') {
                blackPawns.push_back(sq);
                blackPs += pstPawn[mirrorSq(sq)];
            } else if (up == 'K') {
                blackKing = sq;
            } else {
                blackPs += pstForPiece(up)[mirrorSq(sq)];
            }
        }
    }

    bool endgame = totalNonPawnMaterial <= 2600;

    if (whiteKing) {
        whitePs += endgame ? pstKingEnd[*whiteKing] : pstKingMid[*whiteKing];
    }

    if (blackKing) {
        blackPs += endgame ? pstKingEnd[mirrorSq(*blackKing)] : pstKingMid[mirrorSq(*blackKing)];
    }

    int score = (whiteMaterial - blackMaterial) + (whitePs - blackPs);

    if (whiteBishops >= 2) {
        score += 30;
    }

    if (blackBishops >= 2) {
        score -= 30;
    }

    score += evaluatePawnStructure(whitePawns, blackPawns, endgame);

    char currentSide = pos.side;
    int myMoves = countPseudoMoves(pos);
    pos.side = opponent(pos.side);
    int oppMoves = countPseudoMoves(pos);
    pos.side = currentSide;

    int mobilityBonus = 3 * (myMoves - oppMoves);
    score += (currentSide == white) ? mobilityBonus : -mobilityBonus;

    if (endgame && whiteKing && blackKing) {
        score += kingCentrality(*whiteKing);
        score -= kingCentrality(*blackKing);
    }

    int finalScore = (pos.side == white) ? score : -score;

    evalCache[cacheIndex] = {hashVal, finalScore};

    return finalScore;
}

std::vector<std::string> split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);

    while (std::getline(tokenStream, token, delimiter)) {
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }

    return tokens;
}

positionState parseFen(const std::string& fen) {
    auto parts = split(fen, ' ');
    std::string boardPart = parts[0];
    char side = parts[1][0];
    std::string castling = parts[2] != "-" ? parts[2] : "";
    std::optional<int> ep = parts[3] != "-" ? std::make_optional(strToSq(parts[3])) : std::nullopt;
    int halfmove = std::stoi(parts[4]);
    int fullmove = std::stoi(parts[5]);

    std::vector<char> board;
    board.reserve(64);
    auto ranks = split(boardPart, '/');
    std::reverse(ranks.begin(), ranks.end());

    for (const auto& rank : ranks) {
        for (char ch : rank) {
            if (std::isdigit(ch)) {
                for (int i = 0; i < ch - '0'; ++i) {
                    board.push_back('.');
                }
            } else {
                board.push_back(ch);
            }
        }
    }

    return positionState(board, side, castling, ep, halfmove, fullmove, {});
}

std::string toFen(const positionState& pos) {
    std::vector<std::string> rows;

    for (int r = 7; r >= 0; --r) {
        std::string row = "";
        int empty = 0;

        for (int f = 0; f < 8; ++f) {
            char p = pos.board[r * 8 + f];

            if (p == '.') {
                empty++;
            } else {
                if (empty) {
                    row += std::to_string(empty);
                    empty = 0;
                }

                row += p;
            }
        }

        if (empty) {
            row += std::to_string(empty);
        }

        rows.push_back(row);
    }

    std::string boardPart = rows[0];

    for (size_t i = 1; i < rows.size(); ++i) {
        boardPart += "/" + rows[i];
    }

    std::string castling = pos.castling.empty() ? "-" : pos.castling;
    std::string ep = pos.epSquare ? sqToStr(*pos.epSquare) : "-";

    return boardPart + " " + pos.side + " " + castling + " " + ep + " " + std::to_string(pos.halfmoveClock) + " " + std::to_string(pos.fullmoveNumber);
}
