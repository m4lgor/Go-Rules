#include <stdexcept>

#include "check.hpp"
#include "helpers.hpp"

using namespace test;

TEST_CASE("board: neighbours, groups and liberties") {
    Board b = board_from({
        "XX...",
        "X.O..",
        ".....",
        ".....",
        ".....",
    });
    CHECK(b.neighbors(P(0, 0)).size() == 2);
    CHECK(b.neighbors(P(2, 0)).size() == 3);
    CHECK(b.neighbors(P(2, 2)).size() == 4);
    CHECK(b.group(P(0, 0)).size() == 3);
    CHECK(b.liberties(P(0, 0)) == 3);  // (2,0) (1,1) (0,2)
    CHECK(b.liberties(P(2, 1)) == 4);
    CHECK(b.group(P(4, 4)).empty());
    CHECK(b.liberties(P(4, 4)) == 0);
    CHECK(b.stone_count(Color::Black) == 3);
    CHECK(b.stone_count(Color::White) == 1);
}

TEST_CASE("board: hash follows the stones, not the order") {
    Board a(9), b(9);
    CHECK(a.hash() == 0);
    a.set(P(1, 1), Color::Black);
    a.set(P(2, 2), Color::White);
    b.set(P(2, 2), Color::White);
    b.set(P(1, 1), Color::Black);
    CHECK(a.hash() == b.hash());
    CHECK(a == b);
    a.set(P(1, 1), Color::White);
    CHECK(a.hash() != b.hash());
    a.set(P(1, 1), Color::Empty);
    a.set(P(2, 2), Color::Empty);
    CHECK(a.hash() == 0);
}

TEST_CASE("board: unsupported sizes throw") {
    bool threw = false;
    try {
        Board b(1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(Board(25).size() == 25);
}
