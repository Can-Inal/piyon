#pragma once

#include "piyon/core/position.hpp"
#include "piyon/utils/threading.hpp"

#include <cstdint>

namespace piyon
{
    [[nodiscard]] std::uint64_t perft(position& pos, int depth);
    [[nodiscard]] std::uint64_t perft(position& pos, int depth, thread_pool& pool);
} // namespace piyon
