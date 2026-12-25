//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <games/alquerque.hpp>            // embedded_6x5
#include <games/chess.hpp>                // embedded_10x12, embedded_8x8
#include <games/draughts.hpp>             // board, dumm, embedded_11x10, embedded_13x10, international
#include <games/morris.hpp>               // embedded_8x7, sesotho, six_mens
#include <games/stratego.hpp>             // classic
#include <games/xiangqi.hpp>              // embedded_10x10, palace_black, palace_red
#include <ludi/geom/bit_board.hpp>        // bit_board, edge, farthest, file, hop_from, hop_over, nearest, rank, ray, slide, squares, step
#include <ludi/geom/compass.hpp>          // compass
#include <ludi/geom/compass_set.hpp>      // compass_set
#include <ludi/geom/embedding.hpp>        // embedding, least
#include <ludi/geom/fold.hpp>             // for_each
#include <ludi/geom/index.hpp>            // index
#include <ludi/geom/labels/algebraic.hpp> // from_algebraic
#include <ludi/geom/padded.hpp>           // padded
#include <ludi/geom/rect.hpp>             // rect
#include <ludi/geom/square.hpp>           // operator+, square
#include <boost/hash2/fnv1a.hpp>          // fnv1a_64
#include <boost/hash2/hash_append.hpp>    // hash_append
#include <boost/test/unit_test.hpp>       // BOOST_AUTO_TEST_CASE, BOOST_AUTO_TEST_SUITE, BOOST_AUTO_TEST_SUITE_END, BOOST_CHECK
#include <algorithm>                      // all_of
#include <array>                          // array
#include <concepts>                       // convertible_to, equality_comparable_with, regular, totally_ordered
#include <cstdint>                        // uint64_t, uint8_t
#include <ranges>                         // bidirectional_range, iota
#include <type_traits>                    // is_trivially_copyable_v

using namespace ludi::geom;
using namespace games;

BOOST_AUTO_TEST_SUITE(BitBoard)

template<embedding E>
constexpr auto single(square sq)
{
        auto bb = bit_board<E>{};
        bb |= ludi::geom::index<E>(sq);
        return bb;
}

// Stepping one square as a set lands on the square N steps reach, or on no square at all past the edge.
template<embedding E, compass D, int N>
constexpr auto steps_as_squares()
{
        return std::ranges::all_of(squares<E>(), [](ludi::geom::index<E> i) -> bool {
                auto const from = static_cast<square>(i);
                auto const to   = from + (N * E.direction(D));
                auto const bb   = step<D, N>(single<E>(from)) & squares<E>();
                return E.contains(to) ? bb == single<E>(to) : bb.empty();
        });
}

template<embedding E, compass D>
constexpr auto steps_along()
{
        return steps_as_squares<E, D, 1>() and steps_as_squares<E, D, 2>() and steps_as_squares<E, D, -1>() and steps_as_squares<E, D, -2>();
}

// One assertion per direction keeps each sweep within Clang's constant evaluation step limit.
template<embedding E>
constexpr auto steps_everywhere()
{
        static_assert(steps_along<E, compass::N>());
        static_assert(steps_along<E, compass::NE>());
        static_assert(steps_along<E, compass::E>());
        static_assert(steps_along<E, compass::SE>());
        return true;
}

// A ray is the slide from the first step through an empty board.
template<embedding E, compass D>
constexpr auto rays_are_slides()
{
        return std::ranges::all_of(squares<E>(), [](ludi::geom::index<E> i) -> bool {
                return ray<D>(i) == slide<D>(step<D>(single<E>(static_cast<square>(i))) & squares<E>(), squares<E>());
        });
}

template<embedding E>
constexpr auto rays_everywhere()
{
        static_assert(rays_are_slides<E, compass::NE>() and rays_are_slides<E, compass::NW>());
        static_assert(rays_are_slides<E, compass::SE>() and rays_are_slides<E, compass::SW>());
        static_assert(rays_are_slides<E, compass::N>() and rays_are_slides<E, compass::W>());
        return true;
}

// The places of the frame that are no square, less the centre, where a line passes between two points.
template<embedding E>
constexpr auto gaps(square centre)
{
        auto bb          = bit_board<E>{};
        auto const frame = E.region.bounding_rect();
        for (auto const n : std::views::iota(0UZ, frame.size())) {
                if (auto const sq = frame[n]; not E.contains(sq) and sq != centre) {
                        bb |= ludi::geom::index<E>(sq);
                }
        }
        return bb;
}

// The squares whose file plus rank has this parity.
template<embedding E>
constexpr auto colour(int parity)
{
        auto bb = bit_board<E>{};
        for (ludi::geom::index<E> const i : squares<E>()) {
                if (auto const sq = static_cast<square>(i); (sq.file + sq.rank) % 2 == parity) {
                        bb |= i;
                }
        }
        return bb;
}

// The pairs of points one step along D apart, passing the gaps between them.
template<embedding E, compass D>
constexpr auto lines(bit_board<E> const& from, bit_board<E> const& passed)
{
        auto count = 0UZ;
        for (ludi::geom::index<E> const i : from) {
                count += (step<D>(slide<D>(single<E>(static_cast<square>(i)), passed)) & from).size();
        }
        return count;
}

BOOST_AUTO_TEST_CASE(SquaresAreTheBoardsSquares)
{
        static_assert(squares<draughts::embedded_11x10>().size() == 50 and squares<least(draughts::international, padded{.right = 1})>().size() == 50);
        static_assert(squares<embedding(stratego::classic, padded{.right = 1})>().size() == 92 and squares<chess::embedded_10x12>().size() == 64);
        for (ludi::geom::index<draughts::embedded_11x10> const i : squares<draughts::embedded_11x10>()) {
                BOOST_CHECK(draughts::embedded_11x10.contains(static_cast<square>(i)));
        }
}

BOOST_AUTO_TEST_CASE(OneShiftStepsEveryMember)
{
        static_assert(steps_everywhere<draughts::embedded_11x10>());
        static_assert(steps_everywhere<draughts::embedded_13x10>());
        static_assert(steps_everywhere<least(draughts::international, padded{.right = 1})>());
        static_assert(steps_everywhere<chess::embedded_10x12>());
        BOOST_CHECK(true);
}

// Without padding, or with too little for the step, the step masks the squares it would wrap.
BOOST_AUTO_TEST_CASE(TheEdgeIsMaskedWhereThePaddingFallsShort)
{
        static_assert(steps_everywhere<chess::embedded_8x8>());
        static_assert(steps_everywhere<embedding(stratego::classic)>());
        static_assert(edge<chess::embedded_8x8, compass::E>() == file<chess::embedded_8x8>(7));
        static_assert(edge<draughts::embedded_11x10, compass::NE>().size() == 9);
        BOOST_CHECK(true);
}

// Two words for the largest board perft is run on, three for the boards of three kings against one.
BOOST_AUTO_TEST_CASE(BoardsPastOneWordStepAcrossTheirBlocks)
{
        constexpr auto e14 = embedding(draughts::dumm, padded{.right = 1});
        constexpr auto e23 = embedding(draughts::board{rect(23, 12)}, padded{.right = 2});
        static_assert(e14.valid_size() > 64 and e23.valid_size() > 128);
        static_assert(steps_everywhere<e14>() and steps_everywhere<e23>());
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(RaysAreFillsThroughAnEmptyBoard)
{
        static_assert(rays_everywhere<draughts::embedded_11x10>());
        static_assert(rays_everywhere<least(draughts::international, padded{.right = 1})>());
        static_assert(rays_everywhere<chess::embedded_8x8>());
        static_assert(rays_everywhere<embedding(stratego::classic, padded{.right = 1})>());
        BOOST_CHECK(true);
}

// Three rings of eight lines and eight spokes, none across the centre; without the gaps, the inner ring and spokes.
BOOST_AUTO_TEST_CASE(MorrisLinesPassTheGapsButNotTheCentre)
{
        constexpr auto e       = morris::embedded_8x7;
        constexpr auto points  = squares<e>();
        constexpr auto between = gaps<e>(from_algebraic("d4"));
        static_assert(lines<e, compass::N>(points, between) + lines<e, compass::E>(points, between) == 32);
        static_assert(lines<e, compass::N>(points, bit_board<e>{}) + lines<e, compass::E>(points, bit_board<e>{}) == 16);
        constexpr auto e6 = embedding(morris::six_mens, padded{.right = 1});
        static_assert(lines<e6, compass::N>(squares<e6>(), gaps<e6>(from_algebraic("c3"))) + lines<e6, compass::E>(squares<e6>(), gaps<e6>(from_algebraic("c3"))) == 20);
        BOOST_CHECK(true);
}

// Morabaraba adds the diagonals between the corners of the three squares, none of them through a gap.
BOOST_AUTO_TEST_CASE(MorabarabaJoinsTheCorners)
{
        constexpr auto e       = morris::embedded_8x7;
        constexpr auto corners = squares<e>() - squares<e>(rect("d1", "d7")) - squares<e>(rect("a4", "g4"));
        static_assert(corners.size() == 12);
        static_assert(lines<e, compass::NE>(corners, bit_board<e>{}) + lines<e, compass::NW>(corners, bit_board<e>{}) == 8);
        BOOST_CHECK(true);
}

// The middle file and rank cross at the centre, and diagonals join only the outer and middle squares' corners.
BOOST_AUTO_TEST_CASE(SesothoCrossesTheCentre)
{
        constexpr auto e       = embedding(morris::sesotho, padded{.right = 1});
        constexpr auto between = gaps<e>(from_algebraic("d4"));
        constexpr auto corners = squares<e>() - squares<e>(rect("d1", "d7")) - squares<e>(rect("a4", "g4")) - squares<e>(rect("c3", "e5"));
        static_assert(squares<e>().size() == 25 and corners.size() == 8);
        static_assert(lines<e, compass::N>(squares<e>(), between) + lines<e, compass::E>(squares<e>(), between) == 36);
        static_assert(lines<e, compass::NE>(corners, bit_board<e>{}) + lines<e, compass::NW>(corners, bit_board<e>{}) == 4);
        BOOST_CHECK(true);
}

// Alquerque joins every point to its neighbours along files and ranks, and only the points of one colour diagonally.
BOOST_AUTO_TEST_CASE(AlquerqueDiagonalsJoinOneColour)
{
        constexpr auto e    = alquerque::embedded_6x5;
        constexpr auto even = colour<e>(0);
        static_assert(lines<e, compass::N>(squares<e>(), bit_board<e>{}) + lines<e, compass::E>(squares<e>(), bit_board<e>{}) == 40);
        static_assert(lines<e, compass::NE>(even, bit_board<e>{}) + lines<e, compass::NW>(even, bit_board<e>{}) == 16);
        BOOST_CHECK(true);
}

// A palace's diagonals cross at its centre and join its corners, the five points of the centre's colour.
BOOST_AUTO_TEST_CASE(XiangqiPalaceDiagonalsJoinOneColour)
{
        constexpr auto e      = xiangqi::embedded_10x10;
        constexpr auto red    = squares<e>(xiangqi::palace_red);
        constexpr auto black  = squares<e>(xiangqi::palace_black);
        constexpr auto joined = (red & colour<e>(1)) | (black & colour<e>(0));
        static_assert(red.size() == 9 and black.size() == 9 and joined.size() == 10);
        static_assert(lines<e, compass::NE>(joined, bit_board<e>{}) + lines<e, compass::NW>(joined, bit_board<e>{}) == 8);
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(NearestAndFarthestFollowTheDirection)
{
        constexpr auto e    = least(draughts::international, padded{.right = 1});
        constexpr auto diag = ray<compass::NE>(ludi::geom::index<e>(from_algebraic("a1")));
        static_assert(static_cast<square>(nearest<compass::NE>(diag)) == from_algebraic("b2"));
        static_assert(static_cast<square>(farthest<compass::NE>(diag)) == from_algebraic("j10"));
        static_assert(static_cast<square>(nearest<compass::SW>(diag)) == from_algebraic("j10"));
        BOOST_CHECK(true);
}

// A hop starts two steps before its landing, and passes over the square one step before it.
template<embedding E, compass D>
constexpr auto hops_are_two_steps()
{
        return std::ranges::all_of(squares<E>(), [](ludi::geom::index<E> i) -> bool {
                auto const from = static_cast<square>(i);
                auto const over = from + E.direction(D);
                auto const to   = from + (2 * E.direction(D));
                auto const all  = squares<E>();
                auto const hops = E.contains(over) and E.contains(to);
                return hop_from<D>(all, all).contains(i) == hops and (not hops or hop_over<D>(all, all).contains(ludi::geom::index<E>(over)));
        });
}

BOOST_AUTO_TEST_CASE(HopsPassOverOneSquareAndLandOnTheNext)
{
        constexpr auto e = least(draughts::international, padded{.right = 1});
        static_assert(hops_are_two_steps<e, compass::NE>() and hops_are_two_steps<e, compass::SE>());
        static_assert(hops_are_two_steps<e, compass::SW>() and hops_are_two_steps<e, compass::NW>());
        constexpr auto c3    = single<e>(from_algebraic("c3"));
        constexpr auto d4    = single<e>(from_algebraic("d4"));
        constexpr auto e5    = single<e>(from_algebraic("e5"));
        constexpr auto empty = squares<e>() - c3 - d4;
        static_assert(hop_from<compass::NE>(d4, empty) == c3);
        static_assert(hop_over<compass::NE>(d4, empty) == d4);
        static_assert(hop_from<compass::NE>(d4, empty - e5).empty());
        static_assert(hop_over<compass::SW>(d4, squares<e>() - d4) == d4);
        BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(ZonesRanksAndFilesAreTheBoardsSquaresWithin)
{
        constexpr auto e = draughts::embedded_11x10;
        static_assert(squares<e>(rect("a10", "j10")) == rank<e>(9));
        static_assert(rank<e>(9).size() == 5 and file<e>(0).size() == 5);
        static_assert(squares<e>(rect("a1", "j4")).size() == 20);
        static_assert(rank<e>(-1).empty() and rank<e>(10).empty() and file<e>(-1).empty() and file<e>(10).empty());
        BOOST_CHECK(true);
}

// Every square lies on the rank and the file it names, and the ranks, as the files, cover the board.
template<embedding E>
constexpr auto ranks_and_files_cover_the_board()
{
        constexpr auto bounds = E.region.bounding_rect();
        auto by_rank          = bit_board<E>{};
        auto by_file          = bit_board<E>{};
        for (auto const n : std::views::iota(0, bounds.extent.rank)) {
                by_rank |= rank<E>(bounds.offset.rank + n);
        }
        for (auto const n : std::views::iota(0, bounds.extent.file)) {
                by_file |= file<E>(bounds.offset.file + n);
        }
        return std::ranges::all_of(squares<E>(), [](ludi::geom::index<E> i) -> bool {
                       auto const sq = static_cast<square>(i);
                       return rank<E>(sq.rank).contains(i) and file<E>(sq.file).contains(i);
               }) and
               by_rank == squares<E>() and by_file == squares<E>();
}

BOOST_AUTO_TEST_CASE(RanksAndFilesCoverTheBoard)
{
        static_assert(ranks_and_files_cover_the_board<draughts::embedded_11x10>());
        static_assert(ranks_and_files_cover_the_board<chess::embedded_10x12>());
        static_assert(ranks_and_files_cover_the_board<embedding(stratego::classic, padded{.right = 1})>());
        BOOST_CHECK(true);
}

// The rays of a set are the union of its members' rays, and cut at their blockers they are a slide through the empty
// squares on each ray, each ray's first blocker included.
template<embedding E, compass_set Ds>
constexpr auto set_rays_are_unions(bit_board<E> const& empty)
{
        return std::ranges::all_of(squares<E>(), [&](ludi::geom::index<E> i) -> bool {
                auto const from = single<E>(static_cast<square>(i));
                auto rays       = bit_board<E>{};
                auto cut        = bit_board<E>{};
                for_each<Ds>([&](auto d) -> void {
                        rays |= ray<d()>(i);
                        auto const passed = slide<d()>(step<d()>(from) & empty, empty);
                        cut |= (passed | step<d()>(passed | from)) & ray<d()>(i);
                });
                return ray<Ds>(i) == rays and ray<Ds>(i, empty) == cut;
        });
}

BOOST_AUTO_TEST_CASE(SetRaysAreUnionsCutAtTheirBlockers)
{
        constexpr auto e         = least(draughts::international, padded{.right = 1});
        constexpr auto diagonals = compass_set{compass::NE, compass::SE, compass::SW, compass::NW};
        constexpr auto crowded   = squares<e>() - squares<e>(rect("a5", "j6"));
        // Checked at run time: the four boards' rays take clang more constexpr steps than it allows.
        BOOST_CHECK((set_rays_are_unions<e, diagonals>(squares<e>())));
        BOOST_CHECK((set_rays_are_unions<e, diagonals>(bit_board<e>{})));
        BOOST_CHECK((set_rays_are_unions<e, diagonals>(squares<e>() - crowded)));
        BOOST_CHECK((set_rays_are_unions<e, compass_set{compass::N, compass::W}>(crowded)));
        constexpr auto c         = chess::embedded_8x8;
        constexpr auto two_ranks = squares<c>() - rank<c>(1) - rank<c>(6);
        BOOST_CHECK((set_rays_are_unions<c, compass_set{compass::N, compass::E, compass::S, compass::W}>(two_ranks)));
}

BOOST_AUTO_TEST_CASE(ABitBoardHashesAsItsBits)
{
        constexpr auto e = draughts::embedded_11x10;
        auto const hash  = [](auto const& v) {
                auto h = boost::hash2::fnv1a_64();
                boost::hash2::hash_append(h, {}, v);
                return h.result();
        };
        auto const a1 = single<e>(from_algebraic("a1"));
        auto const c1 = single<e>(from_algebraic("c1"));
        BOOST_CHECK(hash(a1 | c1) == hash(std::array<std::uint8_t, sizeof(bit_board<e>)>{0b11}));
        BOOST_CHECK(hash(a1) != hash(c1));
}

template<class B>
concept has_a_bare_shift = requires (B bb) { bb << 1; } or requires (B bb) { bb >> 1; } or requires (B bb) { bb <<= 1; } or requires (B bb) { bb >>= 1; };

template<embedding E>
constexpr auto deduces(bit_board<E> const& /* bb */)
{
        return true;
}

BOOST_AUTO_TEST_CASE(ABitBoardIsAValueOfItsEmbedding)
{
        using set_type = bit_board<draughts::embedded_11x10>;
        static_assert(std::regular<set_type> and std::totally_ordered<set_type> and std::is_trivially_copyable_v<set_type>);
        static_assert(sizeof(set_type) == sizeof(std::uint64_t));
        static_assert(std::ranges::bidirectional_range<set_type const>);
        static_assert(deduces(set_type()));
        static_assert(not has_a_bare_shift<set_type>);
        static_assert(not std::convertible_to<ludi::geom::index<draughts::embedded_11x10>, set_type>);
        static_assert(not std::equality_comparable_with<set_type, bit_board<draughts::embedded_13x10>>);
        BOOST_CHECK(true);
}

// The operators with an index are those with the board of that one square.
BOOST_AUTO_TEST_CASE(AnIndexCombinesAsItsSquare)
{
        constexpr auto e = draughts::embedded_11x10;
        auto const row   = rank<e>(0);
        BOOST_CHECK(std::ranges::all_of(squares<e>(), [&](ludi::geom::index<e> i) -> bool {
                auto const one = bit_board<e>(i);
                return (row | i) == (row | one) and (row ^ i) == (row ^ one) and (row - i) == (row - one) and row.contains(i) == not(row & one).empty() and row[i] == row.contains(i);
        }));
        BOOST_CHECK(row.front() == ludi::geom::index<e>(from_algebraic("a1")) and row.back() == ludi::geom::index<e>(from_algebraic("i1")));
}

BOOST_AUTO_TEST_SUITE_END()
