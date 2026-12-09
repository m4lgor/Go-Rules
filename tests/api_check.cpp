// Includes every public header and checks the constexpr parts of the API.
// Rule tests (captures, ko, superko, scoring, SGF) come with the implementation.
#include "gorules/gorules.hpp"

using namespace gorules;

static_assert(opponent(Color::Black) == Color::White);
static_assert(opponent(Color::White) == Color::Black);
static_assert(opponent(Color::Empty) == Color::Empty);

static_assert(Move::play(Color::Black, {3, 3}).is_play());
static_assert(Move::pass(Color::White).is_pass());
static_assert(Move::resign(Color::Black).is_resign());
static_assert(Move::play(Color::Black, {3, 3}) != Move::play(Color::White, {3, 3}));
static_assert(Point{1, 2} < Point{2, 0});

static_assert(Rules{} == Rules::chinese());
static_assert(Rules::japanese().scoring == Scoring::Territory);
static_assert(Rules::tromp_taylor().allow_suicide);

int main() { return 0; }
