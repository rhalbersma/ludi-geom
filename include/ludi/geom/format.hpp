//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_FORMAT_HPP
#define LUDI_GEOM_FORMAT_HPP

#include <ludi/geom/detail/board.hpp>       // board, contains
#include <ludi/geom/detail/embedding.hpp>   // embedding
#include <ludi/geom/detail/format_rows.hpp> // format_rows
#include <ludi/geom/detail/label.hpp>       // is_label_spec, label
#include <ludi/geom/detail/labelled.hpp>    // labelled
#include <ludi/geom/detail/point.hpp>       // point
#include <format>                           // format_error, format_to, formatter
#include <ranges>                           // iota
#include <string>                           // string, to_string
#include <utility>                          // to_underlying
#include <vector>                           // vector

// A board renders rank by rank from the top, each square it plays on as its label.
// Specializing std::formatter on a program-defined type is the only mechanism
// the standard offers for that, and [namespace.std]/2 expressly permits it.
template<ludi::geom::board B>
// NOLINTNEXTLINE(bugprone-std-namespace-modification): permitted by [namespace.std]/2, see above
struct std::formatter<B>
{
        // A letter of ludi::geom::labels; none means the board's own labels.
        char spec = '\0';

        constexpr auto parse(auto& ctx)
        {
                auto it = ctx.begin();
                if (it != ctx.end() and *it != '}') {
                        spec = *it++;
                        if (not ludi::geom::detail::is_label_spec(spec)) {
                                throw std::format_error("a board's format spec is a, b, n, o or s");
                        }
                }
                if (it != ctx.end() and *it != '}') {
                        throw std::format_error("a board's format spec is a single letter");
                }
                return it;
        }

        auto format(B const& board, auto& ctx) const
        {
                auto const letter = spec == '\0' ? std::to_underlying(board.labels) : spec;
                return ludi::geom::detail::format_rows(ctx.out(), board.region.bounding_rect(), 4, [&](ludi::geom::point p) -> std::string {
                        return contains(board, p) ? ludi::geom::detail::label(board, p, letter) : std::string();
                });
        }
};

// A square renders as its label on its board.
template<ludi::geom::board B>
// NOLINTNEXTLINE(bugprone-std-namespace-modification): permitted by [namespace.std]/2, as for a board
struct std::formatter<ludi::geom::labelled<B>>
{
        char spec = '\0';

        constexpr auto parse(auto& ctx)
        {
                auto it = ctx.begin();
                if (it != ctx.end() and *it != '}') {
                        spec = *it++;
                        if (not ludi::geom::detail::is_label_spec(spec)) {
                                throw std::format_error("a labelled square's format spec is a, b, n, o or s");
                        }
                }
                if (it != ctx.end() and *it != '}') {
                        throw std::format_error("a labelled square's format spec is a single letter");
                }
                return it;
        }

        auto format(ludi::geom::labelled<B> const& l, auto& ctx) const
        {
                return std::format_to(ctx.out(), "{}", ludi::geom::detail::label(l.board, l.point, spec == '\0' ? std::to_underlying(l.board.labels) : spec));
        }
};

// An embedding renders rank by rank from the top in its own orientation, each square as its bit.
template<>
// NOLINTNEXTLINE(bugprone-std-namespace-modification): permitted by [namespace.std]/2, as for a board
struct std::formatter<ludi::geom::embedding>
{
        constexpr auto parse(auto& ctx)
        {
                auto it = ctx.begin();
                if (it != ctx.end() and *it != '}') {
                        throw std::format_error("an embedding takes no format spec");
                }
                return it;
        }

        auto format(ludi::geom::embedding const& e, auto& ctx) const
        {
                auto const bounds = e.region.bounding_rect();
                auto const placed = e.placed;
                auto cells        = std::vector<std::string>(placed.size());
                for (auto const n : std::views::iota(0UZ, bounds.size())) {
                        if (auto const p = bounds[n]; e.contains(p)) {
                                cells[placed.index(e.oriented(p))] = std::to_string(e[p]);
                        }
                }
                return ludi::geom::detail::format_rows(ctx.out(), placed, 4, [&](ludi::geom::point p) -> std::string const& {
                        return cells[placed.index(p)];
                });
        }
};

#endif // LUDI_GEOM_FORMAT_HPP
