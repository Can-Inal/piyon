#include "piyon/core/board.hpp"
#include "piyon/core/enums.hpp"

#include <gtest/gtest.h>

using namespace piyon;

TEST(board, set_square)
{
    bitboard board{1 << e1};

    // E1 is 4th square in the board.
    // it should represent 2^4 = 16.
    bitboard expected{16};

    EXPECT_EQ(board, expected);
}
