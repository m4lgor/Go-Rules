#include "check.hpp"
#include "helpers.hpp"

using namespace test;

TEST_CASE("sgf: round trip with captures, passes and info") {
    Game g(9, Rules::japanese());
    CHECK(B(g, 0, 1));
    CHECK(W(g, 0, 0));
    CHECK(B(g, 1, 0));  // captures (0,0)
    CHECK(g.play(Move::pass(Color::White)));
    CHECK(B(g, 4, 4));
    SgfInfo info;
    info.black_name = "Hugo";
    info.white_name = "Opp]onent";
    info.comment    = "back\\slash";
    const std::string text = to_sgf(g, info);
    CHECK(text.find("SZ[9]") != std::string::npos);
    CHECK(text.find("KM[6.5]") != std::string::npos);
    CHECK(text.find("RU[Japanese]") != std::string::npos);
    CHECK(text.find(";W[]") != std::string::npos);

    SgfError err;
    auto loaded = from_sgf(text, &err);
    CHECK(loaded.has_value());
    if (!loaded) return;
    CHECK(loaded->game.history() == g.history());
    CHECK(loaded->game.board() == g.board());
    CHECK(loaded->game.captures_by(Color::Black) == 1);
    CHECK(loaded->game.rules() == g.rules());
    CHECK(loaded->info.black_name == "Hugo");
    CHECK(loaded->info.white_name == "Opp]onent");
    CHECK(loaded->info.comment == "back\\slash");
}

TEST_CASE("sgf: setup stones and first player round trip") {
    Board setup(13);
    setup.set(P(3, 3), Color::Black);
    setup.set(P(9, 9), Color::Black);
    Game g(setup, Color::White, Rules::chinese());
    CHECK(W(g, 6, 6));
    auto loaded = from_sgf(to_sgf(g));
    CHECK(loaded.has_value());
    if (!loaded) return;
    CHECK(loaded->game.start_board() == setup);
    CHECK(loaded->game.start_to_play() == Color::White);
    CHECK(loaded->game.board() == g.board());
}

TEST_CASE("sgf: resignation is written to RE and read back") {
    Game g(9);
    CHECK(B(g, 4, 4));
    CHECK(g.play(Move::resign(Color::White)));
    const std::string text = to_sgf(g);
    CHECK(text.find("RE[B+R]") != std::string::npos);
    auto loaded = from_sgf(text);
    CHECK(loaded.has_value());
    if (!loaded) return;
    CHECK(loaded->game.end_reason() == EndReason::Resignation);
    CHECK(loaded->game.winner_by_resignation() == Color::Black);
}

TEST_CASE("sgf: main line of a file with variations, comments and old-style passes") {
    const char* text =
        "(;GM[1]FF[4]SZ[19]KM[6.5]RU[Japanese]PB[Black]AB[dd:ee]"
        " ;W[pp]C[a comment with \\] inside]"
        " (;B[tt];W[dp](;B[pd])(;B[qq]))"
        " (;B[cc]))";
    SgfError err;
    auto     loaded = from_sgf(text, &err);
    CHECK(loaded.has_value());
    if (!loaded) return;
    const Game& g = loaded->game;
    CHECK(g.start_board().stone_count(Color::Black) == 4);  // dd:ee is a 2x2 rectangle
    CHECK(g.start_to_play() == Color::White);               // inferred from the first move
    CHECK(g.history().size() == 4);
    CHECK(g.history()[1].is_pass());                        // B[tt] on 19x19
    CHECK(g.board().at(P(15, 3)) == Color::Black);          // pd from the first variation
    CHECK(g.board().at(P(16, 16)) == Color::Empty);         // qq is in the second variation
    CHECK(g.rules().komi == 6.5f);
    CHECK(g.rules().scoring == Scoring::Territory);
}

TEST_CASE("sgf: errors") {
    SgfError err;
    CHECK(!from_sgf("", &err));
    CHECK(!err.message.empty());
    CHECK(!from_sgf("(;SZ[9];B[aa]", &err));
    CHECK(!from_sgf("(;SZ[9]C[unterminated)", &err));
    CHECK(!from_sgf("(;SZ[9:13])", &err));
    CHECK(!from_sgf("(;SZ[9];B[zz])", &err));
    CHECK(!from_sgf("(;GM[2]SZ[9])", &err));
    // Occupied point: an illegal move is reported with its position.
    CHECK(!from_sgf("(;SZ[9];B[aa];W[aa])", &err));
    CHECK(err.offset == 13);  // the ";W[aa]" node
    CHECK(err.message.find("occupied") != std::string::npos);
}
