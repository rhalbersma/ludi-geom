//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef GAMES_OTHELLO_HPP
#define GAMES_OTHELLO_HPP

#include <ludi/geom/board.hpp>         // board
#include <ludi/geom/labels/labels.hpp> // labels
#include <ludi/geom/origin.hpp>        // origin
#include <ludi/geom/played.hpp>        // played
#include <ludi/geom/rect.hpp>          // rect
#include <ludi/geom/region.hpp>        // region

namespace games::othello {

using ludi::geom::rect;

// Othello plays every square and counts and names them by column from the left and row from the top.
struct board
{
        ludi::geom::region region;
        ludi::geom::played played = ludi::geom::played::all;
        ludi::geom::origin origin = ludi::geom::origin::top_left;
        ludi::geom::labels labels = ludi::geom::labels::othello;

        [[nodiscard]] friend auto operator==(board const&, board const&) -> bool = default;
};

static_assert(ludi::geom::board<board>);

inline constexpr auto standard = board{rect(8, 8)};

} // namespace games::othello

#endif // GAMES_OTHELLO_HPP
