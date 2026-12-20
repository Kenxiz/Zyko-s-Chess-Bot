#pragma once
#include "core.h"
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

struct perftDivideEntry {
    std::string moveData;
    std::uint64_t nodes;
};

struct perftTestCase {
    std::string name;
    std::string fen;
    std::vector<std::uint64_t> expected;
};

std::uint64_t perft(const positionState& pos, int depth);
std::vector<perftDivideEntry> perftDivide(const positionState& pos, int depth);
std::vector<perftTestCase> perftTestCases();
std::string defaultPerftFen();
bool runPerftSuite(std::ostream& output);
int runPerftCli(int argc, char* argv[]);
