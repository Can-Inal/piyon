#include "piyon/utils/perft.hpp"

#include "piyon/core/movegen.hpp"

#include <future>
#include <utility>
#include <vector>

namespace piyon
{

    std::uint64_t perft(position& pos, int depth)
    {
        if (depth == 0)
            return 1;

        const auto moves = movegen::generate<generation::all, legality::legal>(pos);

        if (depth == 1)
            return moves.size();

        std::uint64_t node_count{0};

        for (const auto& move : moves)
        {
            const auto state = pos.make_move(move);
            node_count += perft(pos, depth - 1);
            pos.unmake_move(move, state);
        }

        return node_count;
    }

    [[nodiscard]] std::uint64_t perft(position& pos, int depth, thread_pool& pool)
    {
        if (depth == 0)
            return 1;

        const auto moves = movegen::generate<generation::all, legality::legal>(pos);

        if (depth == 1)
            return moves.size();

        // create futures to store the results of threads.
        std::vector<std::future<std::uint64_t>> futures;
        futures.reserve(moves.size());

        for (const auto& move : moves)
        {
            // create the tasks to submit
            auto task = [pos, move, depth]() mutable
            {
                [[maybe_unused]] const auto state = pos.make_move(move);
                return perft(pos, depth - 1);
            };

            // submit them for the threads.
            futures.push_back(pool.submit(std::move(task)));
        }

        // add the results of threads into the node count and return it
        std::uint64_t node_count{0};
        for (auto& future : futures)
            node_count += future.get();

        return node_count;
    }

} // namespace piyon
