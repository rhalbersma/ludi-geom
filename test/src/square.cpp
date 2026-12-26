//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <games/draughts.hpp>             // embedded_11x10, embedded_13x10
#include <games/stratego.hpp>             // classic
#include <ludi/geom/embedding.hpp>        // embedding
#include <ludi/geom/labels/algebraic.hpp> // from_algebraic
#include <ludi/geom/padded.hpp>           // padded
#include <ludi/geom/point.hpp>            // point
#include <ludi/geom/square.hpp>           // square
#include <boost/hash2/fnv1a.hpp>          // fnv1a_64
#include <boost/hash2/hash_append.hpp>    // hash_append
#include <boost/test/unit_test.hpp>       // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK
#include <concepts>                       // convertible_to, regular, same_as
#include <cstddef>                        // size_t
#include <cstdint>                        // uint16_t, uint32_t, uint8_t
#include <limits>                         // numeric_limits
#include <ranges>                         // iota

using namespace ludi::geom;
using namespace games;

BOOST_AUTO_TEST_SUITE(Square)

constexpr auto e11        = draughts::embedded_11x10;
constexpr auto e13        = draughts::embedded_13x10;
constexpr auto stratego_e = embedding(stratego::classic, padded{.right = 1});

// Each embedding has its own square type, which no number or point converts to by accident.
static_assert(std::regular<square<e11>> and std::totally_ordered<square<e11>>);
static_assert(not std::convertible_to<square<e11>, square<e13>> and not std::convertible_to<std::size_t, square<e11>> and not std::convertible_to<point, square<e11>>);
static_assert(not std::convertible_to<square<e11>, std::size_t> and not std::convertible_to<square<e11>, point>);

BOOST_AUTO_TEST_CASE(PointsAndSquaresConvertOnPurpose)
{
        constexpr auto a1 = from_algebraic("a1");
        static_assert(static_cast<std::size_t>(square<e11>(a1)) == e11[a1]);
        static_assert(static_cast<point>(square<e11>(a1)) == a1);
        for (auto const n : std::views::iota(0UZ, e11.size())) {
                BOOST_CHECK(square<e11>(static_cast<point>(square<e11>(n))) == square<e11>(n));
        }
}

// A square takes no more room than its grid's places need.
static_assert(sizeof(square<e11>) == 1 and sizeof(square<stratego_e>) == 1);
static_assert(std::same_as<detail::uint_below<256>, std::uint8_t> and std::same_as<detail::uint_below<257>, std::uint16_t>);
static_assert(std::same_as<detail::uint_below<65537>, std::uint32_t>);
// The widest grid a size_t counts needs a size_t: 64 bits on most targets, 32 on wasm32.
static_assert(sizeof(detail::uint_below<std::numeric_limits<std::size_t>::max()>) == sizeof(std::size_t));

BOOST_AUTO_TEST_CASE(SquaresOrderAsTheirNumbers)
{
        static_assert(square<e11>(2UZ) < square<e11>(3UZ) and square<e11>() == square<e11>(0UZ));
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(ALakesSquareNamesTheLake)
{
        constexpr auto e    = embedding(stratego::classic, padded{.right = 1});
        constexpr auto lake = from_algebraic("c5");
        static_assert(static_cast<point>(square<e>(lake)) == lake and not e.contains(static_cast<std::size_t>(square<e>(lake))));
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(ASquareHashesAsItsNumber)
{
        auto const hash = [](auto const& v) {
                auto h = boost::hash2::fnv1a_64();
                boost::hash2::hash_append(h, {}, v);
                return h.result();
        };
        BOOST_CHECK(hash(square<e11>(3UZ)) == hash(std::uint8_t{3}));
        BOOST_CHECK(hash(square<e11>(3UZ)) != hash(square<e11>(4UZ)));
}

BOOST_AUTO_TEST_SUITE_END()
