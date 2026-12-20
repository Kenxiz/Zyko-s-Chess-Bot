#pragma once
#include <string>
#include <vector>
#include <optional>
#include <unordered_map>
#include <cstdint>
#include "constants.h"

std::string sqToStr(int sq);
int strToSq(const std::string& s);
int mirrorSq(int sq);
char opponent(char side);
int pieceValue(char piece);
std::optional<char> pieceSide(char piece);
bool onBoard(int sq);
int fileOf(int sq);
int rankOf(int sq);
bool stepOk(int fromSq, int toSq, int delta);

struct moveType {
    int fromSq;
    int toSq;
    char promotion;
    bool isEp;
    bool isCastle;
    char captured;
    char piece;

    moveType(int f = -1, int t = -1, char promo = 0, bool ep = false, bool castle = false, char cap = '.', char p = '.')
        : fromSq(f), toSq(t), promotion(promo), isEp(ep), isCastle(castle), captured(cap), piece(p) {
    }

    std::string uci() const;
    bool isValid() const;
    bool sameMove(const moveType& other) const;
};

struct terminalStateData {
    std::string type;
    std::string result;
    std::string reason;
};

class positionState {
  public:
    std::vector<char> board;
    char side;
    std::string castling;
    std::optional<int> epSquare;
    int halfmoveClock;
    int fullmoveNumber;
    std::vector<std::uint64_t> history;

    positionState();
    positionState(std::vector<char> b, char s, std::string c, std::optional<int> ep, int hc, int fn, std::vector<std::uint64_t> hist);

    static std::vector<char> startBoard();
    positionState copy() const;
    std::uint64_t positionKey() const;
    std::string repetitionKey() const;
    std::optional<int> kingSquare(char side) const;
    bool attackedBy(int sq, char attackerSide) const;
    bool inCheck(std::optional<char> sideOpt = std::nullopt) const;

    std::vector<moveType> generatePseudoLegalMoves() const;
    void pawnMoves(int sq, char piece, std::vector<moveType>& moves) const;
    void jumpMoves(int sq, char piece, const std::vector<int>& deltas, std::vector<moveType>& moves) const;
    void sliderMoves(int sq, char piece, const std::vector<int>& deltas, std::vector<moveType>& moves) const;
    void castleMoves(int sq, char piece, std::vector<moveType>& moves) const;

    positionState makeMove(const moveType& moveData) const;
    std::vector<moveType> legalMoves() const;
    std::vector<moveType> legalMovesList() const;

    bool isCheckmate() const;
    bool isStalemate() const;
    bool isThreefoldRepetition() const;
    bool isFiftyMoveRule() const;
    bool isInsufficientMaterial() const;

    std::optional<terminalStateData> terminalState() const;
};

int evaluatePawnStructure(const std::vector<int>& whitePawns, const std::vector<int>& blackPawns, bool endgame = false);
int kingCentrality(int sq);
int countPseudoMoves(const positionState& pos);
int evaluate(positionState& pos);
void clearEvaluationCache();

positionState parseFen(const std::string& fen);
std::string toFen(const positionState& pos);
