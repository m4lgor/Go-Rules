// A position: stones on a grid, with no history and no notion of turn.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "gorules/types.hpp"

namespace gorules {

class Board {
public:
    // size in [kMinBoardSize, kMaxBoardSize]; usually 9, 13 or 19.
    explicit Board(int size = 19);

    [[nodiscard]] int  size() const noexcept { return size_; }
    [[nodiscard]] bool contains(Point p) const noexcept {
        return p.x >= 0 && p.y >= 0 && p.x < size_ && p.y < size_;
    }

    // Color::Empty for an empty point. Precondition: contains(p).
    [[nodiscard]] Color at(Point p) const;

    // Raw edit with no rules applied (setup stones, SGF AB/AW/AE, editors).
    // Keeps hash() up to date. Precondition: contains(p).
    void set(Point p, Color c);

    // Removes every stone.
    void clear();

    // The 2 to 4 on-board orthogonal neighbours of p.
    [[nodiscard]] std::vector<Point> neighbors(Point p) const;

    // Every stone of the chain containing p. Empty if p is empty.
    [[nodiscard]] std::vector<Point> group(Point p) const;

    // Number of distinct empty points adjacent to the chain at p. 0 if p is empty.
    [[nodiscard]] int liberties(Point p) const;

    [[nodiscard]] std::size_t stone_count(Color c) const noexcept;

    // Zobrist hash of the stones (not of the side to move). Used for superko.
    [[nodiscard]] std::uint64_t hash() const noexcept { return hash_; }

    friend bool operator==(const Board& a, const Board& b) noexcept {
        return a.size_ == b.size_ && a.cells_ == b.cells_;
    }

private:
    [[nodiscard]] std::size_t index(Point p) const noexcept {
        return static_cast<std::size_t>(p.y) * static_cast<std::size_t>(size_) + static_cast<std::size_t>(p.x);
    }

    int                size_;
    std::vector<Color> cells_;  // size_ * size_, row-major
    std::uint64_t      hash_ = 0;
};

}  // namespace gorules
