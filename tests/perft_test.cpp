#include "piyon/core/attacks.hpp"
#include "piyon/core/position.hpp"
#include "piyon/utils/perft.hpp"
#include "piyon/utils/threading.hpp"

#include <cstdint>
#include <gtest/gtest.h>
#include <initializer_list>

using namespace piyon;

class perft_test : public ::testing::Test
{
protected:
    static void SetUpTestSuite()
    {
        attacks::init();
    }

    // Verify perft results at increasing depths, starting from depth 0.
    void expect_perft(const char* fen, std::initializer_list<std::uint64_t> expected)
    {
        position pos{fen};
        int depth = 0;

        for (const auto nodes : expected)
        {
            SCOPED_TRACE(depth);

            ASSERT_EQ(perft(pos, depth), nodes);

            ++depth;
        }
    }
};

// Standard perft positions.

TEST_F(perft_test, starting_position)
{
    expect_perft("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", {1, 20, 400, 8902, 197281});
}

TEST_F(perft_test, kiwipete)
{
    expect_perft("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", {1, 48, 2039, 97862, 4085603});
}

TEST_F(perft_test, position_3)
{
    expect_perft("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", {1, 14, 191, 2812, 43238});
}

TEST_F(perft_test, position_4)
{
    expect_perft("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", {1, 6, 264, 9467, 422333});
}

TEST_F(perft_test, position_4_mirrored)
{
    expect_perft("r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1", {1, 6, 264, 9467, 422333});
}

TEST_F(perft_test, position_5)
{
    expect_perft("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", {1, 44, 1486, 62379, 2103487});
}

TEST_F(perft_test, position_6)
{
    expect_perft("r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", {1, 46, 2079, 89890, 3894594});
}

// Terminal positions.

TEST_F(perft_test, checkmate)
{
    position pos{"7k/6Q1/5K2/8/8/8/8/8 b - - 0 1"};

    EXPECT_TRUE(pos.in_check(black));

    EXPECT_EQ(perft(pos, 0), 1);
    EXPECT_EQ(perft(pos, 1), 0);
    EXPECT_EQ(perft(pos, 2), 0);
}

TEST_F(perft_test, stalemate)
{
    position pos{"7k/5Q2/6K1/8/8/8/8/8 b - - 0 1"};

    EXPECT_FALSE(pos.in_check(black));

    EXPECT_EQ(perft(pos, 0), 1);
    EXPECT_EQ(perft(pos, 1), 0);
    EXPECT_EQ(perft(pos, 2), 0);
}

// Parallel perft.

TEST_F(perft_test, parallel_matches_serial)
{
    position pos{"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"};

    thread_pool pool{4};

    for (int depth = 0; depth <= 4; ++depth)
    {
        SCOPED_TRACE(depth);

        const auto serial = perft(pos, depth);
        const auto parallel = perft(pos, depth, pool);

        ASSERT_EQ(parallel, serial);
    }
}

// Extended perft tests.
// Disabled by default because they are computationally expensive.

TEST_F(perft_test, DISABLED_deep_kiwipete)
{
    position pos{"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"};

    thread_pool pool{8};

    EXPECT_EQ(perft(pos, 5, pool), 193690690ULL);
}
