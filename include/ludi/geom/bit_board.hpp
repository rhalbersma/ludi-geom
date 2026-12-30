//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_BIT_BOARD_HPP
#define LUDI_GEOM_BIT_BOARD_HPP

#include <ludi/geom/detail/bit_board.hpp>         // IWYU pragma: export; bit_board, bit_board_access, file_sets, first_index, rank_sets, ray_sets, ray_union_sets, square_set, stays, wraps
#include <ludi/geom/detail/compass.hpp>           // compass
#include <ludi/geom/detail/compass_set.hpp>       // compass_set
#include <ludi/geom/detail/embedding.hpp>         // embedding
#include <ludi/geom/detail/fold.hpp>              // fold_or
#include <ludi/geom/detail/point.hpp>             // point
#include <ludi/geom/detail/rect.hpp>              // rect
#include <ludi/geom/detail/square.hpp>            // square
#include <xstd/misc/attributes/always_inline.hpp> // XSTD_ALWAYS_INLINE
#include <concepts>                               // predicate
#include <cstddef>                                // ptrdiff_t, size_t
#include <utility>                                // to_underlying

namespace ludi::geom {

// Every square of the board.
template<embedding E>
[[nodiscard]] constexpr auto squares() noexcept
        -> bit_board<E>
{
        return detail::square_set<E>;
}

// The board's squares within a zone, such as a promotion rank or the squares a side sets up on.
template<embedding E>
[[nodiscard]] constexpr auto squares(rect zone)
        -> bit_board<E>
{
        auto bb = bit_board<E>{};
        for (auto const sq : squares<E>()) {
                if (zone.contains(static_cast<point>(sq))) {
                        bb |= sq;
                }
        }
        return bb;
}

// The board's squares on one rank, numbered as the board numbers its squares; none off the board's bounds.
template<embedding E>
[[nodiscard]] constexpr auto rank(int r) noexcept
        -> bit_board<E>
{
        auto const n = r - E.region.bounding_rect().offset.rank;
        return 0 <= n and n < E.region.bounding_rect().extent.rank ? detail::rank_sets<E>[static_cast<std::size_t>(n)] : bit_board<E>{};
}

// The board's squares on one file, numbered as the board numbers its squares; none off the board's bounds.
template<embedding E>
[[nodiscard]] constexpr auto file(int f) noexcept
        -> bit_board<E>
{
        auto const n = f - E.region.bounding_rect().offset.file;
        return 0 <= n and n < E.region.bounding_rect().extent.file ? detail::file_sets<E>[static_cast<std::size_t>(n)] : bit_board<E>{};
}

// The squares whose N steps along D leave the board.
template<embedding E, compass D, int N = 1>
[[nodiscard]] constexpr auto edge() noexcept
        -> bit_board<E>
{
        return detail::square_set<E> - detail::stays<E, D, N>;
}

// Every member N steps along D, as one shift; where the padding is too narrow for the step, the edge is masked first.
// The stride is a constexpr variable because Clang otherwise computes it on every call.
template<compass D, int N = 1, embedding E>
[[nodiscard]] constexpr auto step(bit_board<E> bb) noexcept
        -> bit_board<E>
{
        constexpr auto stride = static_cast<std::ptrdiff_t>(N) * E.stride(D);
        if constexpr (detail::wraps<E, D, N>) {
                bb &= detail::stays<E, D, N>;
        }
        return detail::bit_board_access::shift(bb, stride);
}

// The squares the generators slide to along D through empty squares, the generators included, as an occluded fill.
template<compass D, embedding E>
[[nodiscard]] constexpr auto slide(bit_board<E> gen, bit_board<E> const& empty) noexcept
        -> bit_board<E>
{
        auto flood = gen;
        while (not(gen = step<D>(gen) & empty).empty()) {
                flood |= gen;
        }
        return flood;
}

// The squares from which a hop along D passes over a member of over and lands on a member of onto. Two single steps
// rather than one double step: a board padded by one column wraps on a double step, which would need its edge masked.
template<compass D, embedding E>
[[nodiscard]] constexpr auto hop_from(bit_board<E> const& over, bit_board<E> const& onto) noexcept
        -> bit_board<E>
{
        return step<D, -1>(over & step<D, -1>(onto));
}

// The members of over that a hop along D passes over to land on a member of onto.
template<compass D, embedding E>
[[nodiscard]] constexpr auto hop_over(bit_board<E> const& over, bit_board<E> const& onto) noexcept
        -> bit_board<E>
{
        return over & step<D, -1>(onto);
}

// The squares a slider passes along D from a square of the board, on an empty board.
template<compass D, embedding E>
[[nodiscard]] constexpr auto ray(square<E> sq) noexcept
        -> bit_board<E> const&
{
        return detail::ray_sets<E>[std::to_underlying(D)][static_cast<std::size_t>(sq) - detail::first_index<E>];
}

// The nearest member along D, of a set that is not empty.
template<compass D, embedding E>
[[nodiscard]] constexpr auto nearest(bit_board<E> const& bb) noexcept
        -> square<E>
{
        constexpr auto is_ascending = E.stride(D) > 0;
        return is_ascending ? bb.front() : bb.back();
}

// The farthest member along D, of a set that is not empty.
template<compass D, embedding E>
[[nodiscard]] constexpr auto farthest(bit_board<E> const& bb) noexcept
        -> square<E>
{
        constexpr auto is_ascending = E.stride(D) > 0;
        return is_ascending ? bb.back() : bb.front();
}

// The squares a slider passes along every member of Ds from a square of the board, on an empty board.
template<compass_set Ds, embedding E>
[[nodiscard]] constexpr auto ray(square<E> sq) noexcept
        -> bit_board<E> const&
{
        return detail::ray_union_sets<E, Ds>[static_cast<std::size_t>(sq) - detail::first_index<E>];
}

// The squares a slider passes along every member of Ds from a square of the board up to the first on each ray that is
// not empty, that one included. The shadow a blocker casts is its own ray, which lies within the union, so one xor of
// the union with every shadow cuts all the rays at once: cheaper than cutting each ray in turn, which dctl measured.
// https://www.chessprogramming.org/Classical_Approach
template<compass_set Ds, embedding E>
[[XSTD_ALWAYS_INLINE, nodiscard]] constexpr auto ray(square<E> sq, bit_board<E> const& empty) noexcept
        -> bit_board<E>
{
        return ray<Ds>(sq) ^ fold_or<Ds>([&](auto d) -> bit_board<E> {
                       auto const blockers = ray<d()>(sq) - empty;
                       return blockers.empty() ? blockers : ray<d()>(nearest<d()>(blockers));
               });
}

// Whether pred holds for every member, asked in ascending order up to the first that it refuses.
// It walks a block at a time, which GCC compiles to faster code than std::ranges::all_of over the iterators.
template<embedding E, std::predicate<square<E>> Pred>
[[nodiscard]] constexpr auto all_of(bit_board<E> const& bb, Pred pred)
        -> bool
{
        return detail::bit_board_access::all_of(bb, pred);
}

} // namespace ludi::geom

#endif // LUDI_GEOM_BIT_BOARD_HPP
