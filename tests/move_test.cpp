#include "piyon/core/enums.hpp"
#include "piyon/core/move.hpp"

#include <gtest/gtest.h>

using namespace piyon;

TEST(move, from_to_squares)
{
    auto move = piyon::move(e2, e4, 0);

    auto expected_from = square::e2;
    auto expected_to = square::e4;

    EXPECT_EQ(move.from(), expected_from);
    EXPECT_EQ(move.to(), expected_to);
}

TEST(move, quite)
{
    auto move = piyon::move(e2, e4, quiet);
    auto expected = 0;

    EXPECT_EQ(move.flags(), expected);
}

TEST(move, capture)
{
    auto move = piyon::move(e2, e4, capture | queen);
    auto expected = true;

    EXPECT_EQ(move.is_capture(), expected);
}

TEST(move, promote)
{
    // QUEEN
    auto move = piyon::move(e2, e4, promote | queen);
    auto expected = 7; // promote queen is 0111 => 7

    EXPECT_EQ(move.flags(), expected);

    // ROOK
    move = piyon::move(e2, e4, promote | rook);
    expected = 6; // promote rook is 0110 => 6

    EXPECT_EQ(move.flags(), expected);

    // BISHOP
    move = piyon::move(e2, e4, promote | bishop);
    expected = 5; // promote rook is 0101 => 5

    EXPECT_EQ(move.flags(), expected);

    // KNIGHT
    move = piyon::move(e2, e4, promote | knight);
    expected = 4; // promote rook is 0100 => 4

    EXPECT_EQ(move.flags(), expected);
}

TEST(move, en_passant)
{
    auto move = piyon::move(e2, e4, en_passant);
    auto expected = 9; // en passant is a special flag equals to 1001 => 9

    EXPECT_EQ(move.flags(), expected);
}

TEST(move, double_push)
{
    auto move = piyon::move(e2, e4, double_push);
    auto expected = 1; // double push is a special flag equals to 0001 => 1

    EXPECT_EQ(move.flags(), expected);
}

TEST(move, castles)
{
    auto move = piyon::move(e2, e4, castle_kingside);
    auto expected = 2; // king side castle is a special flag equals to 0010 => 2

    EXPECT_EQ(move.flags(), expected);

    move = piyon::move(e2, e4, castle_queenside);
    expected = 3; // queen side castle is a special flag equals to 0011 => 3

    EXPECT_EQ(move.flags(), expected);
}
