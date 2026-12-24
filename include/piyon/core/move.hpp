#pragma once

#include "piyon/core/enums.hpp"

#include <cstdint>

namespace piyon
{
    class move
    {
    public:
        constexpr move() noexcept = default;
        // example flags: CAPTURE | PROMOTE | (PIECE - 1)
        move(square from, square to, int flags);

        [[nodiscard]] square from();
        [[nodiscard]] square to();
        [[nodiscard]] int flags();

        [[nodiscard]] piece promoted_to();

        [[nodiscard]] bool is_capture();
        [[nodiscard]] bool is_promote();
        [[nodiscard]] bool is_enpassant();
        [[nodiscard]] bool is_double_push_pawn();
        [[nodiscard]] bool is_castle();

        void display(int from = 0, int to = 15);

    private:
        // in total we have 16 bits available.
        // 0-5    => From Square
        // 6-11   => To Square
        // 12-15  => Flags
        //
        // Special cases:
        // capture move => 1000
        // quite move => 0000

        // knight, // 1
        // bishop, // 2
        // rook,   // 3
        // queen,  // 4
        //
        // we make piece - 1 for the promoted piece bits
        //
        // Flags: capture bit - promote bit - promoted piece bits (rook, knight, bishop, queen).
        // promote to knight => 0100
        // promote to bishop => 0101
        // promote to rook => 0110
        // promoto to queen => 0111
        // en-passant special flag => 1001
        std::uint16_t m_data{0};
    };
} // namespace piyon
