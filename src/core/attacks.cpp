#include "piyon/core/attacks.hpp"

#include "piyon/core/board.hpp"
#include "piyon/core/enums.hpp"
#include "piyon/core/magics.hpp"

namespace piyon
{
    static bitboard pawn_attacks[2][64];
    static bitboard knight_attacks[64];
    static bitboard king_attacks[64];

    static bitboard bishop_attacks[64][512];
    static bitboard rook_attacks[64][4096];

    // these masks will be used to create relevant occupancies.
    static bitboard bishop_masks[64];
    static bitboard rook_masks[64];

    // shifts are the count of relevant occupancies squares.
    static int bishop_shifts[64];
    static int rook_shifts[64];

    /**
     * @brief Generates the relevant occupancy mask along a direction.
     * The originating square and the final square of the ray are excluded.
     */
    template <direction d>
    constexpr void ray_mask(int sq, bitboard& mask) noexcept
    {
        constexpr int df = (d == east || d == north_east || d == south_east) ? 1 : (d == west || d == north_west || d == south_west) ? -1 : 0;
        constexpr int dr = (d == north || d == north_east || d == north_west) ? 1 : (d == south || d == south_east || d == south_west) ? -1 : 0;
        static_assert(df != 0 || dr != 0, "Invalid direction");

        auto inside = [](int file, int rank)
        {
            return file >= 0 && file < 8 && rank >= 0 && rank < 8;
        };

        for (int file = sq % 8 + df, rank = sq / 8 + dr; inside(file, rank) && inside(file + df, rank + dr); file += df, rank += dr)
        {
            mask.set(static_cast<square>(rank * 8 + file));
        }
    }

    /**
     * @brief Generates attacks along the specified direction.
     * The ray terminates at the first blocker or board boundary.
     * The first blocking square is included in the attack set.
     */
    template <direction d>
    constexpr bitboard ray_attacks(int sq, bitboard occupancy) noexcept
    {
        bitboard result{0};
        bitboard current{1ULL << sq};

        while (true)
        {
            current = current.shift<d>();

            if (current == bitboard{0})
                break;

            result = result | current;

            if ((current & occupancy) != bitboard{0})
                break;
        }

        return result;
    }

    void attacks::init()
    {
        for (int sq = 0; sq < 64; ++sq)
        {
            const bitboard bb{1ULL << sq};

            // shift is not an in-place operation.
            // We can use the same bb bitboard over and over again without clearing.

            // pawn attacks
            pawn_attacks[white][sq] = bb.shift<north_east>() | bb.shift<north_west>();
            pawn_attacks[black][sq] = bb.shift<south_east>() | bb.shift<south_west>();

            // knight attacks
            knight_attacks[sq] = bb.shift<north>().shift<north_east>() | bb.shift<north>().shift<north_west>() | // north
                                 bb.shift<south>().shift<south_east>() | bb.shift<south>().shift<south_west>() | // south
                                 bb.shift<west>().shift<north_west>() | bb.shift<west>().shift<south_west>() |   // west
                                 bb.shift<east>().shift<south_east>() | bb.shift<east>().shift<north_east>();    // east

            // king attacks
            king_attacks[sq] = bb.shift<north>() | bb.shift<south>() | bb.shift<east>() | bb.shift<west>() | // 4 main directions
                               bb.shift<north_west>() | bb.shift<north_east>() |                             // north west, east
                               bb.shift<south_west>() | bb.shift<south_east>();                              // south west, east

            // Generating masks for relevant occupancy bitboards.
            // Bishop mask generation
            ray_mask<north_east>(sq, bishop_masks[sq]);
            ray_mask<north_west>(sq, bishop_masks[sq]);
            ray_mask<south_west>(sq, bishop_masks[sq]);
            ray_mask<south_east>(sq, bishop_masks[sq]);

            // Rook mask generation
            ray_mask<north>(sq, rook_masks[sq]);
            ray_mask<south>(sq, rook_masks[sq]);
            ray_mask<west>(sq, rook_masks[sq]);
            ray_mask<east>(sq, rook_masks[sq]);

            // bishop and rook shifts generation
            bishop_shifts[sq] = 64 - bishop_masks[sq].popcount();
            rook_shifts[sq] = 64 - rook_masks[sq].popcount();

            init_magics(sq, true);
            init_magics(sq, false);

            // generate magics again if a huge update happens.
            // // generate the magics for bishop
            // generate_magics(sq, true);
            // // generate the magics for rooks
            // generate_magics(sq, false);
        }
    }

    bitboard attacks::pawn(side side, square sq) noexcept
    {
        return pawn_attacks[side][sq];
    }

    bitboard attacks::knight(square sq) noexcept
    {
        return knight_attacks[sq];
    }

    bitboard attacks::king(square sq) noexcept
    {
        return king_attacks[sq];
    }

    bitboard attacks::rook(square sq, bitboard occupancy) noexcept
    {
        const auto relevant = (occupancy & rook_masks[sq]).value();
        const auto index = (relevant * rook_magics[sq]) >> rook_shifts[sq];

        return rook_attacks[sq][index];
    }

    bitboard attacks::bishop(square sq, bitboard occupancy) noexcept
    {
        const auto relevant = (occupancy & bishop_masks[sq]).value();
        const auto index = (relevant * bishop_magics[sq]) >> bishop_shifts[sq];

        return bishop_attacks[sq][index];
    }

    bitboard attacks::queen(square sq, bitboard occupancy) noexcept
    {
        // queen is simply union of bishop and rook attacks
        return bishop(sq, occupancy) | rook(sq, occupancy);
    }

    constexpr bitboard rook_attacks_on_the_fly(int sq, bitboard occupancy) noexcept
    {
        return ray_attacks<north>(sq, occupancy) | // north
               ray_attacks<south>(sq, occupancy) | // south
               ray_attacks<east>(sq, occupancy) |  // east
               ray_attacks<west>(sq, occupancy);   // west
    }

    constexpr bitboard bishop_attacks_on_the_fly(int sq, bitboard occupancy) noexcept
    {
        return ray_attacks<north_east>(sq, occupancy) | // north east
               ray_attacks<north_west>(sq, occupancy) | // north west
               ray_attacks<south_east>(sq, occupancy) | // south east
               ray_attacks<south_west>(sq, occupancy);  // south west
    }

    void attacks::init_magics(int sq, bool is_bishop) noexcept
    {
        const auto mask = is_bishop ? bishop_masks[sq] : rook_masks[sq];
        const auto magic = is_bishop ? bishop_magics[sq] : rook_magics[sq];
        const auto shift = is_bishop ? bishop_shifts[sq] : rook_shifts[sq];

        auto* table = is_bishop ? bishop_attacks[sq] : rook_attacks[sq];
        bitboard subset;

        do
        {
            const auto index = (subset * magic).value() >> shift;
            table[index] = is_bishop ? bishop_attacks_on_the_fly(sq, subset) : rook_attacks_on_the_fly(sq, subset);
            subset = (subset - mask) & mask;
        }
        while (subset != bitboard{0});
    }

    // THIS ONE FUNCTION GENERATES THE MAGICS AND INITS THEM.
    // UNCOMMENT IT IF YOU NEED NEW MAGICS.
    // void attacks::generate_magics(int sq, bool is_bishop)
    // {
    //     bitboard b[4096], a[4096], used[4096];
    //
    //     const auto mask = is_bishop ? bishop_masks[sq] : rook_masks[sq];
    //     const auto n = mask.popcount();
    //     const auto size = 1 << n;
    //
    //     auto& magic = is_bishop ? bishop_magics[sq] : rook_magics[sq];
    //     auto* table = is_bishop ? bishop_attacks[sq] : rook_attacks[sq];
    //     const auto shift = is_bishop ? bishop_shifts[sq] : rook_shifts[sq];
    //
    //     // Generate the next occupancy subset using Carry-Rippler.
    //     auto next_subset = [mask](bitboard subset)
    //     {
    //         return bitboard{subset.value() - mask.value()} & mask;
    //     };
    //
    //     // Transform an occupancy into its magic index.
    //     auto transform = [shift](bitboard occupancy, auto candidate)
    //     {
    //         return (occupancy * candidate).value() >> shift;
    //     };
    //
    //     // Generate sparse random numbers with a reproducible seed.
    //     std::mt19937_64 rng{0xC0FFEEULL + 2ULL * sq + is_bishop};
    //
    //     auto random_sparse = [&rng]()
    //     {
    //         const auto r1 = rng();
    //         const auto r2 = rng();
    //         const auto r3 = rng();
    //
    //         return r1 & r2 & r3;
    //     };
    //
    //     // Generate all possible occupancies and reference attacks.
    //     bitboard subset;
    //     int i = 0;
    //
    //     do
    //     {
    //         b[i] = subset;
    //         a[i] = is_bishop ? bishop_attacks_on_the_fly(sq, subset) : rook_attacks_on_the_fly(sq, subset);
    //         subset = next_subset(subset);
    //         ++i;
    //     }
    //     while (subset != bitboard{0});
    //
    //     // Search for a valid magic number.
    //     for (int k = 0; k < 100'000'000; ++k)
    //     {
    //         const auto candidate = random_sparse();
    //
    //         // Skip candidates with insufficient high-bit distribution.
    //         const auto high_bits = (mask * candidate) & bitboard{0xFF00000000000000ULL};
    //
    //         if (high_bits.popcount() < 6)
    //             continue;
    //
    //         // Clear the temporary attack table.
    //         std::fill_n(used, size, bitboard{0});
    //         bool fail = false;
    //
    //         // Validate the candidate against every possible occupancy.
    //         for (int i = 0; i < size; ++i)
    //         {
    //             const auto j = transform(b[i], candidate);
    //
    //             if (used[j] == bitboard{0})
    //             {
    //                 used[j] = a[i];
    //             }
    //             else if (used[j] != a[i])
    //             {
    //                 fail = true;
    //                 break;
    //             }
    //         }
    //
    //         // Save the magic and attack table if no destructive
    //         // collisions were found.
    //         if (!fail)
    //         {
    //             magic = candidate;
    //             std::copy_n(used, size, table);
    //
    //             return;
    //         }
    //     }
    //
    //     throw std::runtime_error("Failed to generate magic number");
    // }
} // namespace piyon
