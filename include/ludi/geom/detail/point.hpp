//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_POINT_HPP
#define LUDI_GEOM_DETAIL_POINT_HPP

#include <ludi/geom/detail/vector.hpp> // vector

namespace ludi::geom {

// A file and a rank on the canonical grid: files left to right and ranks bottom to top, from 0 at a1.
struct point
{
        int file = 0;
        int rank = 0;

        [[nodiscard]] friend auto operator==(point const&, point const&) -> bool = default;
};

[[nodiscard]] constexpr auto operator+(point p, vector v) noexcept
        -> point
{
        return {.file = p.file + v.file, .rank = p.rank + v.rank};
}

[[nodiscard]] constexpr auto operator-(point p, vector v) noexcept
        -> point
{
        return {.file = p.file - v.file, .rank = p.rank - v.rank};
}

[[nodiscard]] constexpr auto operator-(point lhs, point rhs) noexcept
        -> vector
{
        return {.file = lhs.file - rhs.file, .rank = lhs.rank - rhs.rank};
}

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_POINT_HPP
