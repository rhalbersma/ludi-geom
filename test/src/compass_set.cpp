//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <ludi/geom/compass.hpp>     // compass
#include <ludi/geom/compass_set.hpp> // compass_c, compass_set, remove_if, transform
#include <ludi/geom/dihedral.hpp>    // apply, dihedral
#include <boost/test/unit_test.hpp>  // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK
#include <algorithm>                 // equal
#include <array>                     // array
#include <type_traits>               // is_same_v

using namespace ludi::geom;

BOOST_AUTO_TEST_SUITE(CompassSet)

constexpr auto diagonals = compass_set{compass::NE, compass::SE, compass::SW, compass::NW};

// A set keeps its members in the order they were given, and numbers them by it.
BOOST_AUTO_TEST_CASE(MembersKeepTheirOrder)
{
        static_assert(diagonals.size() == 4 and diagonals[0] == compass::NE and diagonals[3] == compass::NW);
        static_assert(std::ranges::equal(diagonals, std::array{compass::NE, compass::SE, compass::SW, compass::NW}));
        static_assert(diagonals.contains(compass::SW) and not diagonals.contains(compass::N));
        static_assert(diagonals.index_of(compass::NE) == 0 and diagonals.index_of(compass::NW) == 3);
        static_assert(compass_set{}.size() == 0 and compass_set{} != diagonals);
        BOOST_CHECK(true);
}

// Removing and mapping keep the order of the members that remain.
BOOST_AUTO_TEST_CASE(RemoveIfAndTransformKeepTheOrder)
{
        constexpr auto up = remove_if(diagonals, [](compass d) -> bool {
                return d == compass::SE or d == compass::SW;
        });
        static_assert(up == compass_set{compass::NE, compass::NW});
        constexpr auto turned = transform(diagonals, [](compass d) -> compass {
                return apply(dihedral::rotate180, d);
        });
        static_assert(turned == compass_set{compass::SW, compass::NW, compass::NE, compass::SE});
        BOOST_CHECK(true);
}

// A set is a template argument, and its members constants.
namespace {

template<compass_set Ds>
constexpr auto first = compass_c<Ds[0]>{};

} // namespace

BOOST_AUTO_TEST_CASE(ASetIsATemplateArgument)
{
        static_assert(std::is_same_v<std::remove_const_t<decltype(first<diagonals>)>, compass_c<compass::NE>> and first<diagonals>() == compass::NE);
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_SUITE_END()
