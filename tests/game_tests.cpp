#include "check.hpp"
#include "helpers.hpp"

using namespace test;

TEST_CASE("game: turn order and basic errors") {
    Game g(9);
    CHECK(g.to_play() == Color::Black);
    CHECK(g.check(Move::play(Color::White, P(0, 0))) == Illegal::WrongTurn);
    CHECK(g.check(Move::play(Color::Empty, P(0, 0))) == Illegal::NoColor);
    CHECK(g.check(Move::play(Color::Black, P(9, 0))) == Illegal::OffBoard);
    CHECK(g.check(Move::play(Color::Black, P(-1, 0))) == Illegal::OffBoard);
    CHECK(B(g, 4, 4));
    CHECK(g.to_play() == Color::White);
    CHECK(g.check(Move::play(Color::White, P(4, 4))) == Illegal::Occupied);
    MoveResult r = W(g, 4, 4);
    CHECK(!r);
    CHECK(r.illegal == Illegal::Occupied);
    CHECK(g.history().size() == 1);  // refused moves change nothing
}

TEST_CASE("game: corner capture") {
    Game g(board_from({
        "O....",
        "X....",
        ".....",
        ".....",
        ".....",
    }), Color::Black);
    MoveResult r = B(g, 1, 0);
    CHECK(r);
    CHECK(r.captured.size() == 1);
    CHECK(r.captured.front() == P(0, 0));
    CHECK(g.board().at(P(0, 0)) == Color::Empty);
    CHECK(g.captures_by(Color::Black) == 1);
    CHECK(g.captures_by(Color::White) == 0);
}

TEST_CASE("game: one move captures several groups") {
    Game g(board_from({
        "XOX..",
        "O.OX.",
        "XOX..",
        ".X...",
        ".....",
    }), Color::Black);
    MoveResult r = B(g, 1, 1);
    CHECK(r);
    CHECK(r.captured.size() == 4);
    CHECK(g.captures_by(Color::Black) == 4);
    CHECK(g.board().stone_count(Color::White) == 0);
}

TEST_CASE("game: capturing a large group") {
    Game g(board_from({
        "OOOX.",
        "OOOX.",
        "XXX..",
        ".....",
        ".....",
    }), Color::Black);
    MoveResult r = B(g, 4, 4);  // not a capture
    CHECK(r.captured.empty());
    Game h(board_from({
        "OOOX.",
        "OOO..",
        "XXX..",
        ".....",
        ".....",
    }), Color::Black);
    r = B(h, 3, 1);
    CHECK(r.captured.size() == 6);
}

TEST_CASE("game: suicide is refused") {
    Game g(board_from({
        ".O...",
        "O....",
        ".....",
        ".....",
        ".....",
    }), Color::Black);
    CHECK(g.check(Move::play(Color::Black, P(0, 0))) == Illegal::Suicide);
    CHECK(B(g, 0, 0).illegal == Illegal::Suicide);
    CHECK(g.board().at(P(0, 0)) == Color::Empty);
}

TEST_CASE("game: a move with no liberties that captures is not suicide") {
    Game g(board_from({
        "XO...",
        ".XO..",
        "XO...",
        ".....",
        ".....",
    }), Color::White);
    // White at (0,1) has no liberties of its own but captures (0,0) and (1,1).
    MoveResult r = W(g, 0, 1);
    CHECK(r);
    CHECK(r.captured.size() == 2);
}

TEST_CASE("game: multi-stone suicide when the rules allow it") {
    auto setup = board_from({
        "X.O..",
        "OO...",
        ".....",
        ".....",
        ".....",
    });
    Game strict(setup, Color::Black);
    CHECK(strict.check(Move::play(Color::Black, P(1, 0))) == Illegal::Suicide);

    Game tt(setup, Color::Black, Rules::tromp_taylor());
    MoveResult r = B(tt, 1, 0);
    CHECK(r);
    CHECK(r.captured.size() == 2);
    CHECK(tt.board().stone_count(Color::Black) == 0);
    CHECK(tt.captures_by(Color::White) == 2);
    CHECK(tt.captures_by(Color::Black) == 0);
}

TEST_CASE("game: single-stone suicide repeats the position: superko decides") {
    auto setup = board_from({
        ".O...",
        "O....",
        ".....",
        ".....",
        ".....",
    });
    Rules r = Rules::tromp_taylor();
    r.superko = Superko::None;
    Game none(setup, Color::Black, r);
    CHECK(none.check(Move::play(Color::Black, P(0, 0))) == Illegal::None);

    r.superko = Superko::Positional;
    Game positional(setup, Color::Black, r);
    CHECK(positional.check(Move::play(Color::Black, P(0, 0))) == Illegal::Superko);

    // Same stones but White to move: never seen with White to move before.
    r.superko = Superko::Situational;
    Game situational(setup, Color::Black, r);
    CHECK(situational.check(Move::play(Color::Black, P(0, 0))) == Illegal::None);
}

namespace {
Board ko_board() {
    return board_from({
        ".XO..",
        "XO.O.",
        ".XO..",
        ".....",
        ".....",
    });
}
}  // namespace

TEST_CASE("game: simple ko") {
    for (Superko sk : {Superko::None, Superko::Positional, Superko::Situational}) {
        Rules rules;
        rules.superko = sk;
        Game g(ko_board(), Color::Black, rules);
        MoveResult r = B(g, 2, 1);
        CHECK(r);
        CHECK(r.captured.size() == 1);
        CHECK(g.ko_point().has_value());
        CHECK(*g.ko_point() == P(1, 1));
        CHECK(g.check(Move::play(Color::White, P(1, 1))) == Illegal::Ko);
        CHECK(W(g, 4, 4));  // ko threat
        CHECK(!g.ko_point());
        CHECK(B(g, 4, 3));  // answer
        r = W(g, 1, 1);     // retake is legal now
        CHECK(r);
        CHECK(r.captured.size() == 1);
        CHECK(r.captured.front() == P(2, 1));
    }
}

TEST_CASE("game: capturing several stones leaves no ko") {
    Game g(board_from({
        "XOO.X",
        "X.OX.",
        "XOOX.",
        "XXXX.",
        ".....",
    }), Color::Black);
    // White group (1,0)(2,0)(2,1)(2,2)(1,2): liberties (1,1) and (3,0).
    CHECK(g.board().liberties(P(1, 0)) == 2);
    CHECK(B(g, 3, 0));
    MoveResult r = W(g, 4, 4);
    CHECK(r);
    r = B(g, 1, 1);
    CHECK(r.captured.size() == 5);
    CHECK(!g.ko_point());
}

TEST_CASE("game: passes end the game, and undo walks back") {
    Game g(9);
    CHECK(B(g, 2, 2));
    CHECK(g.play(Move::pass(Color::White)));
    CHECK(g.consecutive_passes() == 1);
    CHECK(!g.is_over());
    CHECK(W(g, 6, 6).illegal == Illegal::WrongTurn);
    CHECK(B(g, 3, 3));
    CHECK(g.consecutive_passes() == 0);
    CHECK(g.play(Move::pass(Color::White)));
    CHECK(g.play(Move::pass(Color::Black)));
    CHECK(g.is_over());
    CHECK(g.end_reason() == EndReason::TwoPasses);
    CHECK(g.check(Move::play(Color::White, P(5, 5))) == Illegal::GameOver);
    CHECK(g.undo());
    CHECK(!g.is_over());
    CHECK(g.to_play() == Color::Black);
    CHECK(g.history().size() == 4);
}

TEST_CASE("game: resignation") {
    Game g(9);
    CHECK(B(g, 2, 2));
    CHECK(g.play(Move::resign(Color::White)));
    CHECK(g.is_over());
    CHECK(g.end_reason() == EndReason::Resignation);
    CHECK(g.winner_by_resignation() == Color::Black);
    CHECK(g.undo());
    CHECK(g.winner_by_resignation() == Color::Empty);
}

TEST_CASE("game: undo restores captures, ko and superko history") {
    Game g(ko_board(), Color::Black);
    CHECK(B(g, 2, 1));
    CHECK(g.captures_by(Color::Black) == 1);
    CHECK(g.undo());
    CHECK(g.captures_by(Color::Black) == 0);
    CHECK(g.board() == ko_board());
    CHECK(!g.ko_point());
    CHECK(!g.undo());
    CHECK(B(g, 2, 1));  // still legal after undo: the undone position left the superko set
    g.reset();
    CHECK(g.history().empty());
    CHECK(g.board() == ko_board());
}

TEST_CASE("game: start position and first player") {
    Board setup(9);
    setup.set(P(2, 2), Color::Black);
    setup.set(P(6, 6), Color::Black);
    Game g(setup, Color::White, Rules::japanese());
    CHECK(g.to_play() == Color::White);
    CHECK(g.start_to_play() == Color::White);
    CHECK(g.start_board() == setup);
    CHECK(W(g, 4, 4));
    CHECK(g.start_board() == setup);
}
