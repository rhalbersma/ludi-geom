//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_LABELLED_HPP
#define LUDI_GEOM_DETAIL_LABELLED_HPP

#include <ludi/geom/detail/board.hpp> // board
#include <ludi/geom/detail/point.hpp> // point

namespace ludi::geom {

// A point with the board that names it, for formatting in the board's labels.
template<board B>
struct labelled
{
        B board;
        ludi::geom::point point;
};

// MSVC deduces no class template argument from an aggregate's members.
template<board B>
labelled(B, point) -> labelled<B>;

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_LABELLED_HPP
