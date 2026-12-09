// Reading and writing games as SGF (FF[4], GM[1]).
// First version: main line only; variations are skipped on read.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "gorules/game.hpp"

namespace gorules {

// Game information properties (PB, PW, DT, EV, RE, GC).
struct SgfInfo {
    std::string black_name;
    std::string white_name;
    std::string date;     // YYYY-MM-DD
    std::string event;
    std::string result;   // e.g. "B+R", "W+3.5"; filled from the game when empty
    std::string comment;
};

struct SgfGame {
    Game    game;
    SgfInfo info;
};

struct SgfError {
    std::size_t offset = 0;  // byte offset in the input
    std::string message;
};

// Size (SZ), komi (KM), rules (RU), setup stones (AB/AW), moves (B/W, pass as
// B[] / W[]) and resignation (in RE).
[[nodiscard]] std::string to_sgf(const Game& game, const SgfInfo& info = {});

// Returns nullopt on malformed input or an illegal move, and fills *error if given.
[[nodiscard]] std::optional<SgfGame> from_sgf(std::string_view text, SgfError* error = nullptr);

}  // namespace gorules
