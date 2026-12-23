//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <games/draughts.hpp>             // embedded_11x10, embedded_13x10
#include <games/stratego.hpp>             // classic
#include <ludi/geom/embedding.hpp>        // embedding
#include <ludi/geom/index.hpp>            // index
#include <ludi/geom/labels/algebraic.hpp> // from_algebraic
#include <ludi/geom/padded.hpp>           // padded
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

BOOST_AUTO_TEST_SUITE(Index)

constexpr auto e11        = draughts::embedded_11x10;
constexpr auto e13        = draughts::embedded_13x10;
constexpr auto stratego_e = embedding(stratego::classic, padded{.right = 1});

// Each embedding has its own index type, which no number or square converts to by accident.
static_assert(std::regular<ludi::geom::index<e11>> and std::totally_ordered<ludi::geom::index<e11>>);
static_assert(not std::convertible_to<ludi::geom::index<e11>, ludi::geom::index<e13>> and not std::convertible_to<std::size_t, ludi::geom::index<e11>> and not std::convertible_to<square, ludi::geom::index<e11>>);
static_assert(not std::convertible_to<ludi::geom::index<e11>, std::size_t> and not std::convertible_to<ludi::geom::index<e11>, square>);

BOOST_AUTO_TEST_CASE(SquaresAndIndicesConvertOnPurpose)
{
        constexpr auto a1 = from_algebraic("a1");
        static_assert(static_cast<std::size_t>(ludi::geom::index<e11>(a1)) == e11[a1]);
        static_assert(static_cast<square>(ludi::geom::index<e11>(a1)) == a1);
        for (auto const n : std::views::iota(0UZ, e11.size())) {
                BOOST_CHECK(ludi::geom::index<e11>(static_cast<square>(ludi::geom::index<e11>(n))) == ludi::geom::index<e11>(n));
        }
}

// An index takes no more room than its grid's places need.
static_assert(sizeof(ludi::geom::index<e11>) == 1 and sizeof(ludi::geom::index<stratego_e>) == 1);
static_assert(std::same_as<detail::uint_below<256>, std::uint8_t> and std::same_as<detail::uint_below<257>, std::uint16_t>);
static_assert(std::same_as<detail::uint_below<65537>, std::uint32_t>);
// The widest grid a size_t counts needs a size_t: 64 bits on most targets, 32 on wasm32.
static_assert(sizeof(detail::uint_below<std::numeric_limits<std::size_t>::max()>) == sizeof(std::size_t));

BOOST_AUTO_TEST_CASE(IndicesOrderAsTheirNumbers)
{
        static_assert(ludi::geom::index<e11>(2UZ) < ludi::geom::index<e11>(3UZ) and ludi::geom::index<e11>() == ludi::geom::index<e11>(0UZ));
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(ALakesIndexNamesTheLake)
{
        constexpr auto e    = embedding(stratego::classic, padded{.right = 1});
        constexpr auto lake = from_algebraic("c5");
        static_assert(static_cast<square>(ludi::geom::index<e>(lake)) == lake and not e.contains(static_cast<std::size_t>(ludi::geom::index<e>(lake))));
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(AnIndexHashesAsItsNumber)
{
        auto const hash = [](auto const& v) {
                auto h = boost::hash2::fnv1a_64();
                boost::hash2::hash_append(h, {}, v);
                return h.result();
        };
        BOOST_CHECK(hash(ludi::geom::index<e11>(3UZ)) == hash(std::uint8_t{3}));
        BOOST_CHECK(hash(ludi::geom::index<e11>(3UZ)) != hash(ludi::geom::index<e11>(4UZ)));
}

BOOST_AUTO_TEST_SUITE_END()
