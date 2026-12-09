// Ruleset options.
#pragma once

#include <cstdint>

namespace gorules {

// How the final score is counted.
enum class Scoring : std::uint8_t {
    Area,       // stones + territory (Chinese, AGA, Tromp-Taylor)
    Territory,  // territory + prisoners (Japanese, Korean)
};

// Which repeated positions are forbidden, on top of the basic ko rule.
enum class Superko : std::uint8_t {
    None,         // only the immediate single-stone ko recapture is forbidden
    Positional,   // no whole-board position may repeat
    Situational,  // no position may repeat with the same player to move
};

struct Rules {
    Scoring scoring       = Scoring::Area;
    Superko superko       = Superko::Positional;
    bool    allow_suicide = false;  // multi-stone suicide (New Zealand / Tromp-Taylor)
    float   komi          = 7.5f;

    [[nodiscard]] static constexpr Rules chinese() noexcept { return {Scoring::Area, Superko::Positional, false, 7.5f}; }
    [[nodiscard]] static constexpr Rules japanese() noexcept { return {Scoring::Territory, Superko::None, false, 6.5f}; }
    [[nodiscard]] static constexpr Rules tromp_taylor() noexcept { return {Scoring::Area, Superko::Positional, true, 7.5f}; }

    friend constexpr bool operator==(const Rules&, const Rules&) = default;
};

}  // namespace gorules
