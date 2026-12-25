//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_BIT_BOARD_FORMAT_HPP
#define LUDI_GEOM_BIT_BOARD_FORMAT_HPP

#include <ludi/geom/bit_board.hpp>        // bit_board_type
#include <ludi/geom/detail/bit_board.hpp> // embedding_of
#include <ludi/geom/detail/index.hpp>     // index
#include <ludi/geom/detail/rect.hpp>      // rect
#include <ludi/geom/detail/square.hpp>    // square
#include <algorithm>                      // max, min
#include <cstddef>                        // size_t
#include <format>                         // format_error, format_to, formatter
#include <ranges>                         // iota
#include <vector>                         // vector

// A bit board renders rank by rank from the top, as its board does: a member as X, another square of the board as a
// dot, and a blank where the board plays none. A member off the board, as a step leaves in the padding, shows too: the
// picture widens to take it in.
template<ludi::geom::bit_board_type B>
// NOLINTNEXTLINE(bugprone-std-namespace-modification): permitted by [namespace.std]/2, as for a board
struct std::formatter<B>
{
        constexpr auto parse(auto& ctx)
        {
                auto it = ctx.begin();
                if (it != ctx.end() and *it != '}') {
                        throw std::format_error("a bit board takes no format spec");
                }
                return it;
        }

        auto format(B const& b, auto& ctx) const
        {
                constexpr auto E = ludi::geom::detail::embedding_of<B>;

                auto bounds = E.region.bounding_rect();
                for (ludi::geom::index<E> const i : b) {
                        auto const sq    = static_cast<ludi::geom::square>(i);
                        auto const last  = bounds.offset + bounds.extent;
                        auto const first = ludi::geom::square{.file = std::min(bounds.offset.file, sq.file), .rank = std::min(bounds.offset.rank, sq.rank)};
                        auto const past  = ludi::geom::square{.file = std::max(last.file, sq.file + 1), .rank = std::max(last.rank, sq.rank + 1)};
                        bounds           = ludi::geom::rect(first, past - first);
                }

                auto cells = std::vector<char>(bounds.size(), ' ');
                for (auto const n : std::views::iota(0UZ, bounds.size())) {
                        if (E.contains(bounds[n])) {
                                cells[n] = '.';
                        }
                }
                for (ludi::geom::index<E> const i : b) {
                        cells[bounds.index(static_cast<ludi::geom::square>(i))] = 'X';
                }

                auto const width  = static_cast<std::size_t>(bounds.width());
                auto const height = static_cast<std::size_t>(bounds.height());
                for (auto rank = height - 1UZ; rank < height; --rank) {
                        for (auto const file : std::views::iota(0UZ, width)) {
                                std::format_to(ctx.out(), "{:>2}", cells[file + (rank * width)]);
                        }
                        std::format_to(ctx.out(), "\n");
                }
                return ctx.out();
        }
};

#endif // LUDI_GEOM_BIT_BOARD_FORMAT_HPP
