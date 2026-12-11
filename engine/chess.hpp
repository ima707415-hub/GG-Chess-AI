#pragma once
#include <string>
#include <vector>

namespace gg {
struct Move {
    int from = -1;
    int to = -1;
    char promotion = 0;
    bool operator==(const Move&) const = default;
};
struct Position {
    char board[128]{};
    bool whiteToMove = true;
    int castling = 15; // KQkq
    int epSquare = -1;
    int halfmove = 0;
    int fullmove = 1;

    Position();
    bool loadFEN(const std::string& fen);
    std::string toFEN() const;
    bool inCheck(bool white) const;
    bool isAttacked(int square, bool byWhite) const;
    std::vector<Move> legalMoves();
    bool makeMove(const Move& move);
};
int squareFromString(const std::string& s);
std::string squareToString(int square);
std::string moveToUci(const Move& move);
bool parseUciMove(Position& pos, const std::string& text, Move& out);
long long perft(Position& pos, int depth);
}
