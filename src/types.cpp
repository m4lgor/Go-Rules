#include "gorules/types.hpp"

namespace gorules {

const char* to_string(Illegal reason) noexcept {
    switch (reason) {
        case Illegal::None:      return "legal";
        case Illegal::OffBoard:  return "off the board";
        case Illegal::Occupied:  return "point occupied";
        case Illegal::Suicide:   return "suicide";
        case Illegal::Ko:        return "ko";
        case Illegal::Superko:   return "superko (repeats an earlier position)";
        case Illegal::WrongTurn: return "not this player's turn";
        case Illegal::GameOver:  return "game is over";
        case Illegal::NoColor:   return "move has no colour";
    }
    return "unknown";
}

}  // namespace gorules
