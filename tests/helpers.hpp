#pragma once

#include <string>
#include <vector>

#include "gorules/gorules.hpp"

namespace test {

using namespace gorules;

inline Point P(int x, int y) { return {static_cast<std::int8_t>(x), static_cast<std::int8_t>(y)}; }

// Rows top to bottom: 'X' black, 'O' white, anything else empty.
inline Board board_from(const std::vector<std::string>& rows) {
    Board b(static_cast<int>(rows.size()));
    for (int y = 0; y < static_cast<int>(rows.size()); ++y)
        for (int x = 0; x < static_cast<int>(rows[y].size()); ++x) {
            if (rows[y][x] == 'X') b.set(P(x, y), Color::Black);
            if (rows[y][x] == 'O') b.set(P(x, y), Color::White);
        }
    return b;
}

inline MoveResult B(Game& g, int x, int y) { return g.play(Move::play(Color::Black, P(x, y))); }
inline MoveResult W(Game& g, int x, int y) { return g.play(Move::play(Color::White, P(x, y))); }

}  // namespace test
