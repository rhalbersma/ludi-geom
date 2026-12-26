//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <games/chess.hpp>                 // embedded_8x8
#include <games/draughts.hpp>              // nano
#include <ludi/geom/bit_board.hpp>         // bit_board, ray, squares, step
#include <ludi/geom/bit_board/format.hpp>  // IWYU pragma: keep; formatter
#include <ludi/geom/bit_board/overlay.hpp> // layer
#include <ludi/geom/compass.hpp>           // compass
#include <ludi/geom/compass_set.hpp>       // compass_set
#include <ludi/geom/embedding.hpp>         // embedding
#include <ludi/geom/labels/algebraic.hpp>  // from_algebraic
#include <ludi/geom/padded.hpp>            // padded
#include <ludi/geom/rect.hpp>              // rect
#include <ludi/geom/square.hpp>            // square
#include <boost/test/unit_test.hpp>        // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK, BOOST_CHECK_EQUAL, BOOST_CHECK_THROW
#include <format>                          // format, format_error, format_parse_context, formatter, make_format_args, vformat
#include <string_view>                     // string_view

using namespace ludi::geom;
using namespace games;

BOOST_AUTO_TEST_SUITE(BitBoard)
BOOST_AUTO_TEST_SUITE(Format)

BOOST_AUTO_TEST_CASE(ABitBoardPrintsAsItsBoardFromTheTopRankDown)
{
        constexpr auto lines = compass_set{compass::N, compass::E, compass::S, compass::W};
        constexpr auto d5    = square<chess::embedded_8x8>(from_algebraic("d5"));
        BOOST_CHECK_EQUAL(
                std::format("{}", ray<lines>(d5)),
                " . . . X . . . .\n"
                " . . . X . . . .\n"
                " . . . X . . . .\n"
                " X X X . X X X X\n"
                " . . . X . . . .\n"
                " . . . X . . . .\n"
                " . . . X . . . .\n"
                " . . . X . . . .\n"
        );
}

BOOST_AUTO_TEST_CASE(SquaresTheBoardDoesNotPlayAreBlank)
{
        constexpr auto e = embedding(draughts::nano, padded{.right = 1});
        BOOST_CHECK_EQUAL(
                std::format("{}", bit_board<e>{}),
                "   .   .\n"
                " .   .  \n"
                "   .   .\n"
                " .   .  \n"
        );
}

BOOST_AUTO_TEST_CASE(AMemberInThePaddingShows)
{
        constexpr auto e = embedding(draughts::nano, padded{.right = 1});
        BOOST_CHECK_EQUAL(
                std::format("{}", step<compass::NE>(squares<e>())),
                "     X   X\n"
                "   X   X  \n"
                " .   X   X\n"
                "   X   X  \n"
                " .   .    \n"
        );
}

BOOST_AUTO_TEST_CASE(AnOverlayPrintsEachLayerWithItsSymbol)
{
        constexpr auto e     = chess::embedded_8x8;
        constexpr auto white = squares<e>(rect("a1", "h2"));
        constexpr auto men   = squares<e>(rect("a2", "h2"));
        constexpr auto d8    = bit_board<e>(square<e>(from_algebraic("d8")));
        constexpr auto o     = layer(men, 'p') | layer(white - men, 'O') | layer(d8, 'k');
        static_assert(o.squares() == (white | d8) and o[square<e>(from_algebraic("d8"))] == 'k');
        BOOST_CHECK_EQUAL(
                std::format("{}", o),
                " . . . k . . . .\n"
                " . . . . . . . .\n"
                " . . . . . . . .\n"
                " . . . . . . . .\n"
                " . . . . . . . .\n"
                " . . . . . . . .\n"
                " p p p p p p p p\n"
                " O O O O O O O O\n"
        );
}

// A rook over the squares it attacks: the last layer lies on top.
BOOST_AUTO_TEST_CASE(ALaterLayerCoversAnEarlierOne)
{
        constexpr auto e     = chess::embedded_8x8;
        constexpr auto lines = compass_set{compass::N, compass::E, compass::S, compass::W};
        constexpr auto b2    = square<e>(from_algebraic("b2"));
        constexpr auto zone  = layer(squares<e>(rect("a1", "c3")), '-');
        BOOST_CHECK_EQUAL(
                std::format("{}", zone | (layer(ray<lines>(b2), '+') | layer(bit_board<e>(b2), 'R'))),
                " . + . . . . . .\n"
                " . + . . . . . .\n"
                " . + . . . . . .\n"
                " . + . . . . . .\n"
                " . + . . . . . .\n"
                " - + - . . . . .\n"
                " + R + + + + + +\n"
                " - + - . . . . .\n"
        );
}

BOOST_AUTO_TEST_CASE(ABitBoardTakesNoSpec)
{
        auto const bb = squares<chess::embedded_8x8>();
        BOOST_CHECK_THROW(static_cast<void>(std::vformat("{:d}", std::make_format_args(bb))), std::format_error);
}

// A parse context may end without the closing brace, as one handed straight to parse does.
BOOST_AUTO_TEST_CASE(AParseStopsAtTheEndOfItsContext)
{
        auto ctx = std::format_parse_context(std::string_view());
        BOOST_CHECK(std::formatter<bit_board<chess::embedded_8x8>>().parse(ctx) == ctx.end());
}

BOOST_AUTO_TEST_SUITE_END()
BOOST_AUTO_TEST_SUITE_END()
