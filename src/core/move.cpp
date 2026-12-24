#include "piyon/core/move.hpp"

#include "piyon/core/enums.hpp"

#include <print>

namespace piyon
{
    move::move(square from, square to, int flags)
    {
        m_data = from | (to << 6) | (flags << 12);
    }

    [[nodiscard]] square move::from()
    {
        // Extract bits 0-5.
        return static_cast<square>(m_data & 63);
    }

    [[nodiscard]] square move::to()
    {
        // Extract bits 6-11.
        return static_cast<square>((m_data >> 6) & 63);
    }

    [[nodiscard]] int move::flags()
    {
        // Extract bits 12-15.
        return m_data >> 12;
    }

    [[nodiscard]] piece move::promoted_to()
    {
        // The lower two flag bits encode the promoted piece.
        return is_promote() ? static_cast<piece>(flags() & 3) : no_piece;
    }

    [[nodiscard]] bool move::is_capture()
    {
        // The highest flag bit indicates a capture.
        return (flags() & capture) != 0;
    }

    [[nodiscard]] bool move::is_promote()
    {
        // The third flag bit indicates a promotion.
        return (flags() & promote) != 0;
    }

    [[nodiscard]] bool move::is_enpassant()
    {
        return flags() == en_passant;
    }

    [[nodiscard]] bool move::is_double_push_pawn()
    {
        return flags() == double_push;
    }

    [[nodiscard]] bool move::is_castle()
    {
        return flags() == castle_kingside || flags() == castle_queenside;
    }

    void move::display(int from, int to)
    {
        for (int i = to; i >= from; --i)
        {
            std::print("{}", (m_data >> i) & 1);
        }

        std::print("\n");
    }

} // namespace piyon
