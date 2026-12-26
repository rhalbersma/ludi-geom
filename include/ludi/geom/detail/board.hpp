//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_BOARD_HPP
#define LUDI_GEOM_DETAIL_BOARD_HPP

#include <ludi/geom/detail/grid.hpp>          // grid
#include <ludi/geom/detail/labels/labels.hpp> // labels
#include <ludi/geom/detail/origin.hpp>        // origin
#include <ludi/geom/detail/played.hpp>        // played
#include <ludi/geom/detail/point.hpp>         // point
#include <ludi/geom/detail/region.hpp>        // region
#include <concepts>                           // same_as
#include <cstddef>                            // size_t
#include <ranges>                             // iota
#include <stdexcept>                          // out_of_range

namespace ludi::geom {

// A board as a game defines it: its squares, the colour it plays, where its numbers start, and its labels.
template<class B>
concept board = requires (B const& b) {
        { b.region } -> std::same_as<region const&>;
        { b.played } -> std::same_as<played const&>;
        { b.origin } -> std::same_as<origin const&>;
        { b.labels } -> std::same_as<labels const&>;
};

// Whether the board plays on the point: its region holds it, and it has the colour played.
template<board B>
[[nodiscard]] constexpr auto contains(B const& b, point p) noexcept
        -> bool
{
        return b.region.contains(p) and detail::grid{.rect = b.region.bounding_rect(), .played = b.played}.plays(p);
}

// The number of squares the board plays on.
template<board B>
[[nodiscard]] constexpr auto size(B const& b) noexcept
        -> std::size_t
{
        auto const bounds = b.region.bounding_rect();
        auto count        = 0UZ;
        for (auto const n : std::views::iota(0UZ, bounds.size())) {
                count += contains(b, bounds[n]) ? 1UZ : 0UZ;
        }
        return count;
}

// The squares the board plays on before this one, rank by rank from the bottom left.
template<board B>
[[nodiscard]] constexpr auto ordinal(B const& b, point p) noexcept
        -> std::size_t
{
        auto const bounds = b.region.bounding_rect();
        auto count        = 0UZ;
        for (auto const n : std::views::iota(0UZ, bounds.index(p))) {
                count += contains(b, bounds[n]) ? 1UZ : 0UZ;
        }
        return count;
}

// The square the board plays on with n such squares before it.
template<board B>
[[nodiscard]] constexpr auto at(B const& b, std::size_t n)
        -> point
{
        auto const bounds = b.region.bounding_rect();
        for (auto const k : std::views::iota(0UZ, bounds.size())) {
                if (auto const p = bounds[k]; contains(b, p) and n-- == 0) {
                        return p;
                }
        }
        throw std::out_of_range("a board plays on fewer squares than that");
}

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_BOARD_HPP
