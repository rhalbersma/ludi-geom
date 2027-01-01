# Changelog

Each release of ludi-geom (tabula until 0.4.0), newest first. A version is a tag `vX.Y.Z` matching `project(VERSION)` in
[CMakeLists.txt](CMakeLists.txt); an entry is written from the pull requests merged since the previous tag, grouped
by what a user of the library meets. The numbers are this repository's pull requests.

## 0.8.1 (2027-01-01)

The library is as in 0.8.0. CI runs on cpp-ci v0.29.0 (#114).

## 0.8.0 (2026-12-30)

A bit board packs into an integer, and asks a predicate of every member faster.

- `bit_compress` packs the members of a bit board that lie in a mask into the low bits of an integer, a table's index,
  and `bit_expand` is its inverse (#112).
- `all_of(bb, pred)` tells whether a predicate holds for every member, in ascending order and a block at a time.
  ludi-egdb's database builds run 3 to 4% faster with it under GCC 15, and the same under Clang 22.
- `ludi::bit_board` needs xstd-bits 0.5.0, with xstd-ints 0.6.1 and xstd-misc 0.5.2. CI runs on cpp-ci v0.28.0.

## 0.7.1 (2026-12-27)

The library is as in 0.7.0. CI runs on cpp-ci v0.27.1, which leaves out the tests whose inputs are what they were when
they last passed.

## 0.7.0 (2026-12-26)

Points and squares have the names a board game gives them, and bit boards are a class that draws itself.

- **Breaking:** `square`, a file and a rank, is now `point`, the partner of `vector`, in `<ludi/geom/point.hpp>`; and
  `index<E>` is now `square<E>`, in `<ludi/geom/square.hpp>`. Code that still says `square` for a file and a rank stops
  compiling, as `square` needs its embedding. The member `labelled::square` is `labelled::point`.
- **Breaking:** `bit_board<E>` is a class rather than an alias of an xstd-bits set, so that a function template deduces
  `E` from it. `insert` and `erase` go: `bb |= sq` and `bb -= sq` do their work. So do the bare shifts, for which `step`
  stands, `max_size()`, and the concept `bit_board_type`. It hashes as its bits through Boost.Hash2 without a further
  header. A loop over one hands out proxies that derive from `square<E>`, so that `for (auto const sq : bb)` gives a
  square to `step`, `ray` and `point`.
- `<ludi/geom/bit_board/format.hpp>` is new: `std::format` draws a bit board as its board, an X for a member and a dot
  for any other square. A member in the padding shows as well.
- `<ludi/geom/bit_board/overlay.hpp>` is new: `layer(attacks, '*') | layer(king, 'K')` lays bit boards over one another,
  the last on top, each with its symbol, and prints as one diagram.
- **Breaking:** the format letter for numeric labels is `n`, no longer `d`, so that every label has its initial.
- **Breaking:** CMake 4.2 is the oldest version that builds it, in place of 3.28.
- `ludi::bit_board` needs xstd-bits 0.4.0, with xstd-ints 0.6.0 and xstd-misc 0.5.1. CI runs on cpp-ci v0.26.0.

## 0.6.0 (2026-12-23)

A namespace of its own, sets of compass points, and smaller, faster squares, as dctl's move generator asked for.

- **Breaking:** the namespace is `ludi::geom`, and its internals `ludi::geom::detail`, as each ludi library's
  namespace follows its headers' path (#104).
- **Breaking:** the tuple algorithms are gone: they are generic, and no library uses them (#104).
- `compass_set` is new, with `remove_if` and `transform`, and `for_each`, `any_of` and `fold_or` over one hand each
  member to a function as a constant. `ray<Ds>(i)` is the union of a set's rays, and `ray<Ds>(i, empty)` cuts them at
  their first blockers (#106).
- `apply(dihedral, compass)` gives the compass point that a symmetry turns one into (#103).
- An `index` takes the narrowest unsigned type that counts its grid's places, a byte below 256 of them (#105), and has
  a Boost.Hash2 hook, which bit boards hash through (#108).
- `rank` and `file` look their sets up in tables, and are empty off the board's bounds (#105).
- `step`, `nearest` and `farthest` compute strides at compile time, which Clang did at run time (#107), and `hop_from`
  takes two single steps in place of a double one (#106).
- `ludi::bit_board` is built against xstd-ints v0.5.3, xstd-misc v0.4.1 and xstd-bits v0.3.1. CI runs on cpp-ci
  v0.25.0 (#101).

## 0.5.1 (2026-12-21)

The library is as in 0.5.0. CLAUDE.md describes the CI queue (#100).

## 0.5.0 (2026-12-19)

tabula renamed into the ludi family, its game layer handed to ludi-tree.

### Renamed

- tabula is ludi-geom, one library of the ludi family beside ludi-tree. Its headers are `<ludi/geom/...>`, its namespace
  is `ludi`, its targets are `ludi::geom` and `ludi::bit_board`, its package is `find_package(ludi-geom)`, and its
  options are spelled `LUDI_GEOM_...` (#98).

### Game layer

- The game layer, `<tabula/game/...>`, is gone: the concepts, `node` with its `history()`, and `perft` live on in
  ludi-tree, which builds game trees over these boards (#98). They go there as #96 left them: `node` keeps its members
  in the order its constructor takes them, calls its distance from the root `ply`, and walks its history to the root.

### Project

- Every definition sits under a `detail/` folder, with each public header a front over it at its old path, and cpp-ci's
  layering check holds the folders to that (#97).
- CI runs on workflows rendered from rhalbersma/cpp-ci v0.22.0, coverage is gated at 100% of lines and branches, and the
  documentation is published as a site (#97).

## 0.4.0 (2026-12-17)

A game layer that names what a game engine provides, and the bitboard renamed after xstd-bits' containers.

### Game layer

- A game layer, in `<tabula/game/...>` and on the standard library alone. The concepts `state` and `action` ask for a
  regular type strongly ordered by `<=>`, and a state for whose turn it is; `transition` for `generate`, `size`, `empty` and
  `apply`, with `transition_traits` naming its state and action types; and `game` for its `transition()`, `initial()`,
  `is_terminal` and `utility`. `node` and `expand` build search trees, and `perft` and `divide` count them (#94).

### Bitboards

- **Breaking:** the bitboard is `bit_board`, after xstd-bits' `bit_` containers. The type is `tabula::bit_board<E>` and
  its concept `bit_board_type`, in `<tabula/bit_board.hpp>`; the CMake target is `tabula::bit_board`, and the option
  that builds it `TABULA_BIT_BOARD` (#93).

### Project

- `tabula::bit_board` needs xstd-bits 0.2.0, and fetches it at its v0.2.0 tag. The consumption check installs xstd-ints
  and xstd-misc at their v0.4.0 and v0.3.0 tags, which xstd-bits 0.2.0 requires (#93).

## 0.3.0 (2026-12-16)

Movement named in fairy chess's verbs, a hop beside the step and the slide, and fixtures for the classic board games
beyond the chequered ones.

### Bitboards

- `fill` is renamed `slide`, after the movement it computes; it is still an occluded fill (#91).
- `hop_from<D>(over, onto)` and `hop_over<D>(over, onto)` give the squares a hop along `D` starts from and the squares
  it passes over: one step onto a member of `over` and a second onto a member of `onto`. What the sets hold, and whether
  a square hopped over is captured, is the game's to say (#91).

### Labels

- `labels::othello`, `to_othello` and `from_othello` name squares as Othello does, a lowercase column from the left and
  a row from the top, as in `c4`; `<tabula/labels.hpp>` exports them and `std::formatter` takes `o` (#90).

### Test fixtures

- Morris boards, among them the Sesotho morabaraba, alquerque, xiangqi, janggi and Stratego's 10x8 travel board (#89).
- Othello, and Connect Four with John Tromp's Fhourstones bitboard as `embedded_7x7` (#90).
- The shogi fixture counts from the top right and the Battleship fixture from the top left, the corners they name
  first (#90).

### Project

- Apple Clang runs on the weekly canary and by hand, and is not a required check (#89).

## 0.2.0 (2026-12-11)

Embeddings read in the board's frame, and an optional bitboard over xstd-bits. The representation layer is designed in
[doc/representations.md](doc/representations.md).

### Embeddings

- An embedding records its `orientation` and keeps the board's own by default; `least(board, padded)` picks the
  orientation with the fewest bits. Directions, ranks and squares stay in the board's frame whatever the orientation.
- `E[sq]` gives a played square's index and `E[i]` the square at an index, both unchecked; `at` throws
  `std::out_of_range`, and `contains` is total. Holes and padding have coordinates but are not squares.
- `tabula::index<E>` is a strong index, explicit from `std::size_t` and from `square` and back.
- `step<D, N>` moves a square or an index `N` steps along compass direction `D`.
- `symmetries(board)` lists the dihedral elements that map the board onto itself.
- `index(board, sq)` is renamed `ordinal(board, sq)`.
- The checkers and Italian embeddings differ, as each keeps its own orientation.

### Bitboards

- `tabula::bitboard`, an optional target that `TABULA_BITBOARD` turns on, stores squares as an xstd-bits fixed set
  indexed by the embedding: one block up to 64 bits, an array of 64-bit words beyond.
- `step<D, N>` on a bitboard is one shift, masked only where the padding cannot absorb the wrap; `fill`, `ray`,
  `nearest` and `farthest` build on it.
- `squares<E>()`, `squares<E>(rect)`, `rank<E>` and `file<E>` give a board's squares, a zone, a rank and a file.

### Project

- The bitboard target fetches xstd-bits at its v0.1.1 tag, and the consumption check xstd-ints and xstd-misc at their
  v0.2.4 and v0.2.2 tags (#87).
- `tabula::bitboard` needs no Boost: xstd-bits 0.1.1 holds a fixed set without Boost.Container, so the vcpkg manifest
  drops its `bitboard` feature (#87).
- A weekly report reads back how the canary's run ended, in one issue labelled `canary` kept open while any of its
  legs fails (#87).
- CI runs on rhalbersma/cpp-ci v0.18.0 (#87).

## 0.1.0 (2026-12-09)

The first release: board-game geometry as values. A board is a plain struct, such as a 10x10 draughts board or a
Stratego board with its lakes cut out, and its embedding, rays and notation follow from it at compile time.

### Boards

- A board is a value struct per game, with a `region`, the colour it is `played` on, an `origin` and its `labels`; it
  models the `tabula::board` concept (#81, #82, #84).
- A region is an expression of rects, such as `rect(10, 10) - rect("c5", "d6") - rect("g5", "h6")`, evaluated once into
  a bit set over its bounding rect (#81, #84).
- Squares are named in a fixed frame, `{file, rank}` from a1. Algebraic, numeric, shogi and Battleship labels convert
  squares to and from notation, the numbered ones counting from the board's origin (#80, #83, #84).
- `std::formatter` renders a board rank by rank in its own notation or in another (#83).

### Embeddings and rays

- `embedding(board, padded)` places a board in a padded grid. The orientation is chosen over the dihedral group to
  use the fewest bits, so every 8x8 chequer shares one embedding whatever its played colour or numbering corner (#75,
  #84).
- On a chequer, an even padded width is rejected, as only an odd one gives every rank the same strides (#84).
- `rays<E>` holds, for each compass direction and starting square, the embedded bits a slider passes (#77).

### Utilities

- `<tabula/tuple.hpp>`: compile-time constants and algorithms over tuples, among them `transform_to_array` (#74, #76).

### Platforms

GCC 15, 16 and trunk; Clang 22, 23 and trunk, with libstdc++ and with libc++; Apple Clang from Xcode 16.4 and 26.6;
MSVC and clang-cl on Visual Studio 2022, 2026 and 2026 Preview; MinGW 15, 16 and trunk. CI runs on rhalbersma/cpp-ci
v0.17.0 (#84).
