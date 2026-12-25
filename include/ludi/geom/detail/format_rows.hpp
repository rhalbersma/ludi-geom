//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_FORMAT_ROWS_HPP
#define LUDI_GEOM_DETAIL_FORMAT_ROWS_HPP

#include <ludi/geom/detail/rect.hpp> // rect
#include <cstddef>                   // size_t
#include <format>                    // format_to
#include <ranges>                    // iota

namespace ludi::geom::detail {

// Writes a rect rank by rank from the top, a line to a rank: the layout is the caller's rect, and what stands at each of
// its points is the caller's cell, right-aligned over width characters.
[[nodiscard]] auto format_rows(auto out, rect const& bounds, int width, auto cell)
{
        auto const files = static_cast<std::size_t>(bounds.width());
        auto const ranks = static_cast<std::size_t>(bounds.height());
        for (auto rank = ranks - 1UZ; rank < ranks; --rank) {
                for (auto const file : std::views::iota(0UZ, files)) {
                        out = std::format_to(out, "{:>{}}", cell(bounds[(rank * files) + file]), width);
                }
                out = std::format_to(out, "\n");
        }
        return out;
}

} // namespace ludi::geom::detail

#endif // LUDI_GEOM_DETAIL_FORMAT_ROWS_HPP
