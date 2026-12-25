//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_BIT_BOARD_OVERLAY_HPP
#define LUDI_GEOM_DETAIL_BIT_BOARD_OVERLAY_HPP

#include <ludi/geom/detail/bit_board.hpp> // bit_board
#include <ludi/geom/detail/embedding.hpp> // embedding
#include <ludi/geom/detail/square.hpp>    // square
#include <algorithm>                      // find_if
#include <array>                          // array
#include <cassert>                        // assert
#include <concepts>                       // same_as
#include <cstddef>                        // size_t

namespace ludi::geom {

// A set of squares and the symbol its members show as.
template<embedding E>
struct layer
{
        bit_board<E> squares;
        char symbol;
};

// Disjoint sets of squares on one board, such as the men and kings of either side: at most one symbol to a square.
template<embedding E, std::size_t N>
class overlay
{
        std::array<layer<E>, N> m_layers;

public:
        // The layers are disjoint: a square two of them hold would have two symbols.
        template<std::same_as<layer<E>>... Layers>
        constexpr explicit overlay(layer<E> const& first, Layers const&... rest) noexcept
                : m_layers{first, rest...}
        {
                assert(is_disjoint());
        }

        // The union of the layers' squares.
        [[nodiscard]] constexpr auto squares() const noexcept
                -> bit_board<E>
        {
                auto all = bit_board<E>();
                for (auto const& l : m_layers) {
                        all |= l.squares;
                }
                return all;
        }

        // The symbol of the layer that holds sq, which one of them does.
        [[nodiscard]] constexpr auto operator[](square<E> sq) const noexcept
                -> char
        {
                return std::ranges::find_if(m_layers, [&](layer<E> const& l) -> bool { return l.squares.contains(sq); })->symbol;
        }

private:
        [[nodiscard]] constexpr auto is_disjoint() const noexcept
                -> bool
        {
                auto total = 0UZ;
                for (auto const& l : m_layers) {
                        total += l.squares.size();
                }
                return total == squares().size();
        }
};

template<embedding E, class... Layers>
overlay(layer<E>, Layers...) -> overlay<E, 1 + sizeof...(Layers)>;

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_BIT_BOARD_OVERLAY_HPP
