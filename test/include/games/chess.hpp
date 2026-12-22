//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef GAMES_CHESS_HPP
#define GAMES_CHESS_HPP

#include <ludi/geom/board.hpp>         // board
#include <ludi/geom/embedding.hpp>     // embedding
#include <ludi/geom/labels/labels.hpp> // labels
#include <ludi/geom/origin.hpp>        // origin
#include <ludi/geom/played.hpp>        // played
#include <ludi/geom/rect.hpp>          // rect
#include <ludi/geom/region.hpp>        // region

namespace games::chess {

using ludi::geom::rect;

// Chess plays every square and names its squares from a1.
struct board
{
        ludi::geom::region region;
        ludi::geom::played played = ludi::geom::played::all;
        ludi::geom::origin origin = ludi::geom::origin::bottom_left;
        ludi::geom::labels labels = ludi::geom::labels::algebraic;

        [[nodiscard]] friend auto operator==(board const&, board const&) -> bool = default;
};

static_assert(ludi::geom::board<board>);

inline constexpr auto standard   = board{rect(8, 8)};
inline constexpr auto capablanca = board{rect(10, 8)};
inline constexpr auto grand      = board{rect(10, 10)};

// The embeddings engines put the board in, named by their width and height; 16x8 is 0x88.
inline constexpr auto embedded_8x8      = ludi::geom::embedding(standard);
inline constexpr auto embedded_10x12    = ludi::geom::embedding(standard, ludi::geom::padded{.top = 2, .right = 1, .bottom = 2, .left = 1});
inline constexpr auto embedded_16x8     = ludi::geom::embedding(standard, ludi::geom::padded{.right = 8});
inline constexpr auto embedded_15x12_33 = ludi::geom::embedding(standard, ludi::geom::padded{.top = 2, .right = 4, .bottom = 2, .left = 3});
inline constexpr auto embedded_15x12_34 = ludi::geom::embedding(standard, ludi::geom::padded{.top = 2, .right = 3, .bottom = 2, .left = 4});
inline constexpr auto embedded_15x15    = ludi::geom::embedding(standard, ludi::geom::padded{.top = 4, .right = 4, .bottom = 3, .left = 3});
inline constexpr auto embedded_16x12    = ludi::geom::embedding(standard, ludi::geom::padded{.top = 2, .right = 4, .bottom = 2, .left = 4});
inline constexpr auto embedded_16x16    = ludi::geom::embedding(standard, ludi::geom::padded{.top = 4, .right = 4, .bottom = 4, .left = 4});

static_assert(embedded_8x8.width() == 8 and embedded_8x8.height() == 8);
static_assert(embedded_10x12.width() == 10 and embedded_10x12.height() == 12);
static_assert(embedded_16x8.width() == 16 and embedded_16x8.height() == 8);
static_assert(embedded_15x12_33.width() == 15 and embedded_15x12_33.height() == 12);
static_assert(embedded_15x12_34.width() == 15 and embedded_15x12_34.height() == 12);
static_assert(embedded_15x15.width() == 15 and embedded_15x15.height() == 15);
static_assert(embedded_16x12.width() == 16 and embedded_16x12.height() == 12);
static_assert(embedded_16x16.width() == 16 and embedded_16x16.height() == 16);

} // namespace games::chess

#endif // GAMES_CHESS_HPP
