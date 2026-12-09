#include "gorules/scoring.hpp"

#include "gorules/game.hpp"

namespace gorules {

namespace {

Point pt(int x, int y) { return {static_cast<std::int8_t>(x), static_cast<std::int8_t>(y)}; }

std::size_t idx(const Board& b, Point p) {
    return static_cast<std::size_t>(p.y) * static_cast<std::size_t>(b.size()) + static_cast<std::size_t>(p.x);
}

}  // namespace

DeadStones::DeadStones(const Board& board)
    : board_(board), dead_(static_cast<std::size_t>(board.size()) * static_cast<std::size_t>(board.size()), false) {}

void DeadStones::set_dead(Point p, bool dead) {
    if (!board_.contains(p)) return;
    for (Point s : board_.group(p)) dead_[idx(board_, s)] = dead;
}

void DeadStones::toggle(Point p) {
    if (!board_.contains(p) || board_.at(p) == Color::Empty) return;
    set_dead(p, !dead_[idx(board_, p)]);
}

void DeadStones::clear() { dead_.assign(dead_.size(), false); }

bool DeadStones::is_dead(Point p) const { return board_.contains(p) && dead_[idx(board_, p)]; }

std::vector<Point> DeadStones::dead() const {
    std::vector<Point> out;
    for (int y = 0; y < board_.size(); ++y)
        for (int x = 0; x < board_.size(); ++x)
            if (dead_[idx(board_, pt(x, y))]) out.push_back(pt(x, y));
    return out;
}

Score score(const Game& game, const DeadStones& dead) {
    Board       b = game.board();
    const int   n = b.size();
    Score       s;
    s.black_prisoners = game.captures_by(Color::Black);
    s.white_prisoners = game.captures_by(Color::White);

    // Lift dead stones; they become prisoners of the other side.
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            const Point p = pt(x, y);
            if (b.at(p) == Color::Empty || !dead.is_dead(p)) continue;
            (b.at(p) == Color::Black ? s.white_prisoners : s.black_prisoners) += 1;
            b.set(p, Color::Empty);
        }
    }

    s.owner.assign(static_cast<std::size_t>(n) * static_cast<std::size_t>(n), Color::Empty);
    std::vector<bool> visited(s.owner.size(), false);

    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            const Point p = pt(x, y);
            const Color c = b.at(p);
            if (c != Color::Empty) {
                s.owner[idx(b, p)] = c;
                (c == Color::Black ? s.black_stones : s.white_stones) += 1;
                continue;
            }
            if (visited[idx(b, p)]) continue;

            // Flood-fill the empty region and see which colours border it.
            std::vector<Point> region{p};
            visited[idx(b, p)] = true;
            bool touches_black = false, touches_white = false;
            for (std::size_t i = 0; i < region.size(); ++i) {
                for (Point q : b.neighbors(region[i])) {
                    const Color qc = b.at(q);
                    if (qc == Color::Black) touches_black = true;
                    else if (qc == Color::White) touches_white = true;
                    else if (!visited[idx(b, q)]) {
                        visited[idx(b, q)] = true;
                        region.push_back(q);
                    }
                }
            }
            Color owner = Color::Empty;
            if (touches_black && !touches_white) owner = Color::Black;
            if (touches_white && !touches_black) owner = Color::White;
            if (owner == Color::Empty) continue;
            for (Point q : region) s.owner[idx(b, q)] = owner;
            (owner == Color::Black ? s.black_territory : s.white_territory) += static_cast<int>(region.size());
        }
    }

    if (game.rules().scoring == Scoring::Area) {
        s.black = static_cast<float>(s.black_stones + s.black_territory);
        s.white = static_cast<float>(s.white_stones + s.white_territory);
    } else {
        s.black = static_cast<float>(s.black_territory + s.black_prisoners);
        s.white = static_cast<float>(s.white_territory + s.white_prisoners);
    }
    s.white += game.rules().komi;
    return s;
}

}  // namespace gorules
