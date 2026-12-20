#include "perft.h"
#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
const std::string START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

bool is_fen_piece(char piece) {
    return piece == 'P' || piece == 'N' || piece == 'B' || piece == 'R' || piece == 'Q' || piece == 'K' ||
           piece == 'p' || piece == 'n' || piece == 'b' || piece == 'r' || piece == 'q' || piece == 'k';
}

bool parse_integer(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }

    std::size_t consumed = 0;

    try {
        long long parsed = std::stoll(text, &consumed);
        if (consumed != text.size() || parsed < 0 || parsed > std::numeric_limits<int>::max()) {
            return false;
        }

        value = static_cast<int>(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

bool validate_fen(const std::string& fen, std::string& error) {
    std::istringstream stream(fen);
    std::vector<std::string> fields;
    std::string field;

    while (stream >> field) {
        fields.push_back(field);
    }

    if (fields.size() != 6) {
        error = "FEN must contain exactly six fields";
        return false;
    }

    int white_kings = 0;
    int black_kings = 0;
    std::size_t rank_start = 0;

    for (int rank = 0; rank < 8; ++rank) {
        std::size_t rank_end = fields[0].find('/', rank_start);
        if (rank == 7) {
            rank_end = fields[0].size();
        }

        if (rank_end == std::string::npos || rank_end <= rank_start) {
            error = "FEN board must contain eight non-empty ranks";
            return false;
        }

        int squares = 0;
        for (std::size_t index = rank_start; index < rank_end; ++index) {
            char piece = fields[0][index];
            if (std::isdigit(static_cast<unsigned char>(piece))) {
                int empty_squares = piece - '0';
                if (empty_squares < 1 || empty_squares > 8) {
                    error = "FEN board contains an invalid empty-square count";
                    return false;
                }
                squares += empty_squares;
            } else if (is_fen_piece(piece)) {
                squares++;
                if (piece == 'K') {
                    white_kings++;
                } else if (piece == 'k') {
                    black_kings++;
                }
            } else {
                error = "FEN board contains an invalid piece character";
                return false;
            }
        }

        if (squares != 8) {
            error = "each FEN board rank must contain exactly eight squares";
            return false;
        }

        rank_start = rank_end + 1;
    }

    if (rank_start != fields[0].size() + 1 || white_kings != 1 || black_kings != 1) {
        error = "FEN board must contain exactly one king for each side";
        return false;
    }

    if (fields[1] != "w" && fields[1] != "b") {
        error = "FEN side-to-move field must be w or b";
        return false;
    }

    if (fields[2] != "-") {
        std::string seen;
        for (char right : fields[2]) {
            if ((right != 'K' && right != 'Q' && right != 'k' && right != 'q') || seen.find(right) != std::string::npos) {
                error = "FEN castling-rights field is invalid";
                return false;
            }
            seen += right;
        }
    }

    if (fields[3] != "-") {
        if (fields[3].size() != 2 || fields[3][0] < 'a' || fields[3][0] > 'h' ||
            (fields[3][1] != '3' && fields[3][1] != '6')) {
            error = "FEN en-passant field is invalid";
            return false;
        }
    }

    int halfmove_clock = 0;
    int fullmove_number = 0;
    if (!parse_integer(fields[4], halfmove_clock) || !parse_integer(fields[5], fullmove_number) || fullmove_number < 1) {
        error = "FEN move counters are invalid";
        return false;
    }

    return true;
}

bool parse_position(const std::string& fen, Position& pos, std::string& error) {
    if (!validate_fen(fen, error)) {
        return false;
    }

    try {
        pos = parse_fen(fen);
        return true;
    } catch (...) {
        error = "FEN could not be parsed";
        return false;
    }
}

std::string join_arguments(int argc, char* argv[], int start_index) {
    std::string value;

    for (int index = start_index; index < argc; ++index) {
        if (!value.empty()) {
            value += ' ';
        }
        value += argv[index];
    }

    return value;
}

bool parse_depth(const std::string& text, int& depth) {
    if (!parse_integer(text, depth)) {
        return false;
    }

    return depth >= 0;
}

std::string count_difference(std::uint64_t actual, std::uint64_t expected) {
    if (actual >= expected) {
        return "+" + std::to_string(actual - expected);
    }

    return "-" + std::to_string(expected - actual);
}

void print_usage(std::ostream& output) {
    output << "Perft usage:\n";
    output << "  chessbot --perft-suite\n";
    output << "  chessbot --perft <depth> [FEN]\n";
    output << "  chessbot --divide <depth> [FEN]\n";
    output << "If FEN is omitted, the standard starting position is used.\n";
}
}

std::uint64_t perft(const Position& pos, int depth) {
    if (depth < 0) {
        return 0;
    }

    if (depth == 0) {
        return 1;
    }

    std::vector<Move> moves = pos.legal_moves();
    if (depth == 1) {
        return static_cast<std::uint64_t>(moves.size());
    }

    std::uint64_t nodes = 0;
    for (const auto& move : moves) {
        nodes += perft(pos.make_move(move), depth - 1);
    }

    return nodes;
}

std::vector<PerftDivideEntry> perft_divide(const Position& pos, int depth) {
    std::vector<PerftDivideEntry> results;
    if (depth < 1) {
        return results;
    }

    std::vector<Move> moves = pos.legal_moves();
    results.reserve(moves.size());

    for (const auto& move : moves) {
        results.push_back({move.uci(), perft(pos.make_move(move), depth - 1)});
    }

    return results;
}

std::vector<PerftTestCase> perft_test_cases() {
    return {
        {"Starting position", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", {20, 400, 8902, 197281, 4865609}},
        {"Kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", {48, 2039, 97862, 4085603}},
        {"Position 3: discovered checks and en passant", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", {14, 191, 2812, 43238}},
        {"Position 4: promotions and discovered checks", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", {6, 264, 9467, 422333}},
        {"Position 5: promotion and tactical legality", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", {44, 1486, 62379}},
        {"Position 6: pins and king safety", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", {46, 2079, 89890}}
    };
}

std::string default_perft_fen() {
    return START_FEN;
}

bool run_perft_suite(std::ostream& output) {
    bool all_passed = true;
    int passed = 0;
    int failed = 0;

    for (const auto& test_case : perft_test_cases()) {
        Position pos;
        std::string error;
        if (!parse_position(test_case.fen, pos, error)) {
            output << "[FAIL] " << test_case.name << " could not load FEN: " << error << "\n";
            output << "       FEN: " << test_case.fen << "\n";
            all_passed = false;
            failed += static_cast<int>(test_case.expected.size());
            continue;
        }

        for (std::size_t index = 0; index < test_case.expected.size(); ++index) {
            int depth = static_cast<int>(index) + 1;
            std::uint64_t expected = test_case.expected[index];
            std::uint64_t actual = perft(pos, depth);
            std::string difference = count_difference(actual, expected);

            if (actual == expected) {
                output << "[PASS] " << test_case.name << " depth " << depth << " nodes " << actual << "\n";
                passed++;
            } else {
                output << "[FAIL] " << test_case.name << "\n";
                output << "       FEN: " << test_case.fen << "\n";
                output << "       depth: " << depth << " expected: " << expected << " actual: " << actual << " difference: " << difference << "\n";
                all_passed = false;
                failed++;
            }
        }
    }

    output << "Perft suite: " << (all_passed ? "PASS" : "FAIL") << " (" << passed << " passed, " << failed << " failed)\n";
    return all_passed;
}

int run_perft_cli(int argc, char* argv[]) {
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        print_usage(std::cout);
        return argc < 2 ? 1 : 0;
    }

    std::string command = argv[1];
    if (command == "--perft-suite" || command == "--perft-tests") {
        return run_perft_suite(std::cout) ? 0 : 1;
    }

    if (command != "--perft" && command != "--divide" && command != "--perft-divide") {
        std::cerr << "Unknown Perft command: " << command << "\n";
        print_usage(std::cerr);
        return 1;
    }

    if (argc < 3) {
        std::cerr << "A non-negative search depth is required.\n";
        print_usage(std::cerr);
        return 1;
    }

    int depth = 0;
    if (!parse_depth(argv[2], depth)) {
        std::cerr << "Invalid Perft depth: " << argv[2] << "\n";
        return 1;
    }

    int fen_start = 3;
    if (fen_start < argc && std::string(argv[fen_start]) == "--fen") {
        fen_start++;
    }

    std::string fen = fen_start < argc ? join_arguments(argc, argv, fen_start) : default_perft_fen();
    Position pos;
    std::string error;
    if (!parse_position(fen, pos, error)) {
        std::cerr << "Invalid FEN: " << error << "\n";
        std::cerr << "FEN: " << fen << "\n";
        return 1;
    }

    if (command == "--perft") {
        std::cout << "FEN: " << fen << "\n";
        std::cout << "Depth: " << depth << "\n";
        std::cout << "Nodes: " << perft(pos, depth) << "\n";
        return 0;
    }

    if (depth < 1) {
        std::cerr << "Perft Divide requires a depth of at least 1.\n";
        return 1;
    }

    std::vector<PerftDivideEntry> results = perft_divide(pos, depth);
    std::uint64_t total = 0;
    std::cout << "FEN: " << fen << "\n";
    std::cout << "Depth: " << depth << "\n";
    for (const auto& result : results) {
        std::cout << result.move << ": " << result.nodes << "\n";
        total += result.nodes;
    }
    std::cout << "Total: " << total << "\n";
    return 0;
}
