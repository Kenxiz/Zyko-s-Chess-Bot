#pragma once
#include "core.h"
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

struct PerftDivideEntry {
    std::string move;
    std::uint64_t nodes;
};

struct PerftTestCase {
    std::string name;
    std::string fen;
    std::vector<std::uint64_t> expected;
};

std::uint64_t perft(const Position& pos, int depth);
std::vector<PerftDivideEntry> perft_divide(const Position& pos, int depth);
std::vector<PerftTestCase> perft_test_cases();
std::string default_perft_fen();
bool run_perft_suite(std::ostream& output);
int run_perft_cli(int argc, char* argv[]);
