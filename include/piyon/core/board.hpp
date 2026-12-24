#pragma once

#include "piyon/core/enums.hpp"

#include <bit>
#include <cassert>
#include <cstdint>
#include <string_view>

namespace piyon
{
    class bitboard
    {
    public:
        constexpr bitboard() noexcept = default;
        explicit constexpr bitboard(std::uint64_t board) noexcept : m_bitboard(board)
        {
        }

        template <typename... Squares>
        constexpr void set(Squares... squares) noexcept
        {
            (set(squares), ...);
        }

        constexpr void set(square sq) noexcept
        {
            m_bitboard |= 1ULL << sq;
        }

        constexpr void set(int sq) noexcept
        {
            m_bitboard |= 1ULL << sq;
        }

        template <typename... Squares>
        constexpr void toggle(Squares... squares) noexcept
        {
            (toggle(squares), ...);
        }

        constexpr void toggle(square sq) noexcept
        {
            m_bitboard ^= 1ULL << sq;
        }

        template <typename... Squares>
        constexpr void clear(Squares... squares) noexcept
        {
            (clear(squares), ...);
        }

        constexpr void reset(square sq) noexcept
        {
            m_bitboard &= ~(1ULL << sq);
        }

        constexpr void clear() noexcept
        {
            m_bitboard = 0;
        }

        constexpr std::uint64_t value() const noexcept
        {
            return m_bitboard;
        }

        /**
         * @brief Population count determines the number of set bits
         * in the bitboard, representing the cardinality of the set of squares.
         */
        [[nodiscard]] constexpr int popcount() const noexcept
        {
            return std::popcount(m_bitboard);
        }

        /**
         * @brief Determines the index of the least significant set bit.
         * The bitboard must not be empty.
         */
        [[nodiscard]] constexpr int lsb_index() const noexcept
        {
            assert(m_bitboard != 0 && "bitboard::lsb_index called on empty bitboard");
            return std::countr_zero(m_bitboard);
        }

        /**
         * @brief Displays the bitboard as an 8x8 chessboard.
         *
         * @param name Optional debug label displayed below the board.
         * Defaults to "unnamed".
         */
        void display(std::string_view name = "unnamed") const;

        /**
         * @brief Two bitboards are equal if they represent the same set of squares.
         * This means that every bit in one bitboard has the same value as
         * the corresponding bit in the other bitboard.
         */
        [[nodiscard]] constexpr bool operator==(const bitboard& other) const noexcept
        {
            return m_bitboard == other.m_bitboard;
        }

        /**
         * @brief The set of empty squares for instance is the complement-set
         * of all occupied squares and vice versa.
         */
        [[nodiscard]] constexpr bitboard operator~() const noexcept
        {
            return bitboard(~m_bitboard);
        }

        /**
         * @brief In chess the bitboards of white and black pieces are always disjoint,
         * same for sets of different piece-types, such as knights or pawns.
         * Of course this is because one square is occupied by one piece only.
         *
         * Assume we have an attack set of a queen, and like to know whether
         * the queen attacks opponent pieces it may capture,
         * we need to 'and' the queen-attacks with the set of opponent pieces.
         */
        [[nodiscard]] constexpr bitboard operator&(const bitboard& other) const noexcept
        {
            return bitboard(m_bitboard & other.m_bitboard);
        }

        /**
         * @brief The union of two sets is a superset of both.
         * For instance the union of all white and black pieces
         * is the set of all occupied squares.
         */
        [[nodiscard]] constexpr bitboard operator|(const bitboard& other) const noexcept
        {
            return bitboard(m_bitboard | other.m_bitboard);
        }

        /**
         * @brief The relative complement is the absolute complement restricted to some other set.
         * The relative complement of 'a' inside 'b' is also known as
         * the set theoretic difference of 'b' minus 'a'.
         * It is the set of all elements that belong to 'b' but not to 'a'.
         * Also called 'b' without 'a'. It is the intersection of 'b'
         * with the absolute complement of 'a'.
         */
        [[nodiscard]] constexpr bitboard operator<(const bitboard& other) const noexcept
        {
            return bitboard(~m_bitboard & other.m_bitboard);
        }

        /**
         * @brief Xor implements a bitwise (a != b) relation.
         * It acts like a bitwise addition (modulo 2), since (1 + 1) mod 2 = 0.
         * It also acts like a bitwise subtraction (modulo 2).
         */
        [[nodiscard]] constexpr bitboard operator^(const bitboard& other) const noexcept
        {
            return bitboard(m_bitboard ^ other.m_bitboard);
        }

        /**
         * @brief The multiplication is the underlying integer multiplication.
         */
        [[nodiscard]] constexpr bitboard operator*(const bitboard& other) const noexcept
        {
            return bitboard(m_bitboard * other.m_bitboard);
        }

        [[nodiscard]] constexpr bitboard operator*(std::uint64_t other) const noexcept
        {
            return bitboard(m_bitboard * other);
        }

        [[nodiscard]] constexpr bitboard operator-(std::uint64_t other) const noexcept
        {
            return bitboard(m_bitboard - other);
        }

        [[nodiscard]] constexpr bitboard operator-(const bitboard other) const noexcept
        {
            return bitboard(m_bitboard - other.m_bitboard);
        }

        /**
         * @brief Equivalence implements a bitwise (a == b) relation.
         * Logical equality, logical equivalence or biconditional
         * (if and only if, XNOR) is the complement of xor.
         */
        [[nodiscard]] constexpr bitboard operator<=>(const bitboard& other) const noexcept
        {
            return bitboard(~(m_bitboard ^ other.m_bitboard));
        }

        /**
         * @brief Shifts the bitboard in the specified direction.
         * Squares shifted beyond the board boundaries are discarded.
         * File masks prevent horizontal and diagonal wraparound.
         */
        template <direction d>
        [[nodiscard]] constexpr bitboard shift() const noexcept
        {
            constexpr bool is_east = d == east || d == north_east || d == south_east;
            constexpr bool is_west = d == west || d == north_west || d == south_west;

            constexpr std::uint64_t mask = is_east ? ~file::H : is_west ? ~file::A : UINT64_MAX;

            constexpr int n = d < 0 ? -d : d;
            const auto board = m_bitboard & mask;

            return bitboard(d >= 0 ? board << n : board >> n);
        }

        /**
         * @brief Rotates the bitboard by d bits.
         * Positive values rotate to the left, negative values to the right.
         * Unlike a shift, bits moved beyond the boundaries wrap around
         * to the opposite end of the bitboard.
         */
        template <int d>
        [[nodiscard]] constexpr bitboard rotate() const noexcept
        {
            return bitboard(std::rotl(m_bitboard, d));
        }

    private:
        std::uint64_t m_bitboard{0};
    };

} // namespace piyon
