// Basic value types shared by the whole library.
#pragma once

#include <compare>
#include <cstdint>

namespace gorules {

// Content of an intersection, and the colour of a player.
enum class Color : std::uint8_t { Empty = 0, Black = 1, White = 2 };

// Black <-> White. Empty stays Empty.
[[nodiscard]] constexpr Color opponent(Color c) noexcept {
    switch (c) {
        case Color::Black: return Color::White;
        case Color::White: return Color::Black;
        default:           return Color::Empty;
    }
}

inline constexpr int kMinBoardSize = 2;
inline constexpr int kMaxBoardSize = 25;  // SGF coordinates go up to 'y'

// An intersection. (0, 0) is the top-left corner as drawn in SGF / most
// diagrams; x grows to the right, y grows downwards.
struct Point {
    std::int8_t x = 0;
    std::int8_t y = 0;

    friend constexpr bool operator==(Point, Point) = default;
    friend constexpr auto operator<=>(Point, Point) = default;
};

// One action of a player.
struct Move {
    enum class Kind : std::uint8_t { Play, Pass, Resign };

    Kind  kind  = Kind::Pass;
    Color color = Color::Black;
    Point point{};  // meaningful only when kind == Play

    [[nodiscard]] static constexpr Move play(Color c, Point p) noexcept { return {Kind::Play, c, p}; }
    [[nodiscard]] static constexpr Move pass(Color c) noexcept { return {Kind::Pass, c, {}}; }
    [[nodiscard]] static constexpr Move resign(Color c) noexcept { return {Kind::Resign, c, {}}; }

    [[nodiscard]] constexpr bool is_play() const noexcept { return kind == Kind::Play; }
    [[nodiscard]] constexpr bool is_pass() const noexcept { return kind == Kind::Pass; }
    [[nodiscard]] constexpr bool is_resign() const noexcept { return kind == Kind::Resign; }

    friend constexpr bool operator==(const Move&, const Move&) = default;
};

// Why a move was refused. None means legal.
enum class Illegal : std::uint8_t {
    None,
    OffBoard,   // point outside the board
    Occupied,   // point already has a stone
    Suicide,    // move would leave its own group without liberties (and suicide is off)
    Ko,         // immediate recapture of a single-stone ko
    Superko,    // repeats an earlier position (per Rules::superko)
    WrongTurn,  // move.color is not the side to play
    GameOver,   // the game has already ended
    NoColor,    // move.color is Color::Empty
};

// Short English description, e.g. "suicide". Never null.
[[nodiscard]] const char* to_string(Illegal reason) noexcept;

}  // namespace gorules
