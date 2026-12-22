//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef GAMES_DRAUGHTS_HPP
#define GAMES_DRAUGHTS_HPP

#include <ludi/geom/board.hpp>          // board, size
#include <ludi/geom/embedding.hpp>      // embedding
#include <ludi/geom/labels/labels.hpp>  // labels
#include <ludi/geom/labels/numeric.hpp> // from_numeric
#include <ludi/geom/origin.hpp>         // origin
#include <ludi/geom/padded.hpp>         // padded
#include <ludi/geom/played.hpp>         // played
#include <ludi/geom/rect.hpp>           // rect
#include <ludi/geom/region.hpp>         // operator+, operator-, region
#include <array>                        // array
#include <ranges>                       // iota

namespace games::draughts {

using ludi::geom::labels;
using ludi::geom::origin;
using ludi::geom::played;
using ludi::geom::rect;

// Draughts plays one colour of a chequer and numbers its squares from the top left.
struct board
{
        ludi::geom::region region;
        ludi::geom::played played = ludi::geom::played::even;
        ludi::geom::origin origin = ludi::geom::origin::top_left;
        ludi::geom::labels labels = ludi::geom::labels::numeric;

        [[nodiscard]] friend auto operator==(board const&, board const&) -> bool = default;
};

static_assert(ludi::geom::board<board>);

inline constexpr auto nano            = board{rect(4, 4)};
inline constexpr auto micro           = board{rect(6, 6)};
inline constexpr auto checkers        = board{rect(8, 8)};
inline constexpr auto italian         = board{rect(8, 8), played::odd};
inline constexpr auto portuguese      = board{rect(8, 8), played::odd, origin::bottom_right};
inline constexpr auto russian         = board{.region = rect(8, 8), .labels = labels::algebraic};
inline constexpr auto turkish         = board{.region = rect(8, 8), .played = played::all, .labels = labels::algebraic};
inline constexpr auto international   = board{rect(10, 10)};
inline constexpr auto spantsiretti    = board{rect(10, 8)};
inline constexpr auto canadian        = board{rect(12, 12)};
inline constexpr auto sri_lankan      = board{rect(12, 12), played::odd};
inline constexpr auto dumm            = board{rect(14, 14)};
inline constexpr auto mertens_cut_j10 = board{rect(10, 10) - "j10"};
inline constexpr auto mertens_add_k9  = board{rect(10, 10) + "k9"};

// The international board embedded, named by width and height; Frisian also captures along files and ranks.
inline constexpr auto embedded_11x10 = ludi::geom::embedding(international, ludi::geom::padded{.right = 1});
inline constexpr auto embedded_13x10 = ludi::geom::embedding(international, ludi::geom::padded{.right = 3});

static_assert(embedded_11x10.width() == 11 and embedded_11x10.height() == 10);
static_assert(embedded_13x10.width() == 13 and embedded_13x10.height() == 10);

[[nodiscard]] constexpr auto ktar(int width, int height)
        -> board
{
        return {rect(width, height), played::odd};
}

// International draughts with one played square cut, indexed by that square's number less one.
inline constexpr auto international_sans = [] -> std::array<board, ludi::geom::size(international)> {
        std::array<board, ludi::geom::size(international)> result;
        for (auto const n : std::views::iota(1UZ, result.size() + 1UZ)) {
                result[n - 1UZ] = board{international.region - rect(ludi::geom::from_numeric(international, n))};
        }
        return result;
}();

} // namespace games::draughts

#endif // GAMES_DRAUGHTS_HPP
