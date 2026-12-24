#pragma once

#include "piyon/core/board.hpp"
#include "piyon/core/enums.hpp"
#include "piyon/core/move.hpp"

#include <string>

namespace piyon
{
    class position
    {
    private:
        struct state
        {
            piece captured{no_piece};

            castling_rights castling;
            square en_passant;

            int halfmove_clock;
            int fullmove_number;
        };

    public:
        explicit position(const std::string& fen);

        // Infos
        [[nodiscard]] bitboard occupancy(side color = no_side) const noexcept;
        [[nodiscard]] bitboard pieces(side color, piece pt) const noexcept;
        [[nodiscard]] piece piece_at(square sq) const noexcept;
        [[nodiscard]] side side_at(square sq) const noexcept;
        [[nodiscard]] bool is_attacked(square sq, side by) const noexcept;
        [[nodiscard]] bool in_check(side color) const noexcept;

        // Getters
        [[nodiscard]] side side_to_move() const noexcept;
        [[nodiscard]] castling_rights castling() const noexcept;
        [[nodiscard]] square en_passant() const noexcept;
        [[nodiscard]] int halfmove_clock() const noexcept;
        [[nodiscard]] int fullmove_number() const noexcept;

        // Move functions
        [[nodiscard]] state make_move(piyon::move m);
        void unmake_move(piyon::move m, const state& state);

        // Debug
        void display(std::string_view name = "unnamed") const;

    private:
        // FEN Parsers
        void parse_placement(const std::string& placement);
        void parse_castling_rights(const std::string& castling);

        // piece helpers
        void put_piece(piece p, square sq);
        void remove_piece(piece p, square sq);

    private:
        bitboard m_pieces[2][6];
        bitboard m_occupations[2];

        side m_side_to_move{white};
        castling_rights m_castling_rights{no_castling};
        square m_en_passant{no_square};

        int m_halfmove_clock{0};
        int m_fullmove_number{1};
    };

} // namespace piyon
