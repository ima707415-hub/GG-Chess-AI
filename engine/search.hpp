#pragma once
#include "chess.hpp"
#include <cstdint>

namespace gg {
struct SearchResult {
    Move bestMove{};
    int score = 0;
    int completedDepth = 0;
    std::uint64_t nodes = 0;
};
SearchResult search(Position& position, int depth);
}
