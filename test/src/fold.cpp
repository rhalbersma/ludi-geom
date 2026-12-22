//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/geom/compass.hpp>     // compass
#include <ludi/geom/compass_set.hpp> // compass_set
#include <ludi/geom/fold.hpp>        // any_of, fold_or, for_each
#include <boost/test/unit_test.hpp>  // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK
#include <utility>                   // to_underlying

using namespace ludi::geom;

BOOST_AUTO_TEST_SUITE(Fold)

constexpr auto diagonals = compass_set{compass::NE, compass::SE, compass::SW, compass::NW};

namespace {

// The bit of a compass point.
[[nodiscard]] constexpr auto bit(compass d) noexcept
        -> unsigned
{
        return 1U << std::to_underlying(d);
}

} // namespace

// Each member is visited once, in order, as a constant.
BOOST_AUTO_TEST_CASE(ForEachVisitsEveryMemberInOrder)
{
        static_assert([] -> int {
                auto order = 0;
                for_each<diagonals>([&](auto d) -> void {
                        order = (order * 10) + static_cast<int>(std::to_underlying(d())) + 1;
                });
                return order;
        }() == 2468);
        BOOST_CHECK(true);
}

// any_of stops at the first member that holds; fold_or calls every member.
BOOST_AUTO_TEST_CASE(AnyOfStopsAndFoldOrDoesNot)
{
        static_assert([] -> bool {
                auto calls       = 0;
                auto const found = any_of<diagonals>([&](auto d) -> bool {
                        ++calls;
                        return d() == compass::SE;
                });
                return found and calls == 2;
        }());
        static_assert([] -> bool {
                auto calls       = 0;
                auto const found = fold_or<diagonals>([&](auto d) -> bool {
                        ++calls;
                        return d() == compass::SE;
                });
                return found and calls == 4;
        }());
        static_assert(not any_of<compass_set{}>([](auto) -> bool { return true; }));
        BOOST_CHECK(true);
}

// Where the answers are sets, fold_or is their union.
BOOST_AUTO_TEST_CASE(FoldOrUnitesSets)
{
        static_assert(fold_or<diagonals>([](auto d) -> unsigned { return bit(d()); }) == 0b1010'1010);
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_SUITE_END()
