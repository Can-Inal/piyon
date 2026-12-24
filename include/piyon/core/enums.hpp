#pragma once

#include <cstdint>
#include <format>
#include <ostream>

namespace piyon
{
    /**
     * @brief Directions in which a bitboard can be shifted.
     */
    enum direction : int
    {
        north = 8,
        east = 1,
        south = -north,
        west = -east,

        north_east = north + east,
        north_west = north + west,

        south_east = south + east,
        south_west = south + west
    };

    enum side : int
    {
        white = 0,
        black = 1,

        no_side = -1
    };

    [[nodiscard]] constexpr side operator~(side color) noexcept
    {
        return color == no_side ? no_side : color == white ? black : white;
    }

    enum piece : int
    {
        // the ordering matters because we use the same ordering for move flags.
        knight = 0, // 0 => 00
        bishop,     // 1 => 01
        rook,       // 2 => 10
        queen,      // 3 => 11
        king,
        pawn,

        no_piece
    };

    enum type : int
    {
        quiet = 0,
        double_push = 1,
        castle_kingside = 2,
        castle_queenside = 3,

        promote = 4,
        capture = 8,
        en_passant = 9,
    };

    // this overload is for move flags so that compiler does not warn us with:
    // 	Diagnostics:
    // 		1. Bitwise operation between different enumeration types ('piyon::type' and 'piyon::piece') is deprecated
    // 		[-Wdeprecated-enum-enum-conversion]
    [[nodiscard]] constexpr int operator|(type flag, piece promoted) noexcept
    {
        return static_cast<int>(flag) | static_cast<int>(promoted);
    }

    // clang-format off
    enum square : int
    {
        a1 = 0, b1, c1, d1, e1, f1, g1, h1,
        a2,     b2, c2, d2, e2, f2, g2, h2,
        a3,     b3, c3, d3, e3, f3, g3, h3,
        a4,     b4, c4, d4, e4, f4, g4, h4,
        a5,     b5, c5, d5, e5, f5, g5, h5,
        a6,     b6, c6, d6, e6, f6, g6, h6,
        a7,     b7, c7, d7, e7, f7, g7, h7,
        a8,     b8, c8, d8, e8, f8, g8, h8,

        no_square = -1
    };
    // clang-format on

    [[nodiscard]] constexpr square operator+(square sq, int shift) noexcept
    {
        return static_cast<square>(static_cast<int>(sq) + shift);
    }

    [[nodiscard]] constexpr square operator-(square sq, int shift) noexcept
    {
        return static_cast<square>(static_cast<int>(sq) - shift);
    }

    inline std::string to_string(int sq)
    {
        int file = sq % 8;
        int rank = sq / 8;

        return std::format("{}{}", (char)('a' + file), 1 + rank);
    }

    inline square from_string(const std::string& sq)
    {
        if (sq == "-")
            return no_square;

        if (sq.size() != 2 || sq[0] < 'a' || sq[0] > 'h' || sq[1] < '1' || sq[1] > '8')
        {
            throw std::invalid_argument("Invalid square");
        }

        const int file = sq[0] - 'a';
        const int rank = sq[1] - '1';

        return static_cast<square>(rank * 8 + file);
    }

    // Castling rights are stored as bit flags:
    // bit 0 = white kingside, bit 1 = white queenside,
    // bit 2 = black kingside, bit 3 = black queenside.
    enum castling_rights : int
    {
        no_castling = 0,
        white_kingside = 1 << 0,
        white_queenside = 1 << 1,
        black_kingside = 1 << 2,
        black_queenside = 1 << 3,

        white_castling = white_kingside | white_queenside,
        black_castling = black_kingside | black_queenside,
        all_castling = white_castling | black_castling,

        kingside_castling = white_kingside | black_kingside,
        queenside_castling = white_queenside | black_queenside
    };

    constexpr castling_rights& operator|=(castling_rights& lhs, castling_rights rhs) noexcept
    {
        lhs = static_cast<castling_rights>(static_cast<int>(lhs) | static_cast<int>(rhs));
        return lhs;
    }

    /**
     * @brief Bitboard masks representing the eight files of a chessboard.
     */
    enum file : std::uint64_t
    {
        A = 0x0101010101010101ULL,
        B = A << 1,
        C = A << 2,
        D = A << 3,
        E = A << 4,
        F = A << 5,
        G = A << 6,
        H = A << 7
    };

    /**
     * @brief Bitboard masks representing the eight ranks of a chessboard.
     */
    enum rank : std::uint64_t
    {
        R1 = 0x00000000000000FFULL,
        R2 = R1 << 8,
        R3 = R1 << 16,
        R4 = R1 << 24,
        R5 = R1 << 32,
        R6 = R1 << 40,
        R7 = R1 << 48,
        R8 = R1 << 56
    };

} // namespace piyon
