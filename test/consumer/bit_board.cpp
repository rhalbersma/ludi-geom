//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/geom/bit_board.hpp>     // squares
#include <ludi/geom/embedding.hpp>     // embedding
#include <ludi/geom/labels/labels.hpp> // labels
#include <ludi/geom/origin.hpp>        // origin
#include <ludi/geom/padded.hpp>        // padded
#include <ludi/geom/played.hpp>        // played
#include <ludi/geom/rect.hpp>          // rect
#include <ludi/geom/region.hpp>        // region

struct draughts
{
        ludi::geom::region region;
        ludi::geom::played played = ludi::geom::played::even;
        ludi::geom::origin origin = ludi::geom::origin::top_left;
        ludi::geom::labels labels = ludi::geom::labels::numeric;
};

auto main() -> int
{
        constexpr auto international = ludi::geom::embedding(draughts{ludi::geom::rect(10, 10)}, ludi::geom::padded{.right = 1});
        static_assert(ludi::geom::squares<international>().size() == 50);
        return ludi::geom::squares<international>().size() == 50 ? 0 : 1;
}
