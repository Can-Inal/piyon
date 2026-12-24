#include "piyon/core/position.hpp"

#include "piyon/core/attacks.hpp"
#include "piyon/core/board.hpp"
#include "piyon/core/enums.hpp"

#include <cctype>
#include <print>
#include <sstream>
#include <stdexcept>

namespace piyon
{
    int parse_number(const std::string& value, int minimum);
    [[nodiscard]] constexpr castling_rights rights_lost_on(square sq) noexcept;

    position::position(const std::string& fen)
    {
        // create the local variables for parsing fen
        std::stringstream notation(fen);
        std::string placement, side_to_move, castling, en_passant_target, halfmove_clock, fullmove_number;

        // parse fen into the local variables
        if (!(notation >> placement >> side_to_move >> castling >> en_passant_target >> halfmove_clock >> fullmove_number))
            throw std::invalid_argument("Invalid FEN notation");

        std::string extra;
        if (notation >> extra)
            throw std::invalid_argument("Unexpected FEN field");

        // placement
        parse_placement(placement);

        // side to move
        if (side_to_move != "w" && side_to_move != "b")
            throw std::invalid_argument("Invalid side to move");

        m_side_to_move = side_to_move == "w" ? white : black;

        // castling rights
        parse_castling_rights(castling);

        // en passant target
        m_en_passant = from_string(en_passant_target);

        if (en_passant_target != "-")
        {
            const char expected_rank = m_side_to_move == white ? '6' : '3';

            if (en_passant_target.size() != 2 || en_passant_target[1] != expected_rank)
                throw std::invalid_argument("Invalid en passant target");
        }

        // halfmove clock and fullmove number
        m_halfmove_clock = parse_number(halfmove_clock, 0);
        m_fullmove_number = parse_number(fullmove_number, 1);
    }

    [[nodiscard]] bitboard position::occupancy(side color) const noexcept
    {
        if (color == no_side)
            return occupancy(white) | occupancy(black);

        bitboard result{0};

        for (const auto& bb : m_pieces[color])
            result = result | bb;

        return result;
    }

    [[nodiscard]] bitboard position::pieces(side color, piece pt) const noexcept
    {
        return m_pieces[color][pt];
    }

    [[nodiscard]] piece position::piece_at(square sq) const noexcept
    {
        if (sq < 0 || sq >= 64)
            return no_piece;

        const bitboard bb{1ULL << sq};

        for (int i = knight; i < no_piece; ++i)
        {
            if ((m_pieces[white][i] & bb) != bitboard{0})
                return static_cast<piece>(i);

            if ((m_pieces[black][i] & bb) != bitboard{0})
                return static_cast<piece>(i);
        }

        return no_piece;
    }

    [[nodiscard]] side position::side_at(square sq) const noexcept
    {
        if (sq < 0 || sq >= 64)
            return no_side;

        const bitboard bb{1ULL << sq};

        if ((occupancy(white) & bb) != bitboard{0})
            return white;

        if ((occupancy(black) & bb) != bitboard{0})
            return black;

        return no_side;
    }

    [[nodiscard]] bool position::is_attacked(square sq, side by) const noexcept
    {
        // Pawn attacks require a reverse direction lookup.
        if ((attacks::pawn(~by, sq) & m_pieces[by][pawn]) != bitboard{0})
            return true;

        if ((attacks::king(sq) & m_pieces[by][king]) != bitboard{0})
            return true;

        if ((attacks::knight(sq) & m_pieces[by][knight]) != bitboard{0})
            return true;

        // Sliding piece attacks.
        const auto occupied = occupancy();

        const auto diagonal = m_pieces[by][bishop] | m_pieces[by][queen];
        const auto orthogonal = m_pieces[by][rook] | m_pieces[by][queen];

        if ((attacks::bishop(sq, occupied) & diagonal) != bitboard{0})
            return true;

        if ((attacks::rook(sq, occupied) & orthogonal) != bitboard{0})
            return true;

        return false;
    }

    [[nodiscard]] bool position::in_check(side color) const noexcept
    {
        const auto king_square = static_cast<square>(m_pieces[color][king].lsb_index());

        return is_attacked(king_square, ~color);
    }

    [[nodiscard]] side position::side_to_move() const noexcept
    {
        return m_side_to_move;
    }

    [[nodiscard]] castling_rights position::castling() const noexcept
    {
        return m_castling_rights;
    }

    [[nodiscard]] square position::en_passant() const noexcept
    {
        return m_en_passant;
    }

    [[nodiscard]] int position::halfmove_clock() const noexcept
    {
        return m_halfmove_clock;
    }

    [[nodiscard]] int position::fullmove_number() const noexcept
    {
        return m_fullmove_number;
    }

    [[nodiscard]] position::state position::make_move(piyon::move m)
    {
        // determine the captured square and moving piece
        const auto captured_sq = m.is_enpassant() ? m.to() + (m_side_to_move == white ? south : north) : m.to();

        const auto moving_piece = piece_at(m.from());

        // create the state
        auto s = state{};
        s.captured = piece_at(captured_sq);
        s.castling = m_castling_rights;
        s.en_passant = m_en_passant;
        s.fullmove_number = m_fullmove_number;
        s.halfmove_clock = m_halfmove_clock;

        // remove the captured piece
        if (s.captured != no_piece)
            m_pieces[~m_side_to_move][s.captured].reset(captured_sq);

        // move the piece, handling promotion if necessary
        remove_piece(moving_piece, m.from());
        put_piece(m.is_promote() ? m.promoted_to() : moving_piece, m.to());

        // move the rook when castling
        if (m.flags() == castle_kingside)
        {
            remove_piece(rook, m.to() + east);
            put_piece(rook, m.to() + west);
        }
        else if (m.flags() == castle_queenside)
        {
            remove_piece(rook, m.to() + 2 * west);
            put_piece(rook, m.to() + east);
        }

        // update castling rights
        const auto lost_rights = rights_lost_on(m.from()) | rights_lost_on(m.to());
        m_castling_rights = static_cast<castling_rights>(m_castling_rights & ~lost_rights);

        // update halfmove clock
        if (moving_piece == pawn || s.captured != no_piece)
            m_halfmove_clock = 0;
        else
            ++m_halfmove_clock;

        // update fullmove number
        if (m_side_to_move == black)
            ++m_fullmove_number;

        // update en passant target
        m_en_passant = m.is_double_push_pawn() ? m.from() + (m_side_to_move == white ? north : south) : no_square;

        // change side to move
        m_side_to_move = ~m_side_to_move;

        return s;
    }

    void position::unmake_move(piyon::move m, const state& state)
    {
        // restore side to move
        m_side_to_move = ~m_side_to_move;

        // determine the captured square and moved piece
        const auto captured_sq = m.is_enpassant() ? m.to() + (m_side_to_move == white ? south : north) : m.to();

        const auto moved_piece = piece_at(m.to());

        // move played piece back, reversing promotion if necessary
        remove_piece(moved_piece, m.to());
        put_piece(m.is_promote() ? pawn : moved_piece, m.from());

        // restore the rook when castling
        if (m.flags() == castle_kingside)
        {
            remove_piece(rook, m.to() + west);
            put_piece(rook, m.to() + east);
        }
        else if (m.flags() == castle_queenside)
        {
            remove_piece(rook, m.to() + east);
            put_piece(rook, m.to() + 2 * west);
        }

        // bring back the captured piece
        if (state.captured != no_piece)
            m_pieces[~m_side_to_move][state.captured].set(captured_sq);

        // restore previous state
        m_castling_rights = state.castling;
        m_en_passant = state.en_passant;
        m_fullmove_number = state.fullmove_number;
        m_halfmove_clock = state.halfmove_clock;
    }

    void position::display(std::string_view name) const
    {
        constexpr char symbols[2][6] = {{'N', 'B', 'R', 'Q', 'K', 'P'}, {'n', 'b', 'r', 'q', 'k', 'p'}};

        // these characters are generated by AI.
        // clang-format off
        constexpr auto top    = "    ┌───┬───┬───┬───┬───┬───┬───┬───┐";
        constexpr auto middle = "    ├───┼───┼───┼───┼───┼───┼───┼───┤";
        constexpr auto bottom = "    └───┴───┴───┴───┴───┴───┴───┴───┘";
        // clang-format on

        std::println("\n    Position: {}\n", name);
        std::println("{}", top);

        for (int rank = 7; rank >= 0; --rank)
        {
            std::print("  {} ", rank + 1);

            for (int file = 0; file < 8; ++file)
            {
                const bitboard bb{1ULL << (rank * 8 + file)};
                char symbol = ' ';

                for (int color = 0; color < 2 && symbol == ' '; ++color)
                {
                    for (int pt = 0; pt < 6; ++pt)
                    {
                        if ((m_pieces[color][pt] & bb) != bitboard{0})
                        {
                            symbol = symbols[color][pt];
                            break;
                        }
                    }
                }

                std::print("│ {} ", symbol);
            }

            std::println("│");
            std::println("{}", rank == 0 ? bottom : middle);
        }

        std::println("      a   b   c   d   e   f   g   h\n");

        std::string castling;

        if (m_castling_rights & white_kingside)
            castling += 'K';
        if (m_castling_rights & white_queenside)
            castling += 'Q';
        if (m_castling_rights & black_kingside)
            castling += 'k';
        if (m_castling_rights & black_queenside)
            castling += 'q';

        std::println("    {:<17} {}", "Side to move:", m_side_to_move == white ? "White" : "Black");
        std::println("    {:<17} {}", "Castling:", castling.empty() ? "-" : castling);
        std::println("    {:<17} {}", "En passant:", m_en_passant == no_square ? "-" : to_string(m_en_passant));
        std::println("    {:<17} {}", "Halfmove clock:", m_halfmove_clock);
        std::println("    {:<17} {}\n", "Fullmove number:", m_fullmove_number);
    }
    void position::parse_placement(const std::string& placement)
    {
        int rank = 7, file = 0;

        for (const char c : placement)
        {
            if (c == '/')
            {
                if (file != 8 || rank == 0)
                    throw std::invalid_argument("Invalid FEN rank");

                --rank;
                file = 0;
                continue;
            }

            // Skip empty squares.
            if (c >= '1' && c <= '8')
            {
                file += c - '0';

                if (file > 8)
                    throw std::invalid_argument("Invalid FEN file");

                continue;
            }

            if (file >= 8)
                throw std::invalid_argument("Invalid FEN square");

            const side color = std::isupper(static_cast<unsigned char>(c)) ? white : black;

            piece pt = no_piece;

            // clang-format off
            switch (std::tolower(static_cast<unsigned char>(c)))
            {
                case 'p': pt = pawn; break;
                case 'n': pt = knight; break;
                case 'b': pt = bishop; break;
                case 'r': pt = rook; break;
                case 'q': pt = queen; break;
                case 'k': pt = king; break;

                default: throw std::invalid_argument("Invalid FEN piece");
            }
            // clang-format on

            m_pieces[color][pt].set(static_cast<square>(rank * 8 + file));
            ++file;
        }

        if (rank != 0 || file != 8)
            throw std::invalid_argument("Invalid FEN placement");
    }

    void position::parse_castling_rights(const std::string& castling)
    {
        m_castling_rights = no_castling;

        if (castling == "-")
            return;

        for (const char c : castling)
        {
            castling_rights rights = no_castling;

            // clang-format off
            switch (c)
            {
                case 'K': rights = white_kingside; break;
                case 'Q': rights = white_queenside; break;
                case 'k': rights = black_kingside; break;
                case 'q': rights = black_queenside; break;

                default: throw std::invalid_argument("Invalid castling rights");
            }
            // clang-format on

            if (m_castling_rights & rights)
                throw std::invalid_argument("Duplicate castling rights");

            m_castling_rights |= rights;
        }
    }

    void position::put_piece(piece p, square sq)
    {
        m_pieces[m_side_to_move][p].set(sq);
    }

    void position::remove_piece(piece p, square sq)
    {
        m_pieces[m_side_to_move][p].reset(sq);
    }

    int parse_number(const std::string& value, int minimum)
    {
        if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
            throw std::invalid_argument("Invalid FEN number");

        const int number = std::stoi(value);

        if (number < minimum)
            throw std::invalid_argument("FEN number out of range");

        return number;
    }

    [[nodiscard]] constexpr castling_rights rights_lost_on(square sq) noexcept
    {
        // clang-format off
    switch (sq)
    {
        case e1: return white_castling;
        case a1: return white_queenside;
        case h1: return white_kingside;

        case e8: return black_castling;
        case a8: return black_queenside;
        case h8: return black_kingside;

        default: return no_castling;
    }
        // clang-format on
    }

} // namespace piyon
