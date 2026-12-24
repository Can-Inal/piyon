#pragma once

#include "piyon/core/attacks.hpp"
#include "piyon/core/board.hpp"
#include "piyon/core/enums.hpp"
#include "piyon/core/list.hpp"
#include "piyon/core/move.hpp"
#include "piyon/core/position.hpp"

namespace piyon
{
    enum class generation
    {
        all,
        captures,
        quiets
    };

    enum class legality
    {
        pseudo,
        legal
    };

    class movegen
    {
    public:
        template <generation g, legality l = legality::pseudo>
        [[nodiscard]] static list<move, 256> generate(position& pos)
        {
            list<move, 256> result;

            generate_pieces<knight, g>(pos, result);
            generate_pieces<bishop, g>(pos, result);
            generate_pieces<rook, g>(pos, result);
            generate_pieces<queen, g>(pos, result);
            generate_pieces<king, g>(pos, result);

            generate_pawns<g>(pos, result);

            if constexpr (g != generation::captures)
            {
                generate_castling(pos, result);
            }

            if constexpr (l == legality::legal)
            {
                filter_legal(pos, result);
            }

            return result;
        }

    private:
        template <piece pt, generation g>
        static void generate_pieces(const position& pos, list<move, 256>& moves)
        {
            const auto us = pos.side_to_move();
            const auto friendly = pos.occupancy(us);
            const auto enemy = pos.occupancy(~us);
            const auto occupied = friendly | enemy;

            auto bb = pos.pieces(us, pt);

            bitboard mask;

            if constexpr (g == generation::all)
                mask = ~friendly;
            else if constexpr (g == generation::captures)
                mask = enemy;
            else if constexpr (g == generation::quiets)
                mask = ~occupied;

            while (bb != bitboard{0})
            {
                const auto from = static_cast<square>(bb.lsb_index());
                bb.reset(from);

                bitboard targets;

                if constexpr (pt == knight)
                    targets = attacks::knight(from);
                else if constexpr (pt == bishop)
                    targets = attacks::bishop(from, occupied);
                else if constexpr (pt == rook)
                    targets = attacks::rook(from, occupied);
                else if constexpr (pt == queen)
                    targets = attacks::queen(from, occupied);
                else if constexpr (pt == king)
                    targets = attacks::king(from);

                // pawn generation is done seperately.

                targets = targets & mask;

                while (targets != bitboard{0})
                {
                    const auto to = static_cast<square>(targets.lsb_index());

                    // we do not need to check if the enemy has a piece there. this is already captures or quiets only.
                    if constexpr (g == generation::captures)
                        moves.emplace_back(from, to, capture);
                    else if constexpr (g == generation::quiets)
                        moves.emplace_back(from, to, quiet);

                    // for other flags we will check that as well.
                    else
                    {
                        const auto flags = (enemy & bitboard{1ULL << to}) != bitboard{0} ? capture : quiet;
                        moves.emplace_back(from, to, flags);
                    }

                    targets.reset(to);
                }
            }
        }

        template <generation g>
        static void generate_pawns(const position& pos, list<move, 256>& moves)
        {
            const auto us = pos.side_to_move();
            const auto pawns = pos.pieces(us, pawn);

            const auto friendly = pos.occupancy(us);
            const auto enemy = pos.occupancy(~us);
            const auto occupied = friendly | enemy;
            const auto empty = ~occupied;

            const auto forward = us == white ? north : south;
            const auto eastward = us == white ? north_east : south_east;
            const auto westward = us == white ? north_west : south_west;

            const bitboard promotion_rank{us == white ? rank::R8 : rank::R1};
            const bitboard intermediate_rank{us == white ? rank::R3 : rank::R6};

            // append ordinary pawn moves
            auto add_moves = [&moves](bitboard targets, int offset, int flags)
            {
                while (targets != bitboard{0})
                {
                    const auto to = static_cast<square>(targets.lsb_index());
                    const auto from = to - offset;

                    moves.emplace_back(from, to, flags);

                    targets.reset(to);
                }
            };

            // append all four possible promotions
            auto add_promotions = [&moves](bitboard targets, int offset, int flags)
            {
                while (targets != bitboard{0})
                {
                    const auto to = static_cast<square>(targets.lsb_index());
                    const auto from = to - offset;

                    for (int pt = knight; pt <= queen; ++pt)
                        moves.emplace_back(from, to, flags | promote | pt);

                    targets.reset(to);
                }
            };

            // generate pawn pushes
            if constexpr (g != generation::captures)
            {
                // single pawn pushes
                const auto single_pushes = (us == white ? pawns.shift<north>() : pawns.shift<south>()) & empty;

                add_moves(single_pushes & ~promotion_rank, forward, quiet);
                add_promotions(single_pushes & promotion_rank, forward, quiet);

                // double pawn pushes
                auto double_pushes = single_pushes & intermediate_rank;

                double_pushes = (us == white ? double_pushes.shift<north>() : double_pushes.shift<south>()) & empty;

                add_moves(double_pushes, 2 * forward, double_push);
            }

            // generate pawn captures
            if constexpr (g != generation::quiets)
            {
                const auto east_attacks = us == white ? pawns.shift<north_east>() : pawns.shift<south_east>();

                const auto west_attacks = us == white ? pawns.shift<north_west>() : pawns.shift<south_west>();

                const auto east_captures = east_attacks & enemy;
                const auto west_captures = west_attacks & enemy;

                // ordinary captures
                add_moves(east_captures & ~promotion_rank, eastward, capture);
                add_moves(west_captures & ~promotion_rank, westward, capture);

                // capturing promotions
                add_promotions(east_captures & promotion_rank, eastward, capture);
                add_promotions(west_captures & promotion_rank, westward, capture);

                // en passant captures
                if (pos.en_passant() != no_square)
                {
                    const bitboard target{1ULL << pos.en_passant()};

                    const auto captured_sq = pos.en_passant() - forward;
                    const bitboard captured{1ULL << captured_sq};

                    if ((target & empty) != bitboard{0} && (captured & pos.pieces(~us, pawn)) != bitboard{0})
                    {
                        add_moves(east_attacks & target, eastward, en_passant);
                        add_moves(west_attacks & target, westward, en_passant);
                    }
                }
            }
        }

        static void filter_legal(position& pos, list<move, 256>& moves)
        {
            const auto us = pos.side_to_move();
            std::size_t i = 0;

            while (i < moves.size())
            {
                const auto m = moves[i];
                const auto state = pos.make_move(m);

                const auto illegal = pos.in_check(us);

                pos.unmake_move(m, state);

                if (illegal)
                {
                    moves[i] = moves.back();
                    moves.pop_back();
                }
                else
                {
                    ++i;
                }
            }
        }

        static bool can_castle_kingside(const position& pos, side color)
        {
            const auto rights = color == white ? white_kingside : black_kingside;

            if (!(pos.castling() & rights))
                return false;

            const auto from = color == white ? e1 : e8;
            const auto rook_sq = color == white ? h1 : h8;
            const auto through = from + east;
            const auto to = from + 2 * east;

            // verify the king and rook are on their starting squares
            if ((pos.pieces(color, king) & bitboard{1ULL << from}) == bitboard{0})
                return false;

            if ((pos.pieces(color, rook) & bitboard{1ULL << rook_sq}) == bitboard{0})
                return false;

            // verify the squares between the king and rook are empty
            const bitboard empty_squares{(1ULL << through) | (1ULL << to)};

            if ((pos.occupancy() & empty_squares) != bitboard{0})
                return false;

            // verify the king's path is not attacked
            return !pos.is_attacked(from, ~color) && !pos.is_attacked(through, ~color) && !pos.is_attacked(to, ~color);
        }

        static bool can_castle_queenside(const position& pos, side color)
        {
            const auto rights = color == white ? white_queenside : black_queenside;

            if (!(pos.castling() & rights))
                return false;

            const auto from = color == white ? e1 : e8;
            const auto rook_sq = color == white ? a1 : a8;
            const auto through = from + west;
            const auto to = from + 2 * west;

            // verify the king and rook are on their starting squares
            if ((pos.pieces(color, king) & bitboard{1ULL << from}) == bitboard{0})
                return false;

            if ((pos.pieces(color, rook) & bitboard{1ULL << rook_sq}) == bitboard{0})
                return false;

            // verify the squares between the king and rook are empty
            const bitboard empty_squares{(1ULL << through) | (1ULL << to) | (1ULL << (from + 3 * west))};

            if ((pos.occupancy() & empty_squares) != bitboard{0})
                return false;

            // verify the king's path is not attacked
            return !pos.is_attacked(from, ~color) && !pos.is_attacked(through, ~color) && !pos.is_attacked(to, ~color);
        }

        static void generate_castling(const position& pos, list<move, 256>& moves)
        {
            const auto us = pos.side_to_move();
            const auto from = us == white ? e1 : e8;

            if (can_castle_kingside(pos, us))
                moves.emplace_back(from, from + 2 * east, castle_kingside);

            if (can_castle_queenside(pos, us))
                moves.emplace_back(from, from + 2 * west, castle_queenside);
        }
    };

} // namespace piyon
