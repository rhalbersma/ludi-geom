//          Copyright Rein Halbersma 2019-2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#ifndef LUDI_GEOM_DETAIL_BIT_BOARD_HPP
#define LUDI_GEOM_DETAIL_BIT_BOARD_HPP

#include <ludi/geom/detail/compass.hpp>                // compass, compass_points
#include <ludi/geom/detail/compass_set.hpp>            // compass_set
#include <ludi/geom/detail/embedding.hpp>              // embedding
#include <ludi/geom/detail/point.hpp>                  // operator+, point
#include <ludi/geom/detail/ray.hpp>                    // rays
#include <ludi/geom/detail/square.hpp>                 // square
#include <xstd/bits/bit/bit_compress.hpp>              // bit_compress
#include <xstd/bits/bit/bit_convert.hpp>               // bit_convert
#include <xstd/bits/bit/bit_expand.hpp>                // bit_expand
#include <xstd/bits/bit/shl.hpp>                       // shl
#include <xstd/bits/bit_algorithm/bit_find_if_not.hpp> // bit_find_if_not
#include <xstd/bits/bit_set/bit_fixed_set.hpp>         // basic_bit_fixed_set
#include <xstd/bits/bit_type_traits/bit_align.hpp>     // bit_align
#include <xstd/bits/bit_type_traits/bit_least.hpp>     // bit_least
#include <xstd/ints/concepts/unsigned_integer.hpp>     // unsigned_integer
#include <algorithm>                                   // any_of, min
#include <array>                                       // array
#include <compare>                                     // strong_ordering
#include <concepts>                                    // predicate
#include <cstddef>                                     // ptrdiff_t, size_t
#include <cstdint>                                     // uint8_t
#include <iterator>                                    // bidirectional_iterator_tag
#include <limits>                                      // numeric_limits
#include <ranges>                                      // iota
#include <type_traits>                                 // false_type
#include <utility>                                     // declval, move, to_underlying

// Boost's trait, declared rather than included, so that specializing it adds no dependency.
namespace boost::container_hash {

template<class T>
struct is_range;

} // namespace boost::container_hash

namespace ludi::geom {
namespace detail {

// The lowest number of a square, which a bit_board's first bit stands for.
template<embedding E>
inline constexpr auto first_index = [] -> std::size_t {
        auto const bounds = E.region.bounding_rect();
        auto first        = std::numeric_limits<std::size_t>::max();
        for (auto const n : std::views::iota(0UZ, bounds.size())) {
                if (auto const p = bounds[n]; E.contains(p)) {
                        first = std::min(first, E[p]);
                }
        }
        return first;
}();

// A bit_board's bits stand for the numbers from the first square's on, so that every stride is the same in both.
template<embedding E>
struct bit_board_mapping
{
        [[nodiscard]] static constexpr auto to_index(square<E> sq) noexcept
                -> std::size_t
        {
                return static_cast<std::size_t>(sq) - first_index<E>;
        }

        [[nodiscard]] static constexpr auto from_index(std::size_t n) noexcept
                -> square<E>
        {
                return square<E>(n + first_index<E>);
        }
};

struct bit_board_access;

} // namespace detail

// A set of an embedding's squares, one bit per number from the first square's, in the narrowest blocks that hold them.
// A type of its own over xstd-bits' set, so that E deduces from it and it offers what a board needs and no more: the
// operators with a square insert and erase, and only a step along a compass point moves every member.
template<embedding E>
class bit_board
{
        using set_type = xstd::bit_align<xstd::bit_least<xstd::basic_bit_fixed_set<square<E>, std::size_t, E.valid_size(), detail::bit_board_mapping<E>>>>;

        set_type m_set;

        constexpr explicit bit_board(set_type const& set) noexcept
                : m_set(set)
        {}

        friend struct detail::bit_board_access;

public:
        class reference;

        // A position among the members, in ascending order.
        class iterator
        {
                using base_type = decltype(std::declval<set_type const&>().begin());

                base_type m_it{};

                friend bit_board;
                friend class bit_board::reference;

                constexpr explicit iterator(base_type it) noexcept
                        : m_it(it)
                {}

        public:
                using iterator_category = std::bidirectional_iterator_tag;
                using value_type        = square<E>;
                using difference_type   = std::ptrdiff_t;
                using pointer           = void;
                using reference         = bit_board::reference;

                iterator() = default;

                [[nodiscard]] friend constexpr auto operator==(iterator lhs, iterator rhs) noexcept
                        -> bool
                {
                        return lhs.m_it == rhs.m_it;
                }

                [[nodiscard]] constexpr auto operator*() const noexcept
                        -> reference
                {
                        return reference(*this);
                }

                constexpr auto operator++() noexcept
                        -> iterator&
                {
                        ++m_it;
                        return *this;
                }

                constexpr auto operator++(int) noexcept
                        -> iterator
                {
                        auto nrv = *this;
                        ++*this;
                        return nrv;
                }

                constexpr auto operator--() noexcept
                        -> iterator&
                {
                        --m_it;
                        return *this;
                }

                constexpr auto operator--(int) noexcept
                        -> iterator
                {
                        auto nrv = *this;
                        --*this;
                        return nrv;
                }
        };

        // The square at a position. It is a square by inheritance, not by conversion, so that a function template deduces
        // E from it, and auto in a loop is as good as square<E>; & hands the iterator back, so the pair round-trips.
        class reference : public square<E>
        {
                iterator m_it;

                friend iterator;

                constexpr explicit reference(iterator it) noexcept
                        : square<E>(static_cast<square<E>>(*it.m_it))
                        , m_it(it)
                {}

        public:
                // A value, not a handle to rebind: copyable, never assignable, as a reference to a member of a set is.
                reference(reference const&)                    = default;
                auto operator=(reference const&) -> reference& = delete;

                [[nodiscard]] constexpr auto operator&() const noexcept // NOLINT(google-runtime-operator): as xstd-bits' proxy does
                        -> iterator
                {
                        return m_it;
                }
        };

        using value_type      = square<E>;
        using difference_type = std::ptrdiff_t;
        using size_type       = std::size_t;
        using const_reference = reference;
        using const_iterator  = iterator;

        bit_board() = default;

        // The one square sq.
        constexpr explicit bit_board(square<E> sq) noexcept
        {
                m_set |= sq;
        }

        [[nodiscard]] friend auto operator==(bit_board const&, bit_board const&) -> bool                  = default;
        [[nodiscard]] friend auto operator<=>(bit_board const&, bit_board const&) -> std::strong_ordering = default;

        // The members in ascending order.
        [[nodiscard]] constexpr auto begin() const noexcept
                -> iterator
        {
                return iterator(m_set.begin());
        }

        [[nodiscard]] constexpr auto end() const noexcept
                -> iterator
        {
                return iterator(m_set.end());
        }

        [[nodiscard]] constexpr auto empty() const noexcept
                -> bool
        {
                return m_set.empty();
        }

        [[nodiscard]] constexpr auto size() const noexcept
                -> std::size_t
        {
                return m_set.size();
        }

        // Whether sq is a member; a place in the padding, where a step may lead, is one only if a step put it there.
        [[nodiscard]] constexpr auto contains(square<E> sq) const noexcept
                -> bool
        {
                return m_set.contains(sq);
        }

        // As contains, unchecked, for a square that is known to be on the board.
        [[nodiscard]] constexpr auto operator[](square<E> sq) const noexcept
                -> bool
        {
                return m_set[sq];
        }

        // The lowest and the highest member, of a set that is not empty.
        [[nodiscard]] constexpr auto front() const noexcept
                -> square<E>
        {
                return m_set.front();
        }

        [[nodiscard]] constexpr auto back() const noexcept
                -> square<E>
        {
                return m_set.back();
        }

        constexpr auto operator&=(bit_board const& other) noexcept
                -> bit_board&
        {
                m_set &= other.m_set;
                return *this;
        }

        constexpr auto operator|=(bit_board const& other) noexcept
                -> bit_board&
        {
                m_set |= other.m_set;
                return *this;
        }

        constexpr auto operator|=(square<E> sq) noexcept
                -> bit_board&
        {
                m_set |= sq;
                return *this;
        }

        constexpr auto operator^=(bit_board const& other) noexcept
                -> bit_board&
        {
                m_set ^= other.m_set;
                return *this;
        }

        constexpr auto operator^=(square<E> sq) noexcept
                -> bit_board&
        {
                m_set ^= sq;
                return *this;
        }

        constexpr auto operator-=(bit_board const& other) noexcept
                -> bit_board&
        {
                m_set -= other.m_set;
                return *this;
        }

        constexpr auto operator-=(square<E> sq) noexcept
                -> bit_board&
        {
                m_set -= sq;
                return *this;
        }

        [[nodiscard]] friend constexpr auto operator&(bit_board lhs, bit_board const& rhs) noexcept
                -> bit_board
        {
                lhs &= rhs;
                return lhs;
        }

        [[nodiscard]] friend constexpr auto operator|(bit_board lhs, bit_board const& rhs) noexcept
                -> bit_board
        {
                lhs |= rhs;
                return lhs;
        }

        [[nodiscard]] friend constexpr auto operator|(bit_board lhs, square<E> rhs) noexcept
                -> bit_board
        {
                lhs |= rhs;
                return lhs;
        }

        [[nodiscard]] friend constexpr auto operator^(bit_board lhs, bit_board const& rhs) noexcept
                -> bit_board
        {
                lhs ^= rhs;
                return lhs;
        }

        [[nodiscard]] friend constexpr auto operator^(bit_board lhs, square<E> rhs) noexcept
                -> bit_board
        {
                lhs ^= rhs;
                return lhs;
        }

        [[nodiscard]] friend constexpr auto operator-(bit_board lhs, bit_board const& rhs) noexcept
                -> bit_board
        {
                lhs -= rhs;
                return lhs;
        }

        [[nodiscard]] friend constexpr auto operator-(bit_board lhs, square<E> rhs) noexcept
                -> bit_board
        {
                lhs -= rhs;
                return lhs;
        }

        // Whether pred holds for every member, asked in ascending order up to the first that it refuses.
        // It walks a block at a time, which GCC compiles to faster code than std::ranges::all_of over the iterators.
        template<std::predicate<square<E>> Pred>
        [[nodiscard]] friend constexpr auto all_of(bit_board const& bb, Pred pred)
                -> bool
        {
                return xstd::ranges::bit_find_if_not(bb.m_set, std::move(pred)) == bb.m_set.end();
        }

        // The members of bb that m holds, packed in order into the low bits of an integer: a table's index.
        template<xstd::unsigned_integer U>
        [[nodiscard]] friend constexpr auto bit_compress(bit_board const& bb, bit_board const& m) noexcept
                -> U
        {
                return xstd::bit_compress<U>(bb.m_set, m.m_set);
        }

        // The inverse: an integer's low bits laid at the squares m holds, in order.
        template<xstd::unsigned_integer U>
        [[nodiscard]] friend constexpr auto bit_expand(U x, bit_board const& m) noexcept
                -> bit_board
        {
                return bit_board(xstd::bit_expand(x, m.m_set));
        }

        // Hash2's hook, found by ADL: a bit board hashes as its bits, eight to a byte.
        template<class Provider, class Hash, class Flavor>
        friend constexpr auto tag_invoke(boost::hash2::hash_append_tag const& /* tag */, Provider const& pr, Hash& h, Flavor const& f, bit_board const* v) noexcept
                -> void
        {
                pr.hash_append(h, f, xstd::bit_convert<std::array<std::uint8_t, sizeof(set_type)>>(v->m_set));
        }
};

} // namespace ludi::geom

// A bit board has iterators, so it says that it is no range, for Hash2 to take its hook rather than its members.
template<ludi::geom::embedding E>
struct boost::container_hash::is_range<ludi::geom::bit_board<E>> : std::false_type
{};

namespace ludi::geom::detail {

// The members n bits up, or down where n is negative, for step alone: a shift knows nothing of the board's edges.
struct bit_board_access
{
        template<embedding E>
        [[nodiscard]] static constexpr auto shift(bit_board<E> const& bb, std::ptrdiff_t n) noexcept
                -> bit_board<E>
        {
                return bit_board<E>(xstd::shl(bb.m_set, n));
        }
};

// Iterated as bit_board<E>(square_set<E>): GCC with -fsanitize=null cannot prove a variable template's address non-null.
template<embedding E>
inline constexpr auto square_set = [] -> bit_board<E> {
        auto const bounds = E.region.bounding_rect();
        auto bb           = bit_board<E>{};
        for (auto const n : std::views::iota(0UZ, bounds.size())) {
                if (auto const p = bounds[n]; E.contains(p)) {
                        bb |= square<E>(p);
                }
        }
        return bb;
}();

// The squares whose N steps along D stay on the board.
template<embedding E, compass D, int N>
[[nodiscard]] constexpr auto make_stays()
        -> bit_board<E>
{
        auto bb = bit_board<E>{};
        for (auto const sq : bit_board<E>(square_set<E>)) {
                if (E.contains(static_cast<point>(sq) + (N * E.direction(D)))) {
                        bb |= sq;
                }
        }
        return bb;
}

template<embedding E, compass D, int N>
// NOLINTNEXTLINE(modernize-avoid-c-style-cast): no cast is written, the check misreads the compass argument
inline constexpr auto stays = make_stays<E, D, N>();

// Whether N strides along D carry a square onto another square than the one N steps reach, wrapping past an edge.
template<embedding E, compass D, int N>
[[nodiscard]] constexpr auto make_wraps() noexcept
        -> bool
{
        constexpr auto stride = static_cast<std::ptrdiff_t>(N) * E.stride(D);
        return std::ranges::any_of(bit_board<E>(square_set<E>), [](square<E> sq) -> bool {
                auto const landing = static_cast<std::ptrdiff_t>(static_cast<std::size_t>(sq)) + stride;
                return not stays<E, D, N>.contains(sq) and landing >= 0 and E.contains(static_cast<std::size_t>(landing));
        });
}

template<embedding E, compass D, int N>
// NOLINTNEXTLINE(modernize-avoid-c-style-cast): no cast is written, the check misreads the compass argument
inline constexpr auto wraps = make_wraps<E, D, N>();

template<embedding E>
using ray_set_table = std::array<std::array<bit_board<E>, E.valid_size()>, compass_points>;

// The squares each ray passes, nearest first, by direction and then by bit.
template<embedding E>
inline constexpr auto ray_sets = [] -> ray_set_table<E> {
        auto table = ray_set_table<E>{};
        for (auto const d : std::views::iota(0UZ, compass_points)) {
                for (auto const sq : bit_board<E>(square_set<E>)) {
                        auto& bb = table[d][static_cast<std::size_t>(sq) - first_index<E>];
                        for (auto const n : rays<E>[d][static_cast<std::size_t>(sq)]) {
                                bb |= square<E>(n);
                        }
                }
        }
        return table;
}();

// The union of the rays along every member of Ds, by bit, built square by square as ray_sets is: MSVC cannot evaluate
// the |= of two sets in a constant expression.
template<embedding E, compass_set Ds>
inline constexpr auto ray_union_sets = []->std::array<bit_board<E>, E.valid_size()>
{
        auto table = std::array<bit_board<E>, E.valid_size()>{};
        for (auto const d : Ds) {
                for (auto const sq : bit_board<E>(square_set<E>)) {
                        auto& bb = table[static_cast<std::size_t>(sq) - first_index<E>];
                        for (auto const n : rays<E>[std::to_underlying(d)][static_cast<std::size_t>(sq)]) {
                                bb |= square<E>(n);
                        }
                }
        }
        return table;
}
();

// The board's squares on each rank and on each file of its bounds, counted from the bounds' first rank and first file.
template<embedding E>
inline constexpr auto rank_sets = []->std::array<bit_board<E>, static_cast<std::size_t>(E.region.bounding_rect().extent.rank)>
{
        auto table        = std::array<bit_board<E>, static_cast<std::size_t>(E.region.bounding_rect().extent.rank)>{};
        auto const offset = E.region.bounding_rect().offset.rank;
        for (auto const sq : bit_board<E>(square_set<E>)) {
                table[static_cast<std::size_t>(static_cast<point>(sq).rank - offset)] |= sq;
        }
        return table;
}
();

template<embedding E>
inline constexpr auto file_sets = []->std::array<bit_board<E>, static_cast<std::size_t>(E.region.bounding_rect().extent.file)>
{
        auto table        = std::array<bit_board<E>, static_cast<std::size_t>(E.region.bounding_rect().extent.file)>{};
        auto const offset = E.region.bounding_rect().offset.file;
        for (auto const sq : bit_board<E>(square_set<E>)) {
                table[static_cast<std::size_t>(static_cast<point>(sq).file - offset)] |= sq;
        }
        return table;
}
();

} // namespace ludi::geom::detail

#endif // LUDI_GEOM_DETAIL_BIT_BOARD_HPP
