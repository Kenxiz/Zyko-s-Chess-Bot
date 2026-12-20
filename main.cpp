#include "game.h"
#include "perft.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc > 1) {
        return run_perft_cli(argc, argv);
    }

    constexpr int BOT_SEARCH_DEPTH = 3;

    while (true) {
        std::string mode;
        std::cout << "Select game mode (white / black / both / bot / quit): ";
        if (!(std::cin >> mode)) {
            return 0;
        }

        if (mode == "quit" || mode == "exit") {
            std::cout << "Closing ChessBot.\n";
            break;
        }

        std::string human_side = "none";
        if (mode == "white" || mode == "black" || mode == "both") {
            human_side = mode;
        } else if (mode != "bot") {
            std::cout << "Unrecognized mode. Defaulting to bot self-play.\n";
        }

        std::map<std::string, std::string> headers = {
            {"Event", human_side == "none" ? "Bot Self-Play" : "Human vs Bot"},
            {"Site", "Local Console"},
            {"White", (human_side == "white" || human_side == "both") ? "Human" : "SimpleCppBot"},
            {"Black", (human_side == "black" || human_side == "both") ? "Human" : "SimpleCppBot"}
        };

        std::cout << "\n--- Starting Game! ---\n";
        
        GameResult game = simulate_game(100, BOT_SEARCH_DEPTH, std::nullopt, headers, human_side);
        
        std::cout << "\n--- Game Over ---" << std::endl;
        std::cout << "Result: " << game.result << " (" << game.reason << ")" << std::endl;
        std::cout << "\nPGN:\n" << game.pgn << std::endl;

        std::string play_again;
        std::cout << "\nStart another game? (y/n): ";
        if (!(std::cin >> play_again)) {
            return 0;
        }

        if (play_again != "y" && play_again != "Y" &&
            play_again != "yes" && play_again != "YES" && play_again != "Yes") {
            std::cout << "Closing ChessBot.\n";
            break;
        }
    } 

    return 0;
}
