#pragma once

#include "piyon/core/board.hpp"
#include "piyon/core/enums.hpp"

namespace piyon
{
    class attacks
    {
    public:
        // Must be called once before using attack lookup functions.
        static void init();

        // Non-sliding pieces.
        static bitboard pawn(side side, square sq) noexcept;
        static bitboard knight(square sq) noexcept;
        static bitboard king(square sq) noexcept;

        // Sliding pieces.
        static bitboard rook(square sq, bitboard occupancy) noexcept;
        static bitboard bishop(square sq, bitboard occupancy) noexcept;
        static bitboard queen(square sq, bitboard occupancy) noexcept;

    private:
        static void init_magics(int sq, bool is_bishop) noexcept;
        static void generate_magics(int sq, bool is_bishop);
    };
} // namespace piyon
