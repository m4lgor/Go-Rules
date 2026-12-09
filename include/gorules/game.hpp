// A game: a board plus rules, turn, history, captures and end of game.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_set>
#include <vector>

#include "gorules/board.hpp"
#include "gorules/rules.hpp"
#include "gorules/types.hpp"

namespace gorules {

struct MoveResult {
    Illegal            illegal = Illegal::None;
    // Stones removed by this move: the opponent's captured stones, or the
    // mover's own chain after an allowed suicide. Empty for pass / resign.
    std::vector<Point> captured;

    [[nodiscard]] explicit operator bool() const noexcept { return illegal == Illegal::None; }
};

enum class EndReason : std::uint8_t { None, TwoPasses, Resignation };

class Game {
public:
    explicit Game(int size = 19, Rules rules = {});

    // Start from a set-up position (handicap stones, SGF AB/AW, problems).
    Game(Board setup, Color to_play, Rules rules = {});

    [[nodiscard]] const Board& board() const noexcept;
    [[nodiscard]] const Rules& rules() const noexcept;
    [[nodiscard]] Color        to_play() const noexcept;

    // Would this move be accepted? No side effects. Uses the same code path as
    // play(), so a UI preview can never disagree with the real move.
    [[nodiscard]] Illegal check(const Move& move) const;

    // Applies the move if legal. On refusal nothing changes and
    // result.illegal says why.
    MoveResult play(const Move& move);

    // Takes back the last move (including a pass or a resignation).
    // Returns false if there is nothing to undo.
    bool undo();

    // Back to the starting position (empty board, or the set-up position).
    void reset();

    // Stones captured BY this colour so far (prisoners it holds).
    [[nodiscard]] int captures_by(Color c) const noexcept;

    [[nodiscard]] int       consecutive_passes() const noexcept;
    [[nodiscard]] bool      is_over() const noexcept;
    [[nodiscard]] EndReason end_reason() const noexcept;

    // After a resignation: the player who did not resign. Otherwise Empty.
    [[nodiscard]] Color winner_by_resignation() const noexcept;

    // The point the side to move may not play because of simple ko, if any.
    [[nodiscard]] std::optional<Point> ko_point() const noexcept;

    // Moves since the start position, in order.
    [[nodiscard]] const std::vector<Move>& history() const noexcept;

    // The position the game started from (empty, or set up) and who moved first.
    [[nodiscard]] const Board& start_board() const noexcept;
    [[nodiscard]] Color        start_to_play() const noexcept;

private:
    // Everything undo() has to restore. Implementation detail: change freely.
    struct State {
        Board                board;
        Color                to_play = Color::Black;
        int                  black_captures = 0;
        int                  white_captures = 0;
        int                  consecutive_passes = 0;
        EndReason            end = EndReason::None;
        Color                resigned = Color::Empty;
        std::optional<Point> ko;
    };

    // The single rules code path behind check() and play(): fills `next` and
    // `captured` when the move is legal.
    Illegal apply(const Move& move, State& next, std::vector<Point>& captured) const;

    // Key used for superko: board hash, plus side to move for situational superko.
    std::uint64_t position_key(const State& s) const noexcept;
    bool          repeats(const State& s) const;

    Rules                                  rules_;
    State                                  start_;
    std::vector<State>                     states_;   // states_.back() is the current state
    std::vector<Move>                      history_;  // history_.size() == states_.size() - 1
    std::unordered_multiset<std::uint64_t> seen_;     // position_key of every state, for superko
};

}  // namespace gorules
