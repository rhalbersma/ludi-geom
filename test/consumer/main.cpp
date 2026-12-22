//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/geom/board.hpp>         // board, size
#include <ludi/geom/embedding.hpp>     // embedding
#include <ludi/geom/labels/labels.hpp> // labels
#include <ludi/geom/origin.hpp>        // origin
#include <ludi/geom/played.hpp>        // played
#include <ludi/geom/rect.hpp>          // rect
#include <ludi/geom/region.hpp>        // region

struct chess
{
        ludi::geom::region region;
        ludi::geom::played played = ludi::geom::played::all;
        ludi::geom::origin origin = ludi::geom::origin::bottom_left;
        ludi::geom::labels labels = ludi::geom::labels::algebraic;
};

auto main() -> int
{
        constexpr auto standard = chess{ludi::geom::rect(8, 8)};
        static_assert(ludi::geom::board<chess>);
        static_assert(ludi::geom::size(standard) == 64);
        static_assert(ludi::geom::embedding(standard).size() == 64);
        return ludi::geom::size(standard) == 64 ? 0 : 1;
}
