//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_LABELS_NUMERIC_HPP
#define LUDI_GEOM_DETAIL_LABELS_NUMERIC_HPP

#include <ludi/geom/detail/board.hpp>    // board, contains
#include <ludi/geom/detail/dihedral.hpp> // apply, inverse
#include <ludi/geom/detail/grid.hpp>     // apply, grid
#include <ludi/geom/detail/origin.hpp>   // to_dihedral
#include <ludi/geom/detail/point.hpp>    // point
#include <cstddef>                       // size_t
#include <stdexcept>                     // invalid_argument, out_of_range

namespace ludi::geom {

// The square a number names, counted from 1 at the board's origin over its bounding rect, lakes included.
template<board B>
[[nodiscard]] constexpr auto from_numeric(B const& b, std::size_t number)
        -> point
{
        auto const d       = to_dihedral(b.origin);
        auto const counted = apply(d, detail::grid{.rect = b.region.bounding_rect(), .played = b.played});
        if (number < 1 or counted.size() < number) {
                throw std::out_of_range("a board numbers its played squares from 1");
        }
        auto const p = apply(inverse(d), counted.rect, counted[number - 1]);
        if (not contains(b, p)) {
                throw std::out_of_range("a number names a square the board plays on, not a lake");
        }
        return p;
}

// The square's number, counted from 1 at the board's origin over its bounding rect, lakes included.
template<board B>
[[nodiscard]] constexpr auto to_numeric(B const& b, point p)
        -> std::size_t
{
        if (not contains(b, p)) {
                throw std::invalid_argument("a board numbers only the squares it plays on");
        }
        auto const d      = to_dihedral(b.origin);
        auto const bounds = b.region.bounding_rect();
        return apply(d, detail::grid{.rect = bounds, .played = b.played}).index(apply(d, bounds, p)) + 1;
}

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_LABELS_NUMERIC_HPP
