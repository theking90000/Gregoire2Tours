#pragma once

#include <g2t/core/types.hpp>

#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

namespace g2t::tools {

// Runs `work(i)` for i in [0, count) on `threads` threads.
template <typename Work>
void in_parallel(usize count, u32 threads, Work work) {
    std::atomic<usize>       next{0};
    std::vector<std::thread> pool;
    for (u32 t = 0; t < std::min<usize>(threads, std::max<usize>(count, 1)); ++t) {
        pool.emplace_back([&] {
            for (usize i = next++; i < count; i = next++) {
                work(i);
            }
        });
    }
    for (std::thread& thread : pool) {
        thread.join();
    }
}

} // namespace g2t::tools
