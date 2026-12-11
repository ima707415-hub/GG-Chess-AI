#include "chess.hpp"
#include "search.hpp"

#include <algorithm>
#include <string>

#include <emscripten/bind.h>

namespace {
std::string bestMoveForFen(const std::string& fen, int depth) {
    gg::Position position;
    if (!position.loadFEN(fen)) return "";

    const auto legal = position.legalMoves();
    if (legal.empty()) return "";

    depth = std::clamp(depth, 1, 8);
    const auto result = gg::search(position, depth);
    return gg::moveToUci(result.bestMove);
}
}

EMSCRIPTEN_BINDINGS(gg_chess_ai) {
    emscripten::function("bestMove", &bestMoveForFen);
}
