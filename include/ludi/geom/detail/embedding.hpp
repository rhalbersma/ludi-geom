//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_EMBEDDING_HPP
#define LUDI_GEOM_DETAIL_EMBEDDING_HPP

#include <ludi/geom/detail/board.hpp>    // board
#include <ludi/geom/detail/compass.hpp>  // compass, compass_points
#include <ludi/geom/detail/dihedral.hpp> // apply, dihedral, inverse
#include <ludi/geom/detail/grid.hpp>     // apply, grid
#include <ludi/geom/detail/padded.hpp>   // padded
#include <ludi/geom/detail/played.hpp>   // played
#include <ludi/geom/detail/point.hpp>    // operator+, point
#include <ludi/geom/detail/rect.hpp>     // rect
#include <ludi/geom/detail/region.hpp>   // region
#include <ludi/geom/detail/vector.hpp>   // vector
#include <algorithm>                     // max, min
#include <array>                         // array
#include <cstddef>                       // ptrdiff_t, size_t
#include <limits>                        // numeric_limits
#include <optional>                      // optional
#include <ranges>                        // iota
#include <stdexcept>                     // invalid_argument, out_of_range
#include <utility>                       // to_underlying

namespace ludi::geom {

// A board placed in a padded grid, numbered rank by rank from the grid's bottom left, answering in the board's frame.
struct embedding
{
        ludi::geom::region region;
        ludi::geom::played played        = ludi::geom::played::all;
        ludi::geom::padded padded        = {};
        ludi::geom::dihedral orientation = ludi::geom::dihedral::identity;
        ludi::geom::rect placed; // the board's bounds under the orientation, kept so that no lookup turns them again

        // A board's squares placed under the orientation, with the padding around the placed grid.
        constexpr embedding(ludi::geom::region r, ludi::geom::played p, ludi::geom::padded pad, ludi::geom::dihedral d = ludi::geom::dihedral::identity)
                : region(r)
                , played(p)
                , padded(pad)
                , orientation(d)
                , placed(apply(d, r.bounding_rect()))
        {
                if (not has_uniform_strides(width(), oriented_played())) {
                        throw std::invalid_argument("a chequer's padded width is odd, so that every rank has the same strides");
                }
        }

        // A board in its own orientation.
        template<board B>
        constexpr explicit embedding(B const& b, ludi::geom::padded pad = {})
                : embedding(b.region, b.played, pad)
        {}

        // Whether every rank steps by the same strides: on a chequer, only an odd padded width interleaves the ranks.
        [[nodiscard]] static constexpr auto has_uniform_strides(int padded_width, ludi::geom::played p) noexcept
                -> bool
        {
                return p == ludi::geom::played::all or padded_width % 2 != 0;
        }

        [[nodiscard]] friend auto operator==(embedding const&, embedding const&) -> bool = default;

        // The places of a padded row.
        [[nodiscard]] constexpr auto width() const noexcept
                -> int
        {
                return placed.width() + padded.left + padded.right;
        }

        // The rows of the padded grid.
        [[nodiscard]] constexpr auto height() const noexcept
                -> int
        {
                return placed.height() + padded.top + padded.bottom;
        }

        // Whether the point is one of the board's squares.
        [[nodiscard]] constexpr auto contains(point p) const noexcept
                -> bool
        {
                return region.contains(p) and detail::grid{.rect = region.bounding_rect(), .played = played}.plays(p);
        }

        // Whether the number stands for one of the board's squares.
        [[nodiscard]] constexpr auto contains(std::size_t i) const noexcept
                -> bool
        {
                return i < size() and contains((*this)[i]);
        }

        // The number of a point of the padded grid of the colour played.
        [[nodiscard]] constexpr auto operator[](point p) const noexcept
                -> std::size_t
        {
                auto const [file, rank] = offset(oriented(p));
                return place(file, rank);
        }

        // The point a number stands for, in the board's frame: off the board for padding, the cut square for a hole.
        [[nodiscard]] constexpr auto operator[](std::size_t i) const noexcept
                -> point
        {
                if (played == ludi::geom::played::all) {
                        return coordinates(i);
                }
                // An odd padded width alternates the colours along the line, so that one of the two places is played.
                auto const first = coordinates(2 * i);
                return parity(first) == std::to_underlying(played) ? first : coordinates((2 * i) + 1);
        }

        // As operator[], or std::out_of_range off the padded grid of the colour played.
        [[nodiscard]] constexpr auto at(point p) const
                -> std::size_t
        {
                auto const [file, rank] = offset(oriented(p));
                if (file < 0 or file >= width() or rank < 0 or rank >= height() or (played != ludi::geom::played::all and parity(p) != std::to_underlying(played))) {
                        throw std::out_of_range("the point is no place of the embedding's grid of the colour played");
                }
                return place(file, rank);
        }

        // As operator[], or std::out_of_range past the padded grid.
        [[nodiscard]] constexpr auto at(std::size_t i) const
                -> point
        {
                if (i >= size()) {
                        throw std::out_of_range("the index is past the embedding's grid");
                }
                return (*this)[i];
        }

        // The places of the padded grid, sentinels included.
        [[nodiscard]] constexpr auto size() const noexcept
                -> std::size_t
        {
                return place(width() - 1, height() - 1) + 1;
        }

        // The span of numbers from the lowest square's to the highest's.
        [[nodiscard]] constexpr auto valid_size() const noexcept
                -> std::size_t
        {
                auto const bounds = region.bounding_rect();
                auto first        = std::numeric_limits<std::size_t>::max();
                auto last         = 0UZ;
                for (auto const n : std::views::iota(0UZ, bounds.size())) {
                        if (auto const p = bounds[n]; contains(p)) {
                                first = std::min(first, (*this)[p]);
                                last  = std::max(last, (*this)[p]);
                        }
                }
                return last - first + 1;
        }

        // The steps to the neighbours in the board's frame: diagonal ones, and two-square orthogonal ones on a chequer.
        [[nodiscard]] constexpr auto directions() const noexcept
                -> std::array<vector, compass_points>
        {
                auto const step = played == ludi::geom::played::all ? 1 : 2;
                return {
                        {
                                {.file = 0, .rank = step},  // N
                                {.file = 1, .rank = 1},     // NE
                                {.file = step, .rank = 0},  // E
                                {.file = 1, .rank = -1},    // SE
                                {.file = 0, .rank = -step}, // S
                                {.file = -1, .rank = -1},   // SW
                                {.file = -step, .rank = 0}, // W
                                {.file = -1, .rank = 1},    // NW
                        },
                };
        }

        // How far each direction's step moves a square's number.
        [[nodiscard]] constexpr auto strides() const noexcept
                -> std::array<std::ptrdiff_t, compass_points>
        {
                auto table = std::array<std::ptrdiff_t, compass_points>{};
                for (auto const d : std::views::iota(0UZ, table.size())) {
                        auto const step = apply(orientation, directions()[d]);
                        auto const span = step.file + (step.rank * width());
                        table[d]        = played == ludi::geom::played::all ? span : span / 2;
                }
                return table;
        }

        [[nodiscard]] constexpr auto direction(compass c) const noexcept
                -> vector
        {
                return directions()[std::to_underlying(c)];
        }

        [[nodiscard]] constexpr auto stride(compass c) const noexcept
                -> std::ptrdiff_t
        {
                return strides()[std::to_underlying(c)];
        }

        // Where a point of the board's frame lies in the embedding's orientation, within the oriented bounds.
        [[nodiscard]] constexpr auto oriented(point p) const noexcept
                -> point
        {
                return apply(orientation, region.bounding_rect(), p);
        }

private:
        [[nodiscard]] constexpr auto oriented_played() const noexcept
                -> ludi::geom::played
        {
                return apply(orientation, detail::grid{.rect = region.bounding_rect(), .played = played}).played;
        }

        // The colour of a point, for points off the board as well.
        [[nodiscard]] static constexpr auto parity(point p) noexcept
                -> int
        {
                return (((p.file + p.rank) % 2) + 2) % 2;
        }

        // An oriented point as the file and rank of its place in the padded grid.
        [[nodiscard]] constexpr auto offset(point oriented_point) const noexcept
                -> point
        {
                auto const corner = placed.offset;
                return {.file = oriented_point.file - corner.file + padded.left, .rank = oriented_point.rank - corner.rank + padded.bottom};
        }

        // The board-frame point of the place at this position along the padded grid's line.
        [[nodiscard]] constexpr auto coordinates(std::size_t linear) const noexcept
                -> point
        {
                auto const w      = static_cast<std::size_t>(width());
                auto const corner = placed.offset;
                auto const spot   = point{.file = corner.file + static_cast<int>(linear % w) - padded.left, .rank = corner.rank + static_cast<int>(linear / w) - padded.bottom};
                return apply(inverse(orientation), placed, spot);
        }

        // The number of a place of the padded grid, which a chequer halves, its played places all of one parity.
        [[nodiscard]] constexpr auto place(int file, int rank) const noexcept
                -> std::size_t
        {
                auto const linear = static_cast<std::size_t>(file) + (static_cast<std::size_t>(rank) * static_cast<std::size_t>(width()));
                return played == ludi::geom::played::all ? linear : linear / 2;
        }
};

// The board in the orientation, among the eight, whose uniform strides span the fewest numbers.
template<board B>
[[nodiscard]] constexpr auto least(B const& b, padded pad = {})
        -> embedding
{
        // The four that keep ranks as rows come first, so that a tie never transposes the board.
        constexpr auto candidates = std::array{dihedral::identity, dihedral::rotate180, dihedral::mirror_vertical, dihedral::mirror_horizontal, dihedral::mirror_diagonal, dihedral::mirror_antidiagonal, dihedral::rotate90, dihedral::rotate270};
        auto const bounds         = b.region.bounding_rect();
        auto best                 = std::optional<embedding>{};
        for (auto const d : candidates) {
                auto const grid = apply(d, detail::grid{.rect = bounds, .played = b.played});
                if (not embedding::has_uniform_strides(grid.rect.width() + pad.left + pad.right, grid.played)) {
                        continue;
                }
                if (auto const e = embedding(b.region, b.played, pad, d); not best or e.valid_size() < best->valid_size()) {
                        best = e;
                }
        }
        if (not best) {
                throw std::invalid_argument("no orientation gives the chequer an odd padded width");
        }
        return *best;
}

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_EMBEDDING_HPP
