//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_FOLD_HPP
#define LUDI_GEOM_DETAIL_FOLD_HPP

#include <ludi/geom/detail/compass_set.hpp>       // compass_c, compass_set
#include <xstd/misc/attributes/always_inline.hpp> // XSTD_ALWAYS_INLINE
#include <cstddef>                                // size_t
#include <type_traits>                            // common_type_t, is_same_v
#include <utility>                                // index_sequence, make_index_sequence

namespace ludi::geom {
namespace detail {

template<compass_set Ds, std::size_t... N>
[[XSTD_ALWAYS_INLINE]] constexpr auto for_each(auto& fun, std::index_sequence<N...>)
        -> void
{
        (fun(compass_c<Ds[N]>{}), ...);
}

template<compass_set Ds, std::size_t... N>
[[XSTD_ALWAYS_INLINE, nodiscard]] constexpr auto any_of(auto& pred, std::index_sequence<N...>)
        -> bool
{
        return (false or ... or pred(compass_c<Ds[N]>{}));
}

template<compass_set Ds, std::size_t... N>
[[XSTD_ALWAYS_INLINE, nodiscard]] constexpr auto fold_or(auto& fun, std::index_sequence<N...>)
{
        using answer = std::common_type_t<decltype(fun(compass_c<Ds[N]>{}))...>;
        if constexpr (std::is_same_v<answer, bool>) {
                // Each call runs before the or that would skip it.
                auto result = false;
                ((result = fun(compass_c<Ds[N]>{}) or result), ...);
                return result;
        } else {
                return static_cast<answer>((... | fun(compass_c<Ds[N]>{})));
        }
}

} // namespace detail

// Forced inline, the unrolled calls see each compass point as a constant: called out of line, dctl's perft runs up to
// 20% slower under GCC 15.

// Calls a function once per member of a constant set, in order, handing each as a compass_c.
template<compass_set Ds>
[[XSTD_ALWAYS_INLINE]] constexpr auto for_each(auto fun)
        -> void
{
        detail::for_each<Ds>(fun, std::make_index_sequence<Ds.size()>{});
}

// Whether a predicate holds for some member of a constant set, stopping at the first that does.
template<compass_set Ds>
[[XSTD_ALWAYS_INLINE, nodiscard]] constexpr auto any_of(auto pred)
        -> bool
{
        return detail::any_of<Ds>(pred, std::make_index_sequence<Ds.size()>{});
}

// Every member's answer joined with or, calling the function for each: a union where the answers are sets.
template<compass_set Ds>
[[XSTD_ALWAYS_INLINE, nodiscard]] constexpr auto fold_or(auto fun)
{
        return detail::fold_or<Ds>(fun, std::make_index_sequence<Ds.size()>{});
}

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_FOLD_HPP
