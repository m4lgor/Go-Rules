#include "gorules/board.hpp"

#include <array>
#include <stdexcept>
#include <string>

namespace gorules {

namespace {

constexpr int kMaxPoints = kMaxBoardSize * kMaxBoardSize;

constexpr std::uint64_t splitmix64(std::uint64_t& state) {
    std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

// zobrist[color - 1][index]; fixed seed so hashes are stable across runs.
constexpr auto kZobrist = [] {
    std::array<std::array<std::uint64_t, kMaxPoints>, 2> table{};
    std::uint64_t state = 0x476F52756C6573ull;  // "GoRules"
    for (auto& row : table)
        for (auto& v : row) v = splitmix64(state);
    return table;
}();

std::uint64_t zobrist(Color c, std::size_t index) {
    return kZobrist[static_cast<std::size_t>(c) - 1][index];
}

Point pt(int x, int y) { return {static_cast<std::int8_t>(x), static_cast<std::int8_t>(y)}; }

}  // namespace

Board::Board(int size) : size_(size) {
    if (size < kMinBoardSize || size > kMaxBoardSize)
        throw std::invalid_argument("gorules::Board: unsupported size " + std::to_string(size));
    cells_.assign(static_cast<std::size_t>(size) * static_cast<std::size_t>(size), Color::Empty);
}

Color Board::at(Point p) const { return cells_[index(p)]; }

void Board::set(Point p, Color c) {
    const std::size_t i = index(p);
    const Color old = cells_[i];
    if (old == c) return;
    if (old != Color::Empty) hash_ ^= zobrist(old, i);
    if (c != Color::Empty) hash_ ^= zobrist(c, i);
    cells_[i] = c;
}

void Board::clear() {
    cells_.assign(cells_.size(), Color::Empty);
    hash_ = 0;
}

std::vector<Point> Board::neighbors(Point p) const {
    std::vector<Point> out;
    out.reserve(4);
    if (p.x > 0) out.push_back(pt(p.x - 1, p.y));
    if (p.x + 1 < size_) out.push_back(pt(p.x + 1, p.y));
    if (p.y > 0) out.push_back(pt(p.x, p.y - 1));
    if (p.y + 1 < size_) out.push_back(pt(p.x, p.y + 1));
    return out;
}

std::vector<Point> Board::group(Point p) const {
    std::vector<Point> stones;
    const Color c = at(p);
    if (c == Color::Empty) return stones;
    std::vector<bool> seen(cells_.size(), false);
    seen[index(p)] = true;
    stones.push_back(p);
    for (std::size_t i = 0; i < stones.size(); ++i) {
        for (Point n : neighbors(stones[i])) {
            const std::size_t ni = index(n);
            if (!seen[ni] && cells_[ni] == c) {
                seen[ni] = true;
                stones.push_back(n);
            }
        }
    }
    return stones;
}

int Board::liberties(Point p) const {
    if (at(p) == Color::Empty) return 0;
    std::vector<bool> counted(cells_.size(), false);
    int libs = 0;
    for (Point s : group(p)) {
        for (Point n : neighbors(s)) {
            const std::size_t ni = index(n);
            if (cells_[ni] == Color::Empty && !counted[ni]) {
                counted[ni] = true;
                ++libs;
            }
        }
    }
    return libs;
}

std::size_t Board::stone_count(Color c) const noexcept {
    std::size_t n = 0;
    for (Color cell : cells_) n += (cell == c);
    return n;
}

}  // namespace gorules
