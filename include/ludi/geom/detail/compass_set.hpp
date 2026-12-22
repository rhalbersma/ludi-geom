//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_COMPASS_SET_HPP
#define LUDI_GEOM_DETAIL_COMPASS_SET_HPP

#include <ludi/geom/detail/compass.hpp> // compass, compass_points
#include <algorithm>                    // contains, copy_if, find, transform
#include <array>                        // array
#include <cassert>                      // assert
#include <cstddef>                      // ptrdiff_t, size_t
#include <initializer_list>             // initializer_list
#include <iterator>                     // back_inserter
#include <type_traits>                  // integral_constant

namespace ludi::geom {

// A compass point as a type, so that a function handed one keeps it a constant.
template<compass D>
using compass_c = std::integral_constant<compass, D>;

// Distinct compass points in the order a generator visits them, structural so that a constant set is a template argument.
struct compass_set
{
        using value_type = compass;

        std::array<compass, compass_points> elems{};
        std::size_t count = 0;

        compass_set() = default;

        constexpr compass_set(std::initializer_list<compass> ilist) noexcept
        {
                for (auto const d : ilist) {
                        push_back(d);
                }
        }

        constexpr auto push_back(compass const d) noexcept
                -> void
        {
                assert(count < compass_points);
                assert(not contains(d));
                elems[count++] = d;
        }

        [[nodiscard]] constexpr auto size() const noexcept
                -> std::size_t
        {
                return count;
        }

        [[nodiscard]] constexpr auto operator[](std::size_t const n) const noexcept
                -> compass
        {
                assert(n < count);
                return elems[n];
        }

        [[nodiscard]] constexpr auto begin() const noexcept
        {
                return elems.begin();
        }

        [[nodiscard]] constexpr auto end() const noexcept
        {
                return elems.begin() + static_cast<std::ptrdiff_t>(count);
        }

        [[nodiscard]] constexpr auto contains(compass const d) const noexcept
                -> bool
        {
                return std::ranges::contains(*this, d);
        }

        // The position of a member, which indexes the tables built over the set.
        [[nodiscard]] constexpr auto index_of(compass const d) const noexcept
                -> std::size_t
        {
                assert(contains(d));
                return static_cast<std::size_t>(std::ranges::find(*this, d) - begin());
        }

        [[nodiscard]] friend auto operator==(compass_set const&, compass_set const&) -> bool = default;
};

// The members a predicate does not remove, in their order.
[[nodiscard]] constexpr auto remove_if(compass_set const& ds, auto pred)
        -> compass_set
{
        auto result = compass_set{};
        std::ranges::copy_if(ds, std::back_inserter(result), [&](compass d) -> bool {
                return not pred(d);
        });
        return result;
}

// Each member mapped by a function, in their order; the images must be distinct.
[[nodiscard]] constexpr auto transform(compass_set const& ds, auto fun)
        -> compass_set
{
        auto result = compass_set{};
        std::ranges::transform(ds, std::back_inserter(result), fun);
        return result;
}

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_COMPASS_SET_HPP
