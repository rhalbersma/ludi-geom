//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_BIT_BOARD_FORMAT_HPP
#define LUDI_GEOM_BIT_BOARD_FORMAT_HPP

#include <ludi/geom/bit_board.hpp>                // bit_board
#include <ludi/geom/detail/bit_board/overlay.hpp> // layer, overlay
#include <ludi/geom/detail/embedding.hpp>         // embedding
#include <ludi/geom/detail/format_rows.hpp>       // format_rows
#include <ludi/geom/detail/point.hpp>             // point
#include <ludi/geom/detail/rect.hpp>              // rect
#include <algorithm>                              // find, max, min
#include <cstddef>                                // size_t
#include <format>                                 // format_error, formatter

// An overlay renders rank by rank from the top, as its board does: a member as its layer's symbol, another square of the
// board as a dot, and a blank where the board plays none. A member off the board, as a step leaves in the padding, shows
// too: the picture widens to take it in.
template<ludi::geom::embedding E, std::size_t N>
// NOLINTNEXTLINE(bugprone-std-namespace-modification): permitted by [namespace.std]/2, as for a board
struct std::formatter<ludi::geom::overlay<E, N>>
{
        constexpr auto parse(auto& ctx)
        {
                auto it = ctx.begin();
                if (it != ctx.end() and *it != '}') {
                        throw std::format_error("bit boards take no format spec");
                }
                return it;
        }

        auto format(ludi::geom::overlay<E, N> const& layers, auto& ctx) const
        {
                auto const members = layers.squares();
                auto bounds        = E.region.bounding_rect();
                for (auto const sq : members) {
                        auto const p     = static_cast<ludi::geom::point>(sq);
                        auto const last  = bounds.offset + bounds.extent;
                        auto const first = ludi::geom::point{.file = std::min(bounds.offset.file, p.file), .rank = std::min(bounds.offset.rank, p.rank)};
                        auto const past  = ludi::geom::point{.file = std::max(last.file, p.file + 1), .rank = std::max(last.rank, p.rank + 1)};
                        bounds           = ludi::geom::rect(first, past - first);
                }
                return ludi::geom::detail::format_rows(ctx.out(), bounds, 2, [&](ludi::geom::point p) -> char {
                        auto const it = std::ranges::find(members, p, [](auto sq) -> ludi::geom::point { return static_cast<ludi::geom::point>(sq); });
                        if (it != members.end()) {
                                return layers[*it];
                        }
                        return E.contains(p) ? '.' : ' ';
                });
        }
};

// A bit board renders as an overlay of itself alone, a member as X.
template<ludi::geom::embedding E>
// NOLINTNEXTLINE(bugprone-std-namespace-modification): permitted by [namespace.std]/2, as for a board
struct std::formatter<ludi::geom::bit_board<E>> : std::formatter<ludi::geom::overlay<E, 1>>
{
        auto format(ludi::geom::bit_board<E> const& bb, auto& ctx) const
        {
                return std::formatter<ludi::geom::overlay<E, 1>>::format(ludi::geom::overlay(ludi::geom::layer<E>{.squares = bb, .symbol = 'X'}), ctx);
        }
};

#endif // LUDI_GEOM_BIT_BOARD_FORMAT_HPP
