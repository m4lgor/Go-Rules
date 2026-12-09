#include "check.hpp"
#include "helpers.hpp"

using namespace test;

namespace {
Board split_board() {
    return board_from({
        ".XO..",
        ".XO..",
        ".XO..",
        ".XO..",
        ".XO..",
    });
}
}  // namespace

TEST_CASE("scoring: area") {
    Rules r = Rules::chinese();
    Game g(split_board(), Color::Black, r);
    Score s = score(g, DeadStones(g.board()));
    CHECK(s.black_stones == 5);
    CHECK(s.white_stones == 5);
    CHECK(s.black_territory == 5);
    CHECK(s.white_territory == 10);
    CHECK(s.black == 10.f);
    CHECK(s.white == 15.f + 7.5f);
    CHECK(s.winner() == Color::White);
    CHECK(s.margin() == 12.5f);
    CHECK(s.owner[0] == Color::Black);
    CHECK(s.owner[4] == Color::White);
}

TEST_CASE("scoring: territory with prisoners and a dead stone") {
    Board b = split_board();
    b.set(P(4, 2), Color::Black);  // a hopeless invader
    Game g(b, Color::Black, Rules::japanese());
    DeadStones dead(g.board());
    dead.toggle(P(4, 2));
    CHECK(dead.is_dead(P(4, 2)));
    CHECK(dead.dead().size() == 1);
    Score s = score(g, dead);
    CHECK(s.white_territory == 10);
    CHECK(s.white_prisoners == 1);
    CHECK(s.black == 5.f);
    CHECK(s.white == 11.f + 6.5f);
    CHECK(s.owner[2 * 5 + 4] == Color::White);

    dead.toggle(P(4, 2));
    CHECK(!dead.is_dead(P(4, 2)));
    s = score(g, dead);
    CHECK(s.white_territory == 0);  // the live invader spoils the region
}

TEST_CASE("scoring: marking toggles whole chains") {
    Board b(9);
    b.set(P(3, 3), Color::White);
    b.set(P(3, 4), Color::White);
    DeadStones dead(b);
    dead.toggle(P(3, 3));
    CHECK(dead.is_dead(P(3, 4)));
    dead.toggle(P(0, 0));  // empty: no effect
    CHECK(dead.dead().size() == 2);
    dead.clear();
    CHECK(dead.dead().empty());
}

TEST_CASE("scoring: empty board is all dame") {
    Game g(9);
    Score s = score(g, DeadStones(g.board()));
    CHECK(s.black_territory == 0);
    CHECK(s.white_territory == 0);
    CHECK(s.black == 0.f);
    CHECK(s.white == 7.5f);
}

TEST_CASE("scoring: prisoners from captures count under territory rules") {
    Game g(board_from({
        "O....",
        "X....",
        ".....",
        ".....",
        ".....",
    }), Color::Black, Rules::japanese());
    CHECK(B(g, 1, 0));
    Score s = score(g, DeadStones(g.board()));
    CHECK(s.black_prisoners == 1);
    CHECK(s.black == static_cast<float>(s.black_territory + 1));
}
