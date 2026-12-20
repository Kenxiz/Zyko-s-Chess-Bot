#include "game.h"
#include "perft.h"
#include "evaluation_tests.h"
#include "search_tests.h"
#include "pvsTests.h"
#include "aspirationTests.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc > 1) {
        if (std::string(argv[1]) == "--evaluation-tests" || std::string(argv[1]) == "--eval-tests") {
            return runEvaluationTests(std::cout) ? 0 : 1;
        }

        if (std::string(argv[1]) == "--search-tests" || std::string(argv[1]) == "--quiescence-tests") {
            return runSearchRegressionTests(std::cout) ? 0 : 1;
        }

        if (std::string(argv[1]) == "--pvs-tests") {
            return runPvsTests(std::cout) ? 0 : 1;
        }

        if (std::string(argv[1]) == "--aspiration-tests") {
            return runAspirationTests(std::cout) ? 0 : 1;
        }

        return runPerftCli(argc, argv);
    }

    constexpr int botSearchDepth = 3;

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

        std::string humanSide = "none";

        if (mode == "white" || mode == "black" || mode == "both") {
            humanSide = mode;
        } else if (mode != "bot") {
            std::cout << "Unrecognized mode. Defaulting to bot self-play.\n";
        }

        std::map<std::string, std::string> headers = {
            {"Event", humanSide == "none" ? "Bot Self-Play" : "Human vs Bot"},
            {"Site", "Local Console"},
            {"White", (humanSide == "white" || humanSide == "both") ? "Human" : "SimpleCppBot"},
            {"Black", (humanSide == "black" || humanSide == "both") ? "Human" : "SimpleCppBot"}};

        std::cout << "\n--- Starting Game! ---\n";

        gameResult game = simulateGame(100, botSearchDepth, std::nullopt, headers, humanSide);

        std::cout << "\n--- Game Over ---" << std::endl;
        std::cout << "Result: " << game.result << " (" << game.reason << ")" << std::endl;
        std::cout << "\nPGN:\n" << game.pgn << std::endl;

        std::string playAgain;
        std::cout << "\nStart another game? (y/n): ";

        if (!(std::cin >> playAgain)) {
            return 0;
        }

        if (playAgain != "y" && playAgain != "Y" && playAgain != "yes" && playAgain != "YES" && playAgain != "Yes") {
            std::cout << "Closing ChessBot.\n";
            break;
        }
    }

    return 0;
}
