# Go-Rules

A small, dependency-free C++20 library for the rules of Go: legal moves,
captures, ko and superko, passing and resigning, dead-stone marking, area and
territory scoring, and SGF.

It has no Godot dependency. [Immersive Go](https://github.com/m4lgor/Immersive-Go)
uses it through a GDExtension, as a git submodule.

> Status: first full implementation. Tests in `tests/` cover captures,
> suicide, ko, positional and situational superko, passes, resignation, undo,
> area and territory scoring, and SGF reading and writing.

Known limits: seki is not detected (its empty points count as dame, which is
right for area scoring but not always for territory scoring); SGF reads the
main line only and refuses set-up stones after the first node.

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

As a dependency: `add_subdirectory(go-rules)` then link `gorules::gorules`.

## API at a glance

```cpp
#include <gorules/gorules.hpp>
using namespace gorules;

Game game(19, Rules::japanese());

if (game.check(Move::play(Color::Black, {3, 3})) == Illegal::None) { /* show ghost stone */ }

MoveResult r = game.play(Move::play(Color::Black, {3, 3}));
if (!r) puts(to_string(r.illegal));
for (Point p : r.captured) { /* animate the stone off the board */ }

game.play(Move::pass(Color::White));
game.play(Move::pass(Color::Black));          // game.is_over() == true

DeadStones dead(game.board());
dead.toggle({16, 2});                          // whole chain marked dead
Score s = score(game, dead);                   // s.winner(), s.margin(), s.owner

std::string sgf = to_sgf(game, {.black_name = "Hugo"});
auto loaded = from_sgf(sgf);
```

| Header | Contents |
|---|---|
| `types.hpp` | `Color`, `Point`, `Move`, `Illegal` |
| `rules.hpp` | `Rules` (scoring, superko, suicide, komi) and presets |
| `board.hpp` | `Board`: a position with no history; groups, liberties, Zobrist hash |
| `game.hpp` | `Game`: turn, `check` / `play` / `undo`, captures, passes, end of game |
| `scoring.hpp` | `DeadStones` marking and `score()` |
| `sgf.hpp` | `to_sgf` / `from_sgf` (main line) |

## Conventions

- `(0, 0)` is the top-left corner; `x` to the right, `y` downwards. This is
  SGF's `aa`.
- `Game::check()` and `Game::play()` share one code path, so a preview can
  never disagree with the real move.
- A refused move changes nothing.
- `MoveResult::captured` lists the removed stones, so callers never have to
  diff boards.
- Komi always goes to White. Handicap is a set-up position:
  `Game(Board with stones, Color::White, rules)`.
