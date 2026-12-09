#include "gorules/game.hpp"

#include <utility>

namespace gorules {

namespace {
// Flips the key for "White to move" under situational superko.
constexpr std::uint64_t kWhiteToMoveKey = 0xC3A5C85C97CB3127ull;
}  // namespace

Game::Game(int size, Rules rules) : Game(Board(size), Color::Black, rules) {}

Game::Game(Board setup, Color to_play, Rules rules) : rules_(rules) {
    start_.board   = std::move(setup);
    start_.to_play = to_play == Color::White ? Color::White : Color::Black;
    reset();
}

void Game::reset() {
    states_.assign(1, start_);
    history_.clear();
    seen_.clear();
    seen_.insert(position_key(start_));
}

const Board& Game::board() const noexcept { return states_.back().board; }
const Rules& Game::rules() const noexcept { return rules_; }
Color        Game::to_play() const noexcept { return states_.back().to_play; }

int Game::captures_by(Color c) const noexcept {
    const State& s = states_.back();
    return c == Color::Black ? s.black_captures : c == Color::White ? s.white_captures : 0;
}

int       Game::consecutive_passes() const noexcept { return states_.back().consecutive_passes; }
bool      Game::is_over() const noexcept { return states_.back().end != EndReason::None; }
EndReason Game::end_reason() const noexcept { return states_.back().end; }

Color Game::winner_by_resignation() const noexcept {
    const State& s = states_.back();
    return s.end == EndReason::Resignation ? opponent(s.resigned) : Color::Empty;
}

std::optional<Point>     Game::ko_point() const noexcept { return states_.back().ko; }
const std::vector<Move>& Game::history() const noexcept { return history_; }
const Board&             Game::start_board() const noexcept { return start_.board; }
Color                    Game::start_to_play() const noexcept { return start_.to_play; }

std::uint64_t Game::position_key(const State& s) const noexcept {
    std::uint64_t key = s.board.hash();
    if (rules_.superko == Superko::Situational && s.to_play == Color::White) key ^= kWhiteToMoveKey;
    return key;
}

bool Game::repeats(const State& s) const {
    const std::uint64_t key = position_key(s);
    if (seen_.find(key) == seen_.end()) return false;
    // Hash hit: confirm against the real positions so a collision never refuses a legal move.
    const bool situational = rules_.superko == Superko::Situational;
    for (const State& old : states_) {
        if (situational && old.to_play != s.to_play) continue;
        if (old.board == s.board) return true;
    }
    return false;
}

Illegal Game::apply(const Move& move, State& next, std::vector<Point>& captured) const {
    const State& cur = states_.back();
    if (cur.end != EndReason::None) return Illegal::GameOver;
    if (move.color == Color::Empty) return Illegal::NoColor;
    if (move.color != cur.to_play) return Illegal::WrongTurn;

    next = cur;
    next.ko.reset();

    if (move.is_resign()) {
        next.end      = EndReason::Resignation;
        next.resigned = move.color;
        return Illegal::None;
    }

    next.to_play = opponent(move.color);

    if (move.is_pass()) {
        next.consecutive_passes = cur.consecutive_passes + 1;
        if (next.consecutive_passes >= 2) next.end = EndReason::TwoPasses;
        return Illegal::None;
    }

    const Point p = move.point;
    Board&      b = next.board;
    if (!b.contains(p)) return Illegal::OffBoard;
    if (b.at(p) != Color::Empty) return Illegal::Occupied;
    if (cur.ko && *cur.ko == p) return Illegal::Ko;

    b.set(p, move.color);
    const Color opp = opponent(move.color);
    for (Point n : b.neighbors(p)) {
        if (b.at(n) == opp && b.liberties(n) == 0) {
            for (Point s : b.group(n)) {
                b.set(s, Color::Empty);
                captured.push_back(s);
            }
        }
    }

    bool suicide = false;
    if (b.liberties(p) == 0) {
        if (!rules_.allow_suicide) return Illegal::Suicide;
        // Allowed multi-stone suicide: the mover's own chain comes off.
        for (Point s : b.group(p)) {
            b.set(s, Color::Empty);
            captured.push_back(s);
        }
        suicide = true;
    }

    const int n = static_cast<int>(captured.size());
    if (suicide) {
        (opp == Color::Black ? next.black_captures : next.white_captures) += n;
    } else {
        (move.color == Color::Black ? next.black_captures : next.white_captures) += n;
        // Simple ko: a lone stone that captured exactly one stone and now has
        // exactly one liberty (the point it just captured) can be retaken at once.
        if (n == 1 && b.group(p).size() == 1 && b.liberties(p) == 1) next.ko = captured.front();
    }

    next.consecutive_passes = 0;

    if (rules_.superko != Superko::None && repeats(next)) return Illegal::Superko;
    return Illegal::None;
}

Illegal Game::check(const Move& move) const {
    State              next;
    std::vector<Point> captured;
    return apply(move, next, captured);
}

MoveResult Game::play(const Move& move) {
    State      next;
    MoveResult result;
    result.illegal = apply(move, next, result.captured);
    if (result.illegal != Illegal::None) {
        result.captured.clear();
        return result;
    }
    seen_.insert(position_key(next));
    states_.push_back(std::move(next));
    history_.push_back(move);
    return result;
}

bool Game::undo() {
    if (states_.size() <= 1) return false;
    seen_.erase(seen_.find(position_key(states_.back())));
    states_.pop_back();
    history_.pop_back();
    return true;
}

}  // namespace gorules
