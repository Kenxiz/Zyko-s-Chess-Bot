#include "game.h"
#include "search.h"
#include "pgn.h"
#include <iostream>
#include <chrono>
#include <algorithm>

std::string stripSymbols(std::string s) {
    s.erase(std::remove(s.begin(), s.end(), '+'), s.end());
    s.erase(std::remove(s.begin(), s.end(), '#'), s.end());
    return s;
}

gameResult simulateGame(int maxFullmoves, int depth, const std::optional<std::string>& startFen, const std::map<std::string, std::string>& headers, const std::string& humanSide) {
    positionState pos = startFen.has_value() ? parseFen(startFen.value()) : positionState();
    std::vector<std::string> sanMoves;
    std::vector<std::string> uciMoves;

    std::string result;
    std::string reason;

    while (true) {
        auto terminal = pos.terminalState();

        if (terminal) {
            result = terminal->result;
            reason = terminal->reason;
            break;
        }

        if (pos.fullmoveNumber > maxFullmoves) {
            result = "1/2-1/2";
            reason = "Stopped after " + std::to_string(maxFullmoves) + " full moves";
            break;
        }

        bool whiteToMove = pos.side == 'w' || pos.side == 'W';
        bool isHumanTurn = (humanSide == "both") || (humanSide == "white" && whiteToMove) || (humanSide == "black" && !whiteToMove);

        std::optional<moveType> finalMove = std::nullopt;

        if (isHumanTurn) {
            auto legals = pos.legalMoves();
            bool validInput = false;

            while (!validInput) {
                std::string moveInput;
                std::cout << "Enter move: ";
                std::cin >> moveInput;
                std::string cleanInput = stripSymbols(moveInput);

                for (const auto& m : legals) {
                    std::string engineSan = sanForMove(pos, m);
                    std::string cleanSan = stripSymbols(engineSan);

                    if (m.uci() == moveInput || cleanSan == cleanInput) {
                        finalMove = m;
                        validInput = true;
                        break;
                    }
                }

                if (!validInput) {
                    std::cout << "Invalid move. Try again.\n";
                }
            }
        } else {
            auto [botMove, botScore] = findBestMove(pos, depth);
            finalMove = botMove;

            if (finalMove.has_value()) {
                std::string sanMove = sanForMove(pos, finalMove.value());
                std::cout << "Bot played: " << sanMove << std::endl;
            }
        }

        if (!finalMove.has_value()) {
            auto fallback = pos.terminalState();

            if (!fallback) {
                result = "1/2-1/2";
                reason = "Game ended without a legal move";
            } else {
                result = fallback->result;
                reason = fallback->reason;
            }

            break;
        }

        std::string sanMove = sanForMove(pos, finalMove.value());
        sanMoves.push_back(sanMove);
        uciMoves.push_back(finalMove->uci());
        pos = pos.makeMove(finalMove.value());
    }

    std::string pgn = movesToPgn(sanMoves, result, headers);
    return {result, reason, toFen(pos), sanMoves, uciMoves, pgn};
}
