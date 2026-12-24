#include "piyon/core/board.hpp"

#include <iostream>

namespace piyon
{
    void bitboard::display(std::string_view debug) const
    {
        std::cout << "\n    +--------------------------+\n";
        std::cout << "    | Bitboard: " << debug;
        std::cout << "\n    +--------------------------+\n";
        for (int rank = 7; rank >= 0; --rank)
        {
            std::cout << "  \t" << (rank + 1) << " |";
            for (int file = 0; file < 8; ++file)
            {
                int square = rank * 8 + file;
                bool is_set = (m_bitboard >> square) & 1ULL;
                std::cout << " " << (is_set ? '1' : '0');
            }
            std::cout << " |\n";
        }
        std::cout << "    +--------------------------+\n";
        std::cout << "            a b c d e f g h\n";
        std::cout << "\n";

        std::cout << "    Hex value: " << std::hex << m_bitboard << std::dec << "\n";
        std::cout << "    Int value: " << m_bitboard << "\n";
        std::cout << "    +--------------------------+\n\n\n";
    }
} // namespace piyon
