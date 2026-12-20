#include "game.h"
#include "search.h"
#include "pgn.h"
#include <iostream>
#include <chrono>
#include <algorithm> // Added for std::remove

// Helper to strip '+' and '#' from SAN strings so exact matching isn't required
std::string strip_symbols(std::string s) {
    s.erase(std::remove(s.begin(), s.end(), '+'), s.end());
    s.erase(std::remove(s.begin(), s.end(), '#'), s.end());
    return s;
}

GameResult simulate_game(int max_fullmoves, int depth, const std::optional<std::string>& start_fen, const std::map<std::string, std::string>& headers, const std::string& human_side) {
    Position pos = start_fen.has_value() ? parse_fen(start_fen.value()) : Position();
    std::vector<std::string> san_moves;
    std::vector<std::string> uci_moves;

    std::string result, reason;

    while (true) {
        auto terminal = pos.terminal_state();
        if (terminal) {
            result = terminal->result;
            reason = terminal->reason;
            break;
        }

        if (pos.fullmove_number > max_fullmoves) {
            result = "1/2-1/2";
            reason = "Stopped after " + std::to_string(max_fullmoves) + " full moves";
            break;
        }

        bool white_to_move = (pos.side == 'w' || pos.side == 'W'); 
        bool is_human_turn = (human_side == "both") ||
                             (human_side == "white" && white_to_move) ||
                             (human_side == "black" && !white_to_move);

        std::optional<Move> final_move = std::nullopt;

        if (is_human_turn) {
            auto legals = pos.legal_moves();
            bool valid_input = false;
            
            while (!valid_input) {
                std::string move_input;
                std::cout << "Enter move: ";
                std::cin >> move_input;
                
                std::string clean_input = strip_symbols(move_input);

                for (const auto& m : legals) {
                    std::string engine_san = san_for_move(pos, m);
                    std::string clean_san = strip_symbols(engine_san);

                    // Check if input matches either the UCI format OR the stripped SAN format
                    if (m.uci() == move_input || clean_san == clean_input) {
                        final_move = m;
                        valid_input = true;
                        break;
                    }
                }
                
                if (!valid_input) {
                    std::cout << "Invalid move. Try again.\n";
                }
            }
        } else {
            auto [bot_move, bot_score] = find_best_move(pos, depth);
            final_move = bot_move;

            if (final_move.has_value()) {
                std::string san_move = san_for_move(pos, final_move.value());
                // Only print the bot's move
                std::cout << "Bot played: " << san_move << std::endl;
            }
        }

        if (!final_move.has_value()) {
            auto fallback = pos.terminal_state();
            if (!fallback) {
                result = "1/2-1/2";
                reason = "Game ended without a legal move";
            } else {
                result = fallback->result;
                reason = fallback->reason;
            }
            break;
        }

        std::string san_move = san_for_move(pos, final_move.value());
        san_moves.push_back(san_move);
        uci_moves.push_back(final_move->uci());
        
        pos = pos.make_move(final_move.value());
    }

    std::string pgn = moves_to_pgn(san_moves, result, headers);
    return {result, reason, to_fen(pos), san_moves, uci_moves, pgn};
}