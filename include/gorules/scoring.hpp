// End of game: marking dead stones and counting.
#pragma once

#include <vector>

#include "gorules/board.hpp"
#include "gorules/types.hpp"

namespace gorules {

class Game;

// The dead-stone marking phase after two passes. Both players see the same
// marks; the UI toggles groups until they agree.
class DeadStones {
public:
    explicit DeadStones(const Board& board);

    // Marks or unmarks the whole chain at p. No effect on an empty point.
    void toggle(Point p);
    void set_dead(Point p, bool dead);  // whole chain
    void clear();

    [[nodiscard]] bool               is_dead(Point p) const;
    [[nodiscard]] std::vector<Point> dead() const;

private:
    Board             board_;
    std::vector<bool> dead_;  // board.size()^2, row-major
};

struct Score {
    // Final totals, komi included (komi goes to White).
    float black = 0.f;
    float white = 0.f;

    // Breakdown, always filled. Area scoring adds stones + territory; territory
    // scoring adds territory + prisoners (captures plus the opponent's dead stones).
    // Seki gets no special treatment: empty points touching both colours are dame.
    int black_territory = 0;
    int white_territory = 0;
    int black_stones    = 0;
    int white_stones    = 0;
    int black_prisoners = 0;
    int white_prisoners = 0;

    // Who owns each point once dead stones are removed: Black, White or Empty
    // (dame / seki). Row-major, board.size()^2. Lets the UI shade territory.
    std::vector<Color> owner;

    [[nodiscard]] Color winner() const noexcept {
        return black > white ? Color::Black : white > black ? Color::White : Color::Empty;
    }
    [[nodiscard]] float margin() const noexcept { return black > white ? black - white : white - black; }
};

// Counts the current position of the game with the given dead stones, using
// game.rules().scoring and game.rules().komi.
[[nodiscard]] Score score(const Game& game, const DeadStones& dead);

}  // namespace gorules
