//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_BIT_BOARD_OVERLAY_HPP
#define LUDI_GEOM_DETAIL_BIT_BOARD_OVERLAY_HPP

#include <ludi/geom/detail/bit_board.hpp> // bit_board
#include <ludi/geom/detail/embedding.hpp> // embedding
#include <ludi/geom/detail/square.hpp>    // square
#include <algorithm>                      // copy
#include <array>                          // array
#include <cassert>                        // assert
#include <cstddef>                        // size_t

namespace ludi::geom {

// Sets of squares on one board, each with the symbol its members show as, such as the men and kings of either side, or a
// king over the squares it attacks. layer makes one of a single set, and | lays its right over its left, so that the last
// layer to hold a square is the one that shows.
template<embedding E, std::size_t N>
class overlay
{
        std::array<bit_board<E>, N> m_layers;
        std::array<char, N> m_symbols;

        template<embedding, std::size_t>
        friend class overlay;

        template<std::size_t M>
        constexpr overlay(overlay<E, M> const& lhs, overlay<E, N - M> const& rhs) noexcept
        {
                std::ranges::copy(rhs.m_layers, std::ranges::copy(lhs.m_layers, m_layers.begin()).out);
                std::ranges::copy(rhs.m_symbols, std::ranges::copy(lhs.m_symbols, m_symbols.begin()).out);
        }

public:
        constexpr overlay(bit_board<E> const& bb, char symbol) noexcept
                requires (N == 1)
                : m_layers{bb}
                , m_symbols{symbol}
        {}

        // The union of the layers' squares.
        [[nodiscard]] constexpr auto squares() const noexcept
                -> bit_board<E>
        {
                auto all = bit_board<E>();
                for (auto const& bb : m_layers) {
                        all |= bb;
                }
                return all;
        }

        // The symbol of the top layer among those that hold sq, which one of them does.
        [[nodiscard]] constexpr auto operator[](square<E> sq) const noexcept
                -> char
        {
                auto top = N - 1;
                while (not m_layers[top].contains(sq)) {
                        assert(top != 0);
                        --top;
                }
                return m_symbols[top];
        }

        template<std::size_t M>
        [[nodiscard]] constexpr auto operator|(overlay<E, M> const& rhs) const noexcept
                -> overlay<E, N + M>
        {
                return overlay<E, N + M>(*this, rhs);
        }
};

// A set of squares whose members show as the symbol.
template<embedding E>
[[nodiscard]] constexpr auto layer(bit_board<E> const& bb, char symbol) noexcept
        -> overlay<E, 1>
{
        return {bb, symbol};
}

} // namespace ludi::geom

#endif // LUDI_GEOM_DETAIL_BIT_BOARD_OVERLAY_HPP
