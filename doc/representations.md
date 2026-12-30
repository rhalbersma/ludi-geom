# Board representations

Status: design, for review. Nothing here is implemented yet; it describes ludi-geom v0.2.0.

ludi-geom describes a board as a value: its region, the colour it is played on, the corner it is numbered from and its
labels. This document extends that with what an engine builds on the board: a layout of the squares in memory, and the
operations that move pieces across it. The aim is that every representation chess and draughts programs use, arrays or
bitboards, padded or not, is one template argument away, and that a move generator written once runs over all of them.

## Contents

1. [Scope](#1-scope)
2. [Layers and dependencies](#2-layers-and-dependencies)
3. [Embeddings](#3-embeddings)
4. [Adaptors: `least`, `align` and `unique`](#4-adaptors-least-align-and-unique)
5. [Directions and vectors](#5-directions-and-vectors)
6. [Containers: `bit_board` and `piece_board`](#6-containers-bit_board-and-piece_board)
7. [`step`](#7-step)
8. [Rays, lines, `slide`, `hop` and edge masks](#8-rays-lines-slide-hop-and-edge-masks)
9. [Zones](#9-zones)
10. [What stays with the engine](#10-what-stays-with-the-engine)
11. [Acceptance tests](#11-acceptance-tests)
12. [Changes from v0.1.0](#12-changes-from-v010)
13. [Open questions](#13-open-questions)

## 1. Scope

Two schools of board representation share one idea. An array engine stores a piece code per square; a bitboard engine
stores one set of squares per piece kind. Both lay the board out as a padded grid numbered in a line, and both move a
piece by adding a stride to its index: an array engine to one index, a bitboard engine to every member of a set at once,
as a shift. A W×H array of P-bit codes and P sets of W×H bits are the same data transposed.

ludi-geom owns what the two schools share: the layout, the strides, the edge handling, and the containers that hold
squares. The engine owns what a piece is, how a position is stored, how a move is applied, and the rules.

The clients in view:

- **dctl**, draughts: bitboards today, with five piece encodings in `state/position/`; an array generator and other
  embeddings are wanted for cross-checking perft.
- **egdb-draughts**, endgame databases over dctl's boards.
- **A chess-variants library**: boards of many shapes (8x8, Capablanca 10x8, Grand 10x10, shogi 9x9, xiangqi 9x10),
  leapers and riders beside the sliding pieces, and regions such as promotion zones, a palace or a river.

Square grids only: hexagonal boards are out of scope.

**Board sizes.** The tables are built only for the embeddings an engine instantiates, so their cost follows the boards
played, not the 36 by 36 a `region` can describe:

| Board | Bits | Use |
| :-- | :-- | :-- |
| 8x8 and 10x10 chequers | 35 to 63 | routine play and perft: one 64-bit word |
| 14x14 chequer | 104 | a perft run once for external validation: two words |
| 23x12 chequer | 149 padded, 138 unpadded | databases of three kings against one: three words |

Three words hold every (2h−1)×h chequer up to 25x13 padded (175 bits) and 27x14 unpadded (189 bits).

**What v0.2.0 builds.** The whole design is set out here so that later work extends it rather than reworks it, but
v0.2.0 implements only what the draughts clients need. What only chess needs waits for a chess client:

| v0.2.0, for draughts | Later, for chess |
| :-- | :-- |
| the embedding in the board's orientation, `least`, uniform strides | `orient`, `unique`, `align` |
| `square<E>`, `operator[]`, `at`, `contains` | `E.vector(from, to)` |
| compass steps on a point, a square and a set; edge masks | `vector` steps for leapers and riders |
| `slide`, `hop_from`, `hop_over`, `ray`, `rank`, `file` | `diagonal`, `antidiagonal`, `line`, `between` |
| zones lifted by `squares<E>(rect)`; `symmetries(board)` | the colour sets `squares<E>(played)` |
| `bit_board` over one or more words; `piece_board` in a pull request of its own | `convert` and its fast paths |
| tests on the draughts boards, including 14x14 and 23x12 | chess and xiangqi fixtures and their perft |

A chequer of even padded width, with strides by row parity, waits as well: no client plays one yet.

## 2. Layers and dependencies

| Layer | Headers | Depends on |
| :-- | :-- | :-- |
| Geometry | `point`, `vector`, `compass`, `rect`, `region`, `dihedral`, `played`, `origin`, `labels`, `board` | the standard library |
| Embedding | `embedding`, `padded`, the adaptors, `stride`, `ray` | geometry |
| Containers | `piece_board` | embedding |
| | `bit_board` | embedding, xstd-bits |
| Game | `game/state`, `game/action`, `game/transition`, `game/game`, `game/node`, `game/perft` | the standard library |

An array engine that includes the geometry, the embedding and `piece_board` never sees xstd-bits. To keep that true for
the build as well as the headers, `bit_board` is a second CMake target, `ludi::bit_board`, which links xstd-bits; the
`ludi::geom` target keeps no dependency at all. ludi-geom then follows xstd-bits in the release order, as xstd-bits
follows xstd-ints and xstd-misc.

The game layer stands beside the geometry rather than on it, and neither includes the other. Geometry takes no colour,
piece kind or rule flag, and keeps no state. The game layer names the abstractions search is written against, in the
vocabulary of Russell and Norvig's *Artificial Intelligence: A Modern Approach* and Sutton and Barto's *Reinforcement
Learning*. A `state` is a snapshot of play that knows whose turn it is, and an `action` a move as the rules list it;
both are regular values, ordered by their defaulted `==` and `<=>` so that they key ordered containers. A `transition`
generates the actions out of a state as a sized range, answers how many there are and whether there are none without
generating them, and applies an action to give the state it leads to. It has no direction: an engine that also unmakes
moves provides a second transition, and an algorithm that needs both takes both. A `game` is an environment for two
agents taking turns: it holds its transition, and adds where play starts, where it ends and what the end is worth. A
`node` places a state in a search tree, and `perft` and `divide` count its leaves over a transition alone. The game
layer owns no representation: an engine's position, state and move are its own, and a one-player puzzle such as the
15-puzzle models a transition as well as any board game.

## 3. Embeddings

```cpp
struct embedding
{
        ludi::geom::region region;
        ludi::geom::played played;
        ludi::geom::padded padded;

        template<board B>
        constexpr explicit embedding(B const& b, ludi::geom::padded pad = {});  // the board in its own orientation
};
```

The name is meant in its mathematical sense. An embedding carries the board's two-dimensional grid of squares onto a
one-dimensional line of indices with holes in it, so that adjacency on the grid becomes arithmetic on the line. Three
properties make it one, and everything below relies on them:

1. **Affine.** A square's index is an affine function of its file and rank: `offset + file·sx + rank·sy` on a plain
   board, and half of that on a chequer, whose index counts two places of a rank. A step in a compass direction
   `(df, dr)` is then one constant stride, `df·sx + dr·sy`, from whatever square it starts. That is what makes `step`,
   `slide` and the rays an addition to an index, or a shift of a whole set, rather than a table lookup.
2. **Injective on the board.** Two squares never share an index, so an index names exactly one square, and a bit of a
   `bit_board` or a slot of a `piece_board` one square's state.
3. **Padding absorbs every step off the board.** Injectivity alone lets a step off the right edge land on a real square
   at the start of the next rank, which is why an unpadded 8x8 bitboard needs edge masks for its shifts. The padding is
   chosen so that wherever `p + d` leaves the board, `E[p] + stride(d)` is no square's index: it lands on padding, on
   a hole, or outside `[0, size())`. Being on the board is then a property of the index alone, `E.contains(n)`, and on
   a set an `and` with `squares<E>`.

A chess engine calls the array form of this a mailbox, 10x12 or 0x88; a draughts engine meets it as the ghost column
that keeps a diagonal from wrapping. An embedding is the general case: the board's adjacency carried faithfully into the
integers, with a margin of non-squares around it.

An embedding is the board placed in a grid of `width()` by `height()` places, `padded` adding columns and rows around
it, and numbered rank by rank from the bottom left. On a chequer only the played places are numbered, so each index
counts two places of a rank.

**The board's own orientation is the default.** v0.1.0 rotated every board to the orientation spanning the fewest bits;
that is a bitboard engine's concern and moves to the `least` adaptor. Whatever the orientation, an embedding answers in
the board's frame: points go in and come out in the board's coordinates, and directions are the board's.

**Strides are a table by row parity.** v0.1.0 rejected a chequer whose padded width is even, because its diagonal
strides alternate from rank to rank. Those layouts are what 32-bit checkers programs use, so v0.2.0 accepts them and
reports the stride of a step from each row parity:

```cpp
[[nodiscard]] constexpr auto stride(compass d, std::size_t parity) const noexcept -> std::ptrdiff_t;
[[nodiscard]] constexpr auto has_uniform_strides() const noexcept -> bool;  // stride(d, 0) == stride(d, 1) for every d
```

On a uniform embedding the parity argument makes no difference and the code that would split on it is never
instantiated.

**Indices.** `size()` counts the places of the padded grid, sentinels included; `valid_size()` the span from the lowest
square's index to the highest's. Points and indices convert both ways over the whole grid, and whether a place is one of
the board's squares is a separate question. Access follows the standard library's split:

| Member | Domain | Off the domain |
| :-- | :-- | :-- |
| `E[n]` | every `n < size()`: the place's point, in the board's frame | a precondition, unchecked |
| `E[p]` | every place of the padded grid of the colour played: its index | a precondition, unchecked |
| `E.at(n)`, `E.at(p)` | the same as `[]` | throws `std::out_of_range` |
| `E.contains(p)`, `E.contains(n)` | everything | total: whether the place is one of the board's squares |

Here both directions are plain numbers. An embedding is a value, and its members cannot name that value as a template
argument, so they cannot return `square<E>`; the typed layer below converts on purpose with `square<E>(p)` and
`point(sq)`, and every table and container works in it.

A place that is not a square has a point all the same. A border place is just off the board, at file −1 or one past
the last; a hole in the region, such as a lake in Stratego, is the square the region cuts out. Both answer `false` to
`contains`, and both are walls to every operation below: steps and rays are anded with `squares<E>`, and a mailbox
holds its sentinel there. Holes and borders are one case.

**A place of the colour not played has no index.** On a chequer an index counts two places, and stands for the played
one. `E[a2]` on a draughts board, whose a2 is light, is outside the domain of `[]`: it is not a missing square, like a
lake, but a place the embedding never numbered, and the index arithmetic would alias it onto the place it shares an
index with. So `E[a2]` is a precondition, `E.at(a2)` throws, and `E.contains(a2)` is `false`. Converting `E[n]` back
always gives a played place, so `E[E[n]] == n` for every index and `E[E[p]] == p` for every played place.

As with the standard library, a precondition that fails in a constant expression does not compile, and a hardened
build may check it at run time.

**Symmetries.** `symmetries(board)` is the subgroup of the eight `dihedral` elements that map the board onto itself,
its region and the colour it plays. An endgame database stores one position for each class under it:

| Board | Symmetries | Factor |
| :-- | :-- | :-- |
| 10x10 chequer | identity, `rotate180`, `mirror_diagonal`, `mirror_antidiagonal` | 4 |
| 23x12 chequer | identity, `mirror_horizontal` | 2 |

On 23x12, a half turn and the top-to-bottom mirror take a1 to w12 and a12, both light, and no diagonal mirror maps the
rectangle onto itself.

An embedding also induces the key mapping xstd-bits sets are built on, points to indices and back. It models
`xstd::bit_index_mapping` only where the order of points and of indices agree, which a transposing orientation breaks,
so a point-keyed `bit_set` over it is an option rather than the default; `bit_board` keys by `square<E>`.

### Examples

Spans are given in the board's own orientation, then under `least`.

| Board | Padding | Grid | Indices | Strides | Used by |
| :-- | :-- | :-- | :-- | :-- | :-- |
| 10x10 chequer | 1 right | 11x10 | span 55, 54 | uniform | dctl's international boards |
| 10x10 chequer | 3 right | 13x10 | span 64, 63 | uniform | Frisian, whose orthogonal captures need two columns |
| 8x8 chequer | 1 right | 9x8 | span 36, 35 | uniform | checkers in 35 bits |
| 8x8 chequer | none | 8x8 | 32 | by row parity | checkers in 32 bits |
| 8x8 | none | 8x8 | 64 | uniform | chess bitboards |
| 8x8 | 1 each side, 2 above and below | 10x12 | 120 | uniform | chess mailbox |
| 8x8 | 7 right | 15x8 | 120 | uniform | chess, difference-unique |
| 8x8 | 8 right | 16x8 | 128 | uniform | 0x88 |
| 10x10 chequer | 9 right | 19x10 | 95 | uniform | draughts, difference-unique |

## 4. Adaptors: `least`, `align` and `unique`

As xstd-bits' `bit_least` and `bit_align` adapt a container to a property, these adapt an embedding. Embeddings are
values, so the adaptors are `constexpr` functions from embedding to embedding.

| Adaptor | Effect | Keeps |
| :-- | :-- | :-- |
| `orient(e, d)` | the board placed under the `dihedral` element `d`: the eight square mappings of chess programming, rank- or file-major with either end first | the padding, mapped with the board |
| `least(b, pad)` | the board under the `d` that spans the fewest bits | the padding, and whether strides are uniform |
| `unique(e)` | widens the padding until the grid is `2·width − 1` places wide, so that the difference of two indices names one vector | the orientation |
| `align(e)` | widens the padding until a row is a power of two wide, so that file and rank are a mask and a shift | the orientation |

`least` takes the board rather than an embedding, since the board's own orientation may be the one orientation whose
padded width a chequer rejects. It never trades a uniform layout for a smaller split one: the 35-bit checkers layout
stays 35 bits. Uniformity is the engine's choice, made through the padding.

They compose, and the order matters, since `least` can transpose the board: `align(least(e))` aligns the rows of the
orientation `least` chose. 0x88 is `align(unique(embedding(chess, {})))`. A chess engine that scans with leading zeros
wants the board reversed, `orient(e, dihedral::rotate180)`, and one that wants file-major indices
`orient(e, dihedral::mirror_diagonal)`.

## 5. Directions and vectors

A step is along a `compass` point or along a constant `vector`, both in the board's frame:

- `compass` names the eight neighbours. On a chequer the orthogonal points step two places, to the next played square.
- A `vector` names a leap: `{1, 2}` for a knight, `{1, 3}` for a camel. Its stride is `df + dr·W` on a uniform
  embedding, and by row parity on a split one.

The embedding turns either into a stride in its own layout, through its orientation, at compile time. An engine that
chose `least` still writes `step<compass::N>` for the direction towards the top of the board as numbered.

## 6. Containers: `bit_board` and `piece_board`

```cpp
template<embedding E>
class bit_board;       // over an xstd::bit_align<xstd::bit_least<basic_bit_fixed_set<square<E>, ..., E.valid_size()>>>

template<class P, embedding E>
class piece_board;     // one P per square of E; every place that is not on the board holds a sentinel from construction
```

A bit board holds an xstd-bits set, whose choice of storage it takes: one block of the narrowest unsigned type that
holds the span, up to 64 bits, and beyond that an array of 64-bit blocks, two on 14x14 and three on 23x12. A step on
several blocks shifts across them. Its keys are `square<E>`, so iteration, `front` and `back` hand out squares of the
embedding. Iteration does so through a proxy that derives from `square<E>`, so that `E` deduces from it, and whose
address is the iterator.

`bit_board` offers what a board needs of a set, and is a type of its own so that a function template deduces `E` from
it. It has `contains`, its unchecked `operator[]`, `size`, `empty`, `front`, `back`, iteration as squares, comparison,
and `|`, `^` and `-` with another bit board or with one square, which insert and erase, besides `&` with another. It has
no shift, which would know nothing of the edges: `step` moves a whole bit board along a compass point. `squares<E>()` is
the set of all the board's squares. On a board that plays every square, `squares<E>(played::even)` and
`squares<E>(played::odd)` are its two colours, for a bishop's colour or a draw by insufficient material. Trimming to
`valid_size()` subtracts a constant from every index, so strides are the same in both spaces. `all_of(bb, pred)` asks a
predicate of every member, a block at a time, for a move generator's inner loop.
`<ludi/geom/bit_board/format.hpp>` prints one as a diagram of its board, with whatever it holds in the padding.

Both boards print as rows and columns that the embedding `E` gives, whatever they hold. What stands on a square is the
content's own: an `X` or a dot for a bit, and for a `piece_board` the formatter of `P`. Bit boards
lay over one another as layers, `layer(men, 'm') | layer(kings, 'K')`, each with its symbol and the last on top, which
prints a position held as bit boards.

`piece_board`, a mailbox in chess programming, pairs with `bit_board`: a piece per square where that has a bit. It is an
array: a slot per place, the slots of padding and holes holding a sentinel the engine gives with `P`'s type. Reading
past the board on a padded embedding, or into a lake, reads the sentinel without a bounds check. `operator[]` is
unchecked and `at` throws, as for `std::array`.

**Converting.** `convert<E2>(bit_board<E1>)` moves a set from one embedding of a board to another, square by square
through a table built at compile time. It is how an engine hands a position between representations, and how the
perft matrix compares them.

Both are regular values, cheap to copy where the engine copies (copy-make) and cheap to change in place where it
undoes (make/undo). A position is the engine's struct of either.

**`square<E>`.** Both containers are keyed by a square of their embedding: its index, as a type of its own. A `point` is
the same square without an embedding, a file and a rank, for input, output and describing boards:

```cpp
template<embedding E>
class square
{
public:
        square() = default;
        constexpr explicit square(std::size_t n) noexcept;        // in from a number
        constexpr explicit square(point p) noexcept;              // in from a played place: E[p]
        constexpr explicit operator std::size_t() const noexcept; // out to a number
        constexpr explicit operator point() const noexcept;       // out to the place: E[n]
        [[nodiscard]] friend auto operator<=>(square, square) -> std::strong_ordering = default;
};
```

The board-level ordinal of a square, its count among the board's squares, is `ordinal(board, p)`, the inverse of
`at(board, n)`.

The type carries the embedding, so a square of one board cannot key a table or a `piece_board` of another, and a lookup
by point or by number fails to compile until it is converted on purpose. `square<E>(point(sq)) == sq` for every square
and `point(square<E>(p)) == p` for every played place. There is no arithmetic: a square moves only by `step`, which
knows the stride and the edge. Iterating a `bit_board<E>` yields `square<E>`, so the wrap from `countr_zero` happens
once, inside the container, and an engine's own loops never spell `square<E>(n)`; the explicit constructor is for tests,
serialization and the containers themselves.

The one exception is the difference `unique` exists for: `E.vector(from, to)` returns the board-frame vector between two
squares, total under `unique`, without opening the square to arithmetic in general.

## 7. `step`

```cpp
template<auto D, int N = 1> constexpr auto step(point p) -> point;                       // geometry
template<auto D, int N = 1> constexpr auto step(square<E> sq) -> square<E>;              // array engines
template<auto D, int N = 1> constexpr auto step(bit_board<E> bb) -> bit_board<E>;          // bitboard engines
```

`D` is a `compass` point or a `vector`; `N` counts steps and may be negative. All three are one operation: add
`N·stride` to an index, or to every index of a set, which is a shift by `N·stride`.

How the edge is guarded depends on the embedding and the step, and is chosen at compile time:

| Embedding and step | Step off the board | `step` on a set compiles to |
| :-- | :-- | :-- |
| Uniform, the step's file reach within the padding | lands on padding | one shift |
| Uniform, the step's file reach beyond the padding | would wrap onto a square | one shift, after masking the squares whose step leaves the board; none for a step along a file |
| Chequer of even width | would wrap onto a square | for N odd, two masked shifts by row parity and an or; for N even the stride is uniform again |

A row's right padding is the next row's left padding, so the reach that matters is the padding's total width: one
column absorbs a diagonal step, two a knight's leap. An unpadded embedding has reach zero, and masks every step with a
file component. The choice is per step: on 10x12 a knight's leap is one shift, on 8x8 it is masked.

The guarantees:

- **The set rule.** `step<D, N>(bb) & squares<E>` is exactly the set of squares `N` steps along `D` from a member of
  `bb`. A padded result may carry padding bits; any intersection with a set built from the board removes them.
- **The square rule.** `contains(E, step<D, N>(sq))` holds exactly when the step stays on the board. On a padded or
  aligned embedding the result is a sentinel place; on an unpadded one it is a reserved index outside the board.
- **Agreement.** Every level agrees with the geometric `step` on points, which needs no embedding.

A step on one square in a split layout looks up its row's parity: on 32-bit checkers, a shift and a mask.

## 8. Rays, lines, `slide`, `hop` and edge masks

**Edge masks.** `edge<E, D, N>` is the set of squares whose step leaves the board, the `~file_h` of a chess engine.
`step` applies it where the embedding needs it; engines that write their own loops can use it directly.

**`slide`.** The verbs are fairy chess's: a step moves one square, a slide repeats a step through empty squares, and a
hop passes over one square onto the next. A slide is computed as the occluded fill, a loop of steps:

```cpp
template<auto D>
constexpr auto slide(bit_board<E> gen, bit_board<E> empty) -> bit_board<E>
{
        auto flood = gen;
        while ((gen = step<D>(gen) & empty).any()) {
                flood |= gen;
        }
        return flood;
}
```

It inherits the edge handling of `step`. A Kogge-Stone fill uses `step<D, 1>`, `step<D, 2>` and `step<D, 4>` with the
edge mask applied once to the propagator; on a split layout only the first round splits, as an even number of steps
has a uniform stride. The plain fill comes first; Kogge-Stone follows a benchmark.

**`hop`.** A hop along `D` passes over a member of one set and lands on a member of another, two steps on.
`hop_from<D>(over, onto)` is the squares it starts from, `step<D, -1>(over) & step<D, -2>(onto)`, and
`hop_over<D>(over, onto)` the squares it passes over, `over & step<D, -1>(onto)`. What the sets hold, and whether the
square passed over is captured, is the game's to say.

**Rays.** A ray is a slide through an empty board, stored:

```cpp
ray<E, D>(sq) == slide<D>(step<D>(single(sq)), squares<E>)
```

for every square and every direction or vector, riders included. The table is built at compile time. Engines choose
between computing a set (`slide`) and looking it up (`ray`), memory against arithmetic, and both come from `step`.

**Lines.** A ray is a half-line from a square; a line is the whole of it, both rays and the square between them. The
four lines of the compass are named, and all are in the board's frame, so a rank is a rank whatever the orientation:

| Name | Squares | Used for |
| :-- | :-- | :-- |
| `rank<E>(r)`, `file<E>(f)` | one rank or one file | promotion ranks and zones, a pawn's file, a rook's line |
| `diagonal<E>(sq)`, `antidiagonal<E>(sq)` | the NE–SW or NW–SE line through `sq` | a bishop's or a flying king's line |
| `line<E>(a, b)` | the line through `a` and `b`, empty if they share none | pins, discovered attacks |
| `between<E>(a, b)` | the squares strictly between `a` and `b` on their line | castling paths, blocking checks |

```cpp
rank<E>(point(sq).rank) == ray<E, compass::W>(sq) | single(sq) | ray<E, compass::E>(sq)
between<E>(a, b) == ray<E, d>(a) & ray<E, opposite(d)>(b)   // d the direction from a to b
```

Each is a table built from `ray`, so it needs nothing `step` does not already give. On a chequer a rank holds only the
played squares, every other one, and an orthogonal line is reached only by the two-place step; the definitions carry
over unchanged. The edge masks above are lines too: for a step east, `edge<E, compass::E, 1>` is the last file.
Their reach widens with the step, as a knight's leap east masks the last two files.

**Sets of directions.** A piece moves along a set of compass points: a flying king along the four diagonals, a rook
along the four orthogonals. `compass_set` holds such a set as a value, in the order a generator visits its members,
and is structural, so a constant set is a template argument. `remove_if` and `transform` derive sets from sets, such
as the directions a capture may continue in, or a side's directions turned to face the other way. `for_each`,
`any_of` and `fold_or` hand each member to a function as a constant `compass_c`, so that `step<d()>` and `ray<d()>`
inside it see a constant direction; they unroll and are forced inline, as a generator calls them in its innermost
loops. `fold_or` calls every member and joins the answers with `|`, a union of sets or a non-short-circuit or.

A set's rays are a table too, and the rays cut at their first blocker take one run:

```cpp
ray<Ds>(sq) == fold_or<Ds>([&](auto d) { return ray<d()>(sq); })
ray<Ds>(sq, empty) == ray<Ds>(sq) ^ fold_or<Ds>([&](auto d) {   // the classical approach
        auto const blockers = ray<d()>(sq) - empty;
        return blockers.empty() ? blockers : ray<d()>(nearest<d()>(blockers));
})
```

A blocker's own ray is the shadow it casts and lies within the union, so one xor cuts every ray, the blockers kept.

**Meaning in the board's frame, lookup by index.** What a table means is fixed in the board's frame: a direction is a
compass point or a vector of the board, and a rank is a rank of the board. Where it is stored is the embedding's: each
table has one entry per index, and is looked up by `square<E>`, the key an engine already holds after taking a square
out of a bitboard with `countr_zero` or reading one from a `piece_board`. A `point` overload converts with
`square<E>(p)` and looks up the same entry; it is for setup and tests, and costs nothing in a constant expression.

```cpp
template<embedding E, auto D> constexpr auto ray(square<E> sq) -> bit_board<E>;         // the engine's lookup
template<embedding E, auto D> constexpr auto ray(point p) -> bit_board<E>;              // ray<E, D>(square<E>(p))
template<embedding E>         constexpr auto rank(int r) -> bit_board<E>;               // a rank of the board
template<embedding E>         constexpr auto rank_of(square<E> sq) -> bit_board<E>;     // the rank through a square
```

The board-frame meaning is what keeps the tables right under every adaptor: under `least` an 11x10 board is
transposed, and `rank<E>(r)` is a column of the embedding, yet the caller writes the same rank and gets the same
squares. The two frames meet only inside the table's construction, which goes through `square` and `operator[]` once
per entry at compile time. A table over a padded embedding has entries for the padding indices too, empty sets, so a
lookup needs no bounds check; whether to store them or to offset by the first valid index is a measurement.

## 9. Zones

A zone is a set of squares a rule singles out: the promotion ranks, the squares a side sets up on, the shogi ranks a
pawn may not be dropped on, xiangqi's river and palace. ludi-geom does not name them, as it does not name pieces: a zone
is a `rect` the variant declares, in the board's coordinates. A `region` will not do, since it describes a whole board
and starts at a1; a zone that is no rectangle is the union of the bitboards of rects.

```cpp
inline constexpr auto promotion = rect("a10", "j10"); // international draughts
inline constexpr auto setup     = rect("a1", "j4");   // its 20 men, the played squares of four ranks
inline constexpr auto palace    = rect("d1", "f3");   // xiangqi
inline constexpr auto own_half  = rect("a1", "i5");   // xiangqi, this side of the river
inline constexpr auto no_drop   = rect("a9", "i9");   // shogi, a pawn or lance
```

**One side declared, the other derived.** A variant writes each zone for the side that moves first, and the second
side's is its image under the symmetry the variant names:

| Symmetry | Games | Why |
| :-- | :-- | :-- |
| `mirror_vertical` | chess and its variants | the kings face each other on one file |
| `rotate180` | draughts, shogi, xiangqi | the position is point-symmetric |

The two agree on every zone that is itself symmetric about the centre file, which most are; they differ only on zones
that are not, such as chess's castling squares. The image of a rect is the rect between the images of its corners under
`apply(d, bounds, p)`, which already exists, so this needs no new code.

**Played squares filter themselves.** A draughts zone is written as whole ranks, and lifting it to an embedding keeps
only the squares the board plays: the 40 squares of four ranks become the 20 a side sets up on.

**Lifting.** `squares<E>(zone)` is the zone as a `bit_board<E>`, built at compile time, so a zone in a rule is one and:

| Rule | Set expression |
| :-- | :-- |
| A man reaching the last rank promotes | `step<D>(men) & empty & promotion` |
| A xiangqi elephant stays home | `targets & own_half` |
| A xiangqi soldier across the river also moves sideways | `soldiers & ~own_half` |
| A xiangqi general stays in the palace | `targets & palace` |
| No pawn dropped on the last rank | `empty & ~no_drop` |

An array engine tests membership with the same bitboard, or a `piece_board<bool, E>` built from the zone; either way the
zone is declared once.

**What is not a zone.** Castling is named squares and a path: the king's and rook's squares before and after, and
`between` them, with the squares that must not be attacked. Whether the right remains is state, and stays with the
engine. Ranks counted from a side, such as a pawn's double step from its second rank, are `rank<E>` of a zone's image
under the same symmetry, and need no helper of their own.

## 10. What stays with the engine

- **The boards it plays,** as models of `ludi::geom::board`.
- **The piece encoding:** one-hot planes (2×6 in chess), factored planes (6+2, or draughts' white, black and kings),
  binary slices, or an array of codes. Converting between codes and planes is a bit-matrix transpose; if it is ever
  wanted it belongs in xstd-bits.
- **The padding,** from what its rules need: a column for draughts' diagonal captures, three for Frisian, two each side
  for a knight in a mailbox.
- **The adaptors** it wants: `least` for bitboards, `unique` or `align` for difference tables.
- **Applying a move:** make/undo, copy-make, or generating successors directly.
- **The zones** its rules single out, as regions, and the symmetry that gives the second side's.
- **The rules:** which way pieces move, promotion, capture precedence, notation.

## 11. Acceptance tests

**ludi-geom's own.** For every embedding in its fixtures (the table in section 3 and the chess and draughts boards of
`test/include/games/`), every direction and vector, and every square:

- `step` on a set, on a square and on a point agree;
- the set rule and the square rule hold;
- `ray` equals `slide` through an empty board;
- `hop_from` and `hop_over` agree with two single steps on every square;
- `rank` and `file` through a square equal its two opposite rays and the square;
- `E[E[n]] == n` for every index and `E[E[p]] == p` for every played place, and `contains` agrees with the region;
- `symmetries` of each draughts board is the subgroup above, and each element maps its region and colour onto themselves;
- each draughts zone lifts to the set its rule expects, the setup zones to 20 squares a side, and the second side's
  zone is the first's image under the game's symmetry;
- the boards include 14x14 and 23x12, so that sets of two and of three words are exercised.

With the chess work: each adaptor keeps what section 4 says it keeps; `diagonal` and `antidiagonal` are two opposite
rays and the square; `between(a, b)` and `between(b, a)` agree, and are empty for neighbours and for squares on no
common line; the zones of chess, shogi and a xiangqi fixture to add lift as their rules expect.

**dctl's perft matrix.** Perft counts do not depend on representation, so every representation must reproduce the
published counts. The baseline is dctl's default: bitboards, `least`, the `bwk` encoding, copy-make. Each axis then
varies one value at a time from the baseline, on a few positions at modest depth:

| Axis | Values |
| :-- | :-- |
| Embedding | `least`, the board's orientation, unpadded; later `unique`, `align` and split strides |
| Container | `bit_board`, `piece_board`, and bitboard state with array-style stepping |
| Piece encoding | dctl's five positions, and an array of codes |
| Advance | copy-make, make/undo, direct successors |

**A chess-variants library** gets the same check from chess perft, across the same axes.

## 12. Changes from v0.1.0

In v0.2.0:

- `embedding(board, padded)` keeps the board's orientation; the fewest-bits search becomes `least`.
- Strides, rays and steps are in the board's frame; `to_embedded` and `from_embedded` reduce to `operator[]`.
- `operator[]` reads both ways, index to place over the whole grid and played place to index, unchecked; `at` checks
  and throws; `contains` is total.
- `index<E>`, a strong index type explicit from `std::size_t`, keys the embedding's tables and containers.
- New: `symmetries`, `step` along a compass point, `edge`, `fill`, `rank`, `file`, `squares` of the board and of a zone,
  `nearest` and `farthest` along a direction, and `bit_board`.
- `ludi::bit_board` is a new CMake target on xstd-bits, built where `LUDI_GEOM_BIT_BOARD` is on, as it is by default only
  for ludi-geom's own development.
- `index(board, sq)` becomes `ordinal(board, sq)`, freeing the name for `index<E>`.
- Embeddings of boards that differ only in the colour they play, such as checkers and Italian draughts, are no longer
  equal: each records its board's frame, and its strides point accordingly.

In v0.3.0:

- `fill` becomes `slide`, after the movement rather than the algorithm, in fairy chess's vocabulary of step, slide
  and hop.
- New: `hop_from` and `hop_over`, the squares a hop along a direction starts from and passes over.

In v0.4.0:

- `bitboard` becomes `bit_board`, after xstd-bits' `bit_` containers, with its concept, header, CMake target and option.
- New: the game layer, the concepts `state`, `action`, `transition` and `game`, with `node`, `expand`, `perft` and
  `divide` over a transition.

In v0.5.0:

- tabula becomes ludi-geom: headers `<ludi/geom/...>`, namespace `ludi`, targets `ludi::geom` and `ludi::bit_board`.
- The game layer moves to ludi-tree.

In v0.6.0:

- The namespace becomes `ludi::geom`, and its internals `ludi::geom::detail`, as each ludi library's namespace follows
  its headers' path.
- The tuple algorithms, `tuple_c` with `for_each`, `remove_if`, `find` and the rest, are gone. No library uses them:
  dctl holds its directions as a value, and folds over its members.
- `index<E>` holds the narrowest unsigned type that counts its grid's places, a byte for every board in the catalogue, so
  a game stores its moves' squares as indices.
- `rank` and `file` look their sets up in tables, as `ray` does, and are empty off the board's bounds.
- New: `compass_set`, with `remove_if` and `transform`; `for_each`, `any_of` and `fold_or` over a set, forced inline;
  and `ray<Ds>(i)` and `ray<Ds>(i, empty)`, a set's rays and those rays cut at their first blockers. dctl's directions,
  its fold and its flying king's moves are these.

In v0.7.0:

- `square`, a file and a rank, becomes `point`, the partner of `vector`; `index<E>` becomes `square<E>`.
- `bit_board<E>` is a class, and has a formatter.

In v0.8.0:

- New: `bit_compress` and `bit_expand`, a bit board to a table's index and back; and `all_of` over a bit board.

The order of work puts dctl first: `square<E>` and `operator[]`, `least`, `step`, `slide`, `hop`, rays and `bit_board`;
then dctl ported onto them, whose perft must match the published counts and run no slower than dctl does today; then
`piece_board`, in a pull request of its own, with dctl's array generator as its client.

Later, with a chess client: `orient`, `align`, `unique` and `E.vector`, `vector` steps, `diagonal`, `antidiagonal`,
`line` and `between`, the colour sets, `convert`, and chequers of even padded width.

dctl's `core/board` shrinks to its catalogue of boards and the padding its rules need; its `basic_mask` becomes
`ludi::bit_board`, less the sets that depend on the rules, such as initial rows and promotion ranks.

## 13. Open questions

1. **Names,** to settle before the chess work: `unique` says what it guarantees but not much else; `vector_unique` or
   `difference_unique` are longer and clearer.
2. **Top and bottom padding for bitboards.** A step off the top or bottom of an unpadded bitboard falls out of the
   word, or into the bits above the span where the set is rounded up to whole blocks. The set rule covers both; whether
   `bit_board` should also clear those bits on every step, at the cost of an and, is a measurement.
3. **The reserved index** an unpadded embedding returns for a step off the board: `size()`, or a value outside the
   index range entirely.
4. **Fast conversions.** Between orientations of a board whose rows are bytes, `convert` has bit-level shortcuts: a
   byte swap flips the ranks, a bit reversal turns the board half a circle. Whether they are worth their code, and
   whether they belong in xstd-bits, is a benchmark.
