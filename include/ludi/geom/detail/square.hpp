//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_SQUARE_HPP
#define LUDI_GEOM_DETAIL_SQUARE_HPP

#include <ludi/geom/detail/embedding.hpp> // embedding
#include <ludi/geom/detail/point.hpp>     // point
#include <compare>                        // strong_ordering
#include <cstddef>                        // size_t
#include <cstdint>                        // uint16_t, uint32_t, uint64_t, uint8_t
#include <limits>                         // numeric_limits
#include <type_traits>                    // conditional_t

// Boost.Hash2's tag, declared rather than included, so that a hook for it adds no dependency.
namespace boost::hash2 {

struct hash_append_tag;

} // namespace boost::hash2

namespace ludi::geom {
namespace detail {

// The narrowest unsigned type that holds every number below N.
template<std::size_t N>
using uint_below = std::conditional_t<
        N - 1 <= std::numeric_limits<std::uint8_t>::max(), std::uint8_t,
        std::conditional_t<N - 1 <= std::numeric_limits<std::uint16_t>::max(), std::uint16_t, std::conditional_t<N - 1 <= std::numeric_limits<std::uint32_t>::max(), std::uint32_t, std::uint64_t>>>;

} // namespace detail

// A square of one embedding, as its number in the padded grid, so that a square of one board keys no table of another.
// A step can lead to a place that is no square of the board, in the padding or a hole.
template<embedding E>
class square
{
        // As narrow as the grid allows, so that a game stores its moves' squares in a byte each.
        detail::uint_below<E.size()> m_value = 0;

public:
        square() = default;

        // The square numbered n, which is less than E.size().
        constexpr explicit square(std::size_t n) noexcept
                : m_value(static_cast<detail::uint_below<E.size()>>(n))
        {}

        // The square at a point of E's padded grid of the colour played.
        constexpr explicit square(point p) noexcept
                : m_value(static_cast<detail::uint_below<E.size()>>(E[p]))
        {}

        [[nodiscard]] friend auto operator==(square, square) -> bool                  = default;
        [[nodiscard]] friend auto operator<=>(square, square) -> std::strong_ordering = default;

        [[nodiscard]] constexpr explicit operator std::size_t() const noexcept
        {
                return m_value;
        }

        // The point in the board's frame: off the board for padding, the cut square for a hole.
        [[nodiscard]] constexpr explicit operator point() const noexcept
        {
                return E[m_value];
        }

        // Hash2's hook, found by ADL: a square hashes as its number.
        template<class Provider, class Hash, class Flavor>
        friend constexpr auto tag_invoke(boost::hash2::hash_append_tag const& /* tag */, Provider const& pr, Hash& h, Flavor const& f, square const* v) noexcept
                -> void
        {
                pr.hash_append(h, f, v->m_value);
        }
};

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_SQUARE_HPP
