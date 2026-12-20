#include "perft.h"
#include <cctype>
#include <iostream>
#include <limits>
#include <sstream>

namespace {
const std::string startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

bool isFenPiece(char piece) {
    return piece == 'P' || piece == 'N' || piece == 'B' || piece == 'R' || piece == 'Q' || piece == 'K' || piece == 'p' || piece == 'n' || piece == 'b' || piece == 'r' || piece == 'q' || piece == 'k';
}

bool parseInteger(const std::string& text, int& value) {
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

bool validateFen(const std::string& fen, std::string& error) {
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

    int whiteKings = 0;
    int blackKings = 0;
    std::size_t rankStart = 0;

    for (int rank = 0; rank < 8; ++rank) {
        std::size_t rankEnd = fields[0].find('/', rankStart);

        if (rank == 7) {
            rankEnd = fields[0].size();
        }

        if (rankEnd == std::string::npos || rankEnd <= rankStart) {
            error = "FEN board must contain eight non-empty ranks";
            return false;
        }

        int squares = 0;

        for (std::size_t index = rankStart; index < rankEnd; ++index) {
            char piece = fields[0][index];

            if (std::isdigit(static_cast<unsigned char>(piece))) {
                int emptySquares = piece - '0';

                if (emptySquares < 1 || emptySquares > 8) {
                    error = "FEN board contains an invalid empty-square count";
                    return false;
                }

                squares += emptySquares;
            } else if (isFenPiece(piece)) {
                squares++;

                if (piece == 'K') {
                    whiteKings++;
                } else if (piece == 'k') {
                    blackKings++;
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

        rankStart = rankEnd + 1;
    }

    if (rankStart != fields[0].size() + 1 || whiteKings != 1 || blackKings != 1) {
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
        if (fields[3].size() != 2 || fields[3][0] < 'a' || fields[3][0] > 'h' || (fields[3][1] != '3' && fields[3][1] != '6')) {
            error = "FEN en-passant field is invalid";
            return false;
        }
    }

    int halfmoveClock = 0;
    int fullmoveNumber = 0;

    if (!parseInteger(fields[4], halfmoveClock) || !parseInteger(fields[5], fullmoveNumber) || fullmoveNumber < 1) {
        error = "FEN move counters are invalid";
        return false;
    }

    return true;
}

bool parsePosition(const std::string& fen, positionState& pos, std::string& error) {
    if (!validateFen(fen, error)) {
        return false;
    }

    try {
        pos = parseFen(fen);
        return true;
    } catch (...) {
        error = "FEN could not be parsed";
        return false;
    }
}

std::string joinArguments(int argc, char* argv[], int startIndex) {
    std::string value;

    for (int index = startIndex; index < argc; ++index) {
        if (!value.empty()) {
            value += ' ';
        }

        value += argv[index];
    }

    return value;
}

bool parseDepth(const std::string& text, int& depth) {
    if (!parseInteger(text, depth)) {
        return false;
    }

    return depth >= 0;
}

std::string countDifference(std::uint64_t actual, std::uint64_t expected) {
    if (actual >= expected) {
        return "+" + std::to_string(actual - expected);
    }

    return "-" + std::to_string(expected - actual);
}

void printUsage(std::ostream& output) {
    output << "Perft usage:\n";
    output << "  chessbot --perft-suite\n";
    output << "  chessbot --perft <depth> [FEN]\n";
    output << "  chessbot --divide <depth> [FEN]\n";
    output << "If FEN is omitted, the standard starting position is used.\n";
}
} // namespace

std::uint64_t perft(const positionState& pos, int depth) {
    if (depth < 0) {
        return 0;
    }

    if (depth == 0) {
        return 1;
    }

    std::vector<moveType> moves = pos.legalMoves();

    if (depth == 1) {
        return static_cast<std::uint64_t>(moves.size());
    }

    std::uint64_t nodes = 0;

    for (const auto& moveData : moves) {
        nodes += perft(pos.makeMove(moveData), depth - 1);
    }

    return nodes;
}

std::vector<perftDivideEntry> perftDivide(const positionState& pos, int depth) {
    std::vector<perftDivideEntry> results;

    if (depth < 1) {
        return results;
    }

    std::vector<moveType> moves = pos.legalMoves();
    results.reserve(moves.size());

    for (const auto& moveData : moves) {
        results.push_back({moveData.uci(), perft(pos.makeMove(moveData), depth - 1)});
    }

    return results;
}

std::vector<perftTestCase> perftTestCases() {
    return {
        {"Starting position", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", {20, 400, 8902, 197281, 4865609}},
        {"Kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", {48, 2039, 97862, 4085603}},
        {"Position 3: discovered checks and en passant", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", {14, 191, 2812, 43238}},
        {"Position 4: promotions and discovered checks", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", {6, 264, 9467, 422333}},
        {"Position 5: promotion and tactical legality", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", {44, 1486, 62379}},
        {"Position 6: pins and king safety", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", {46, 2079, 89890}}};
}

std::string defaultPerftFen() {
    return startFen;
}

bool runPerftSuite(std::ostream& output) {
    bool allPassed = true;
    int passed = 0;
    int failed = 0;

    for (const auto& testCase : perftTestCases()) {
        positionState pos;
        std::string error;

        if (!parsePosition(testCase.fen, pos, error)) {
            output << "[FAIL] " << testCase.name << " could not load FEN: " << error << "\n";
            output << "       FEN: " << testCase.fen << "\n";
            allPassed = false;
            failed += static_cast<int>(testCase.expected.size());
            continue;
        }

        for (std::size_t index = 0; index < testCase.expected.size(); ++index) {
            int depth = static_cast<int>(index) + 1;
            std::uint64_t expected = testCase.expected[index];
            std::uint64_t actual = perft(pos, depth);
            std::string difference = countDifference(actual, expected);

            if (actual == expected) {
                output << "[PASS] " << testCase.name << " depth " << depth << " nodes " << actual << "\n";
                passed++;
            } else {
                output << "[FAIL] " << testCase.name << "\n";
                output << "       FEN: " << testCase.fen << "\n";
                output << "       depth: " << depth << " expected: " << expected << " actual: " << actual << " difference: " << difference << "\n";
                allPassed = false;
                failed++;
            }
        }
    }

    output << "Perft suite: " << (allPassed ? "PASS" : "FAIL") << " (" << passed << " passed, " << failed << " failed)\n";
    return allPassed;
}

int runPerftCli(int argc, char* argv[]) {
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        printUsage(std::cout);
        return argc < 2 ? 1 : 0;
    }

    std::string command = argv[1];

    if (command == "--perft-suite" || command == "--perft-tests") {
        return runPerftSuite(std::cout) ? 0 : 1;
    }

    if (command != "--perft" && command != "--divide" && command != "--perft-divide") {
        std::cerr << "Unknown Perft command: " << command << "\n";
        printUsage(std::cerr);
        return 1;
    }

    if (argc < 3) {
        std::cerr << "A non-negative search depth is required.\n";
        printUsage(std::cerr);
        return 1;
    }

    int depth = 0;

    if (!parseDepth(argv[2], depth)) {
        std::cerr << "Invalid Perft depth: " << argv[2] << "\n";
        return 1;
    }

    int fenStart = 3;

    if (fenStart < argc && std::string(argv[fenStart]) == "--fen") {
        fenStart++;
    }

    std::string fen = fenStart < argc ? joinArguments(argc, argv, fenStart) : defaultPerftFen();
    positionState pos;
    std::string error;

    if (!parsePosition(fen, pos, error)) {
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

    std::vector<perftDivideEntry> results = perftDivide(pos, depth);
    std::uint64_t total = 0;
    std::cout << "FEN: " << fen << "\n";
    std::cout << "Depth: " << depth << "\n";

    for (const auto& result : results) {
        std::cout << result.moveData << ": " << result.nodes << "\n";
        total += result.nodes;
    }

    std::cout << "Total: " << total << "\n";
    return 0;
}
