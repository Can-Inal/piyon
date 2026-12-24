#include "piyon/core/attacks.hpp"
#include "piyon/core/board.hpp"
#include "piyon/core/enums.hpp"

#include <gtest/gtest.h>

using namespace piyon;

class attacks_test : public ::testing::Test
{
protected:
    static void SetUpTestSuite()
    {
        attacks::init();
    }
};

// Non-sliding pieces.
TEST_F(attacks_test, pawn)
{
    auto result = attacks::pawn(white, e2);

    // attacks are on d3 and f3 for white pawn
    bitboard expected;
    expected.set(d3, f3);

    EXPECT_EQ(result, expected);
    expected.clear(); // clear the entire board

    result = attacks::pawn(black, d7);

    // attacks are on e6 and c6 for black pawn
    expected.set(e6, c6);

    EXPECT_EQ(result, expected);
    expected.clear(); // clear again for the final test

    result = attacks::pawn(white, h2);

    // only attack is g3 for white pawn
    expected.set(g3);

    EXPECT_EQ(result, expected);
}

TEST_F(attacks_test, knight)
{
    auto result = attacks::knight(e4);

    // attacks are on d6, f6, g5, g3, f2, d2, c3 and c5
    bitboard expected;
    expected.set(d6, f6, g5, g3, f2, d2, c3, c5);

    EXPECT_EQ(result, expected);
    expected.clear(); // clear the entire board

    result = attacks::knight(g2);

    // attacks are on h4, f4, e3 and e1
    expected.set(h4, f4, e3, e1);

    EXPECT_EQ(result, expected);
}

TEST_F(attacks_test, king)
{
    auto result = attacks::king(e4);

    // attacks are on d3, e3, f3, d4, f4, d5, e5 and f5
    bitboard expected;
    expected.set(d3, e3, f3, d4, f4, d5, e5, f5);

    EXPECT_EQ(result, expected);
    expected.clear(); // clear the entire board

    result = attacks::king(h1);

    // attacks are on g1, g2 and h2
    expected.set(g1, g2, h2);

    EXPECT_EQ(result, expected);
}

// Non-sliding pieces.
TEST_F(attacks_test, bishop)
{
    bitboard occupancy;
    occupancy.set(d5, f5);

    // attacks are on d3, c2, b1, f3, g2, h1, d5 and f5 as well.
    bitboard expected;
    expected.set(d3, c2, b1, f3, g2, h1, d5, f5);

    auto result = attacks::bishop(e4, occupancy);
    EXPECT_EQ(result, expected);
}

TEST_F(attacks_test, rook)
{
    bitboard occupancy;
    occupancy.set(d5, f5);

    // attacks are on e1, e2, e3, e4 e6, e7, e8, d5 and f5
    bitboard expected;
    expected.set(e1, e2, e3, e4, e6, e7, e8, d5, f5);

    auto result = attacks::rook(e5, occupancy);
    EXPECT_EQ(result, expected);
}

// queen is combination of rook and bishop.
// if both are working correct then we do not need extra test for queen currently.
