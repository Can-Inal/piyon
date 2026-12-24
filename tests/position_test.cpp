#include "piyon/core/attacks.hpp"
#include "piyon/core/enums.hpp"
#include "piyon/core/move.hpp"
#include "piyon/core/position.hpp"

#include <gtest/gtest.h>

using namespace piyon;

class position_test : public ::testing::Test
{
protected:
    position pos{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"};

    static void SetUpTestSuite()
    {
        attacks::init();
    }

    // Verify the piece and side on a given square.
    void expect_piece(square sq, piece pt, side color)
    {
        SCOPED_TRACE(to_string(sq));

        EXPECT_EQ(pos.piece_at(sq), pt);
        EXPECT_EQ(pos.side_at(sq), color);
    }

    // Verify that two positions represent the same chess position.
    void expect_same_position(const position& expected, const position& actual)
    {
        for (int i = 0; i < 64; ++i)
        {
            const auto sq = static_cast<square>(i);

            SCOPED_TRACE(to_string(sq));

            EXPECT_EQ(expected.piece_at(sq), actual.piece_at(sq));
            EXPECT_EQ(expected.side_at(sq), actual.side_at(sq));
        }

        EXPECT_EQ(expected.occupancy(white), actual.occupancy(white));
        EXPECT_EQ(expected.occupancy(black), actual.occupancy(black));

        EXPECT_EQ(expected.side_to_move(), actual.side_to_move());
        EXPECT_EQ(expected.castling(), actual.castling());
        EXPECT_EQ(expected.en_passant(), actual.en_passant());
        EXPECT_EQ(expected.halfmove_clock(), actual.halfmove_clock());
        EXPECT_EQ(expected.fullmove_number(), actual.fullmove_number());
    }
};

// Position representation.

TEST_F(position_test, starting_position)
{
    EXPECT_EQ(pos.side_to_move(), white);
    EXPECT_EQ(pos.castling(), all_castling);
    EXPECT_EQ(pos.en_passant(), no_square);
    EXPECT_EQ(pos.halfmove_clock(), 0);
    EXPECT_EQ(pos.fullmove_number(), 1);

    EXPECT_EQ(pos.occupancy(white).popcount(), 16);
    EXPECT_EQ(pos.occupancy(black).popcount(), 16);
    EXPECT_EQ(pos.occupancy(no_side).popcount(), 32);

    expect_piece(a1, rook, white);
    expect_piece(b1, knight, white);
    expect_piece(c1, bishop, white);
    expect_piece(d1, queen, white);
    expect_piece(e1, king, white);

    expect_piece(e2, pawn, white);
    expect_piece(e7, pawn, black);
    expect_piece(e8, king, black);
    expect_piece(e4, no_piece, no_side);
}

// Ordinary moves.

TEST_F(position_test, quiet_move)
{
    const auto original = pos;

    const auto m = move{g1, f3, quiet};
    const auto s = pos.make_move(m);

    expect_piece(g1, no_piece, no_side);
    expect_piece(f3, knight, white);

    EXPECT_EQ(s.captured, no_piece);
    EXPECT_EQ(pos.side_to_move(), black);
    EXPECT_EQ(pos.halfmove_clock(), 1);
    EXPECT_EQ(pos.fullmove_number(), 1);
    EXPECT_EQ(pos.castling(), all_castling);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, multiple_moves)
{
    const auto original = pos;

    const auto m1 = move{g1, f3, quiet};
    const auto s1 = pos.make_move(m1);

    const auto intermediate = pos;

    const auto m2 = move{g8, f6, quiet};
    const auto s2 = pos.make_move(m2);

    expect_piece(f3, knight, white);
    expect_piece(f6, knight, black);

    EXPECT_EQ(pos.side_to_move(), white);
    EXPECT_EQ(pos.halfmove_clock(), 2);
    EXPECT_EQ(pos.fullmove_number(), 2);

    pos.unmake_move(m2, s2);

    expect_same_position(intermediate, pos);

    pos.unmake_move(m1, s1);

    expect_same_position(original, pos);
}

TEST_F(position_test, single_pawn_push)
{
    const auto original = pos;

    const auto m = move{e2, e3, quiet};
    const auto s = pos.make_move(m);

    expect_piece(e2, no_piece, no_side);
    expect_piece(e3, pawn, white);

    EXPECT_EQ(pos.en_passant(), no_square);
    EXPECT_EQ(pos.halfmove_clock(), 0);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, capture)
{
    pos = position{"4k3/8/8/3p4/4P3/8/8/4K3 w - - 12 20"};

    const auto original = pos;

    const auto m = move{e4, d5, capture};
    const auto s = pos.make_move(m);

    expect_piece(e4, no_piece, no_side);
    expect_piece(d5, pawn, white);

    EXPECT_EQ(s.captured, pawn);
    EXPECT_EQ(pos.occupancy(black).popcount(), 1);
    EXPECT_EQ(pos.halfmove_clock(), 0);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, non_pawn_capture)
{
    pos = position{"4k3/8/8/8/4p3/8/8/4R1K1 w - - 12 20"};

    const auto original = pos;

    const auto m = move{e1, e4, capture};
    const auto s = pos.make_move(m);

    expect_piece(e1, no_piece, no_side);
    expect_piece(e4, rook, white);

    EXPECT_EQ(s.captured, pawn);
    EXPECT_EQ(pos.halfmove_clock(), 0);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

// Double pawn pushes and en passant.

TEST_F(position_test, double_pawn_push)
{
    const auto original = pos;

    const auto m1 = move{e2, e4, double_push};
    const auto s1 = pos.make_move(m1);

    expect_piece(e4, pawn, white);

    EXPECT_EQ(pos.en_passant(), e3);
    EXPECT_EQ(pos.halfmove_clock(), 0);

    const auto intermediate = pos;

    const auto m2 = move{d7, d5, double_push};
    const auto s2 = pos.make_move(m2);

    expect_piece(d5, pawn, black);

    EXPECT_EQ(pos.en_passant(), d6);
    EXPECT_EQ(pos.fullmove_number(), 2);

    pos.unmake_move(m2, s2);

    expect_same_position(intermediate, pos);

    pos.unmake_move(m1, s1);

    expect_same_position(original, pos);
}

TEST_F(position_test, en_passant_expiration)
{
    const auto m1 = move{e2, e4, double_push};
    [[maybe_unused]] const auto s1 = pos.make_move(m1);

    EXPECT_EQ(pos.en_passant(), e3);

    const auto original = pos;

    const auto m2 = move{g8, f6, quiet};
    const auto s2 = pos.make_move(m2);

    EXPECT_EQ(pos.en_passant(), no_square);

    pos.unmake_move(m2, s2);

    expect_same_position(original, pos);
}

TEST_F(position_test, white_en_passant)
{
    pos = position{"4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 20"};

    const auto original = pos;

    const auto m = move{e5, d6, en_passant};
    const auto s = pos.make_move(m);

    expect_piece(e5, no_piece, no_side);
    expect_piece(d5, no_piece, no_side);
    expect_piece(d6, pawn, white);

    EXPECT_EQ(s.captured, pawn);
    EXPECT_EQ(pos.en_passant(), no_square);
    EXPECT_EQ(pos.halfmove_clock(), 0);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, black_en_passant)
{
    pos = position{"4k3/8/8/8/3Pp3/8/8/4K3 b - d3 0 20"};

    const auto original = pos;

    const auto m = move{e4, d3, en_passant};
    const auto s = pos.make_move(m);

    expect_piece(e4, no_piece, no_side);
    expect_piece(d4, no_piece, no_side);
    expect_piece(d3, pawn, black);

    EXPECT_EQ(s.captured, pawn);
    EXPECT_EQ(pos.en_passant(), no_square);
    EXPECT_EQ(pos.halfmove_clock(), 0);
    EXPECT_EQ(pos.fullmove_number(), 21);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

// Promotions.

TEST_F(position_test, white_promotion)
{
    pos = position{"4k3/P7/8/8/8/8/8/4K3 w - - 15 20"};

    const auto original = pos;

    for (const auto pt : {knight, bishop, rook, queen})
    {
        SCOPED_TRACE(static_cast<int>(pt));

        const auto m = move{a7, a8, promote | pt};
        const auto s = pos.make_move(m);

        expect_piece(a7, no_piece, no_side);
        expect_piece(a8, pt, white);

        EXPECT_EQ(s.captured, no_piece);
        EXPECT_EQ(pos.halfmove_clock(), 0);

        pos.unmake_move(m, s);

        expect_same_position(original, pos);
    }
}

TEST_F(position_test, black_promotion)
{
    pos = position{"4k3/8/8/8/8/8/p7/4K3 b - - 15 20"};

    const auto original = pos;

    for (const auto pt : {knight, bishop, rook, queen})
    {
        SCOPED_TRACE(static_cast<int>(pt));

        const auto m = move{a2, a1, promote | pt};
        const auto s = pos.make_move(m);

        expect_piece(a2, no_piece, no_side);
        expect_piece(a1, pt, black);

        EXPECT_EQ(s.captured, no_piece);
        EXPECT_EQ(pos.halfmove_clock(), 0);
        EXPECT_EQ(pos.fullmove_number(), 21);

        pos.unmake_move(m, s);

        expect_same_position(original, pos);
    }
}

TEST_F(position_test, promotion_capture)
{
    pos = position{"r3k3/1P6/8/8/8/8/8/4K3 w q - 0 20"};

    const auto original = pos;

    for (const auto pt : {knight, bishop, rook, queen})
    {
        SCOPED_TRACE(static_cast<int>(pt));

        const auto m = move{b7, a8, capture | (promote | pt)};
        const auto s = pos.make_move(m);

        expect_piece(b7, no_piece, no_side);
        expect_piece(a8, pt, white);

        EXPECT_EQ(s.captured, rook);
        EXPECT_EQ(pos.castling(), no_castling);
        EXPECT_EQ(pos.halfmove_clock(), 0);

        pos.unmake_move(m, s);

        expect_same_position(original, pos);
    }
}

// Castling.

TEST_F(position_test, white_kingside_castling)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};

    const auto original = pos;

    const auto m = move{e1, g1, castle_kingside};
    const auto s = pos.make_move(m);

    expect_piece(e1, no_piece, no_side);
    expect_piece(h1, no_piece, no_side);
    expect_piece(g1, king, white);
    expect_piece(f1, rook, white);

    EXPECT_EQ(pos.castling(), black_castling);
    EXPECT_EQ(pos.halfmove_clock(), 1);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, white_queenside_castling)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};

    const auto original = pos;

    const auto m = move{e1, c1, castle_queenside};
    const auto s = pos.make_move(m);

    expect_piece(e1, no_piece, no_side);
    expect_piece(a1, no_piece, no_side);
    expect_piece(c1, king, white);
    expect_piece(d1, rook, white);

    EXPECT_EQ(pos.castling(), black_castling);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, black_kingside_castling)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1"};

    const auto original = pos;

    const auto m = move{e8, g8, castle_kingside};
    const auto s = pos.make_move(m);

    expect_piece(e8, no_piece, no_side);
    expect_piece(h8, no_piece, no_side);
    expect_piece(g8, king, black);
    expect_piece(f8, rook, black);

    EXPECT_EQ(pos.castling(), white_castling);
    EXPECT_EQ(pos.fullmove_number(), 2);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, black_queenside_castling)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1"};

    const auto original = pos;

    const auto m = move{e8, c8, castle_queenside};
    const auto s = pos.make_move(m);

    expect_piece(e8, no_piece, no_side);
    expect_piece(a8, no_piece, no_side);
    expect_piece(c8, king, black);
    expect_piece(d8, rook, black);

    EXPECT_EQ(pos.castling(), white_castling);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

// Castling rights.

TEST_F(position_test, king_move_castling_rights)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};

    const auto original = pos;

    const auto m = move{e1, e2, quiet};
    const auto s = pos.make_move(m);

    EXPECT_EQ(pos.castling(), black_castling);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, rook_move_castling_rights)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};

    const auto original = pos;

    const auto m = move{h1, h2, quiet};
    const auto s = pos.make_move(m);

    EXPECT_EQ(pos.castling(), white_queenside | black_castling);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, rook_capture_castling_rights)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};

    const auto original = pos;

    const auto m = move{a1, a8, capture};
    const auto s = pos.make_move(m);

    expect_piece(a8, rook, white);

    EXPECT_EQ(s.captured, rook);
    EXPECT_EQ(pos.castling(), kingside_castling);

    pos.unmake_move(m, s);

    expect_same_position(original, pos);
}

TEST_F(position_test, castling_rights_are_not_regained)
{
    pos = position{"r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"};

    const auto original = pos;

    const auto m1 = move{h1, h2, quiet};
    const auto s1 = pos.make_move(m1);

    const auto m2 = move{h8, h7, quiet};
    const auto s2 = pos.make_move(m2);

    const auto m3 = move{h2, h1, quiet};
    const auto s3 = pos.make_move(m3);

    EXPECT_EQ(pos.castling(), queenside_castling);

    pos.unmake_move(m3, s3);
    pos.unmake_move(m2, s2);
    pos.unmake_move(m1, s1);

    expect_same_position(original, pos);
}
