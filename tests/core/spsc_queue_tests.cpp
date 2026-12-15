#include <g2t/core/spsc_queue.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <array>
#include <memory>
#include <thread>

using namespace g2t;

TEST_CASE("spsc queue: first in, first out, and refuses when full") {
    SpscQueue<int, 4> queue;
    CHECK(queue.room() == 4);
    CHECK(queue.push(1));
    CHECK(queue.push(2));
    CHECK(queue.push(3));
    CHECK(queue.push(4));
    CHECK_FALSE(queue.push(5)); // full: refused, nothing written
    CHECK(queue.size() == 4);
    int value = 0;
    REQUIRE(queue.pop(value));
    CHECK(value == 1);
    CHECK(queue.push(5)); // the freed place, around the end
    for (const int expected : {2, 3, 4, 5}) {
        REQUIRE(queue.pop(value));
        CHECK(value == expected);
    }
    CHECK_FALSE(queue.pop(value));
    CHECK(queue.size() == 0);
}

TEST_CASE("spsc queue: a group goes in whole or not at all") {
    SpscQueue<int, 8> queue;
    const std::array  group{1, 2, 3, 4, 5};
    CHECK(queue.push_all(group));
    CHECK_FALSE(queue.push_all(group)); // 3 places left for 5
    CHECK(queue.size() == 5);
    CHECK(queue.push_all(std::span(group).first(3)));
    CHECK(queue.room() == 0);
}

TEST_CASE("spsc queue: wraps around many times without losing its order, nor allocating") {
    SpscQueue<u32, 16> queue;
    const usize        before = testing::allocation_count();
    u32                next   = 0;
    u32                read   = 0;
    for (u32 round = 0; round < 10'000; ++round) {
        while (queue.push(next)) {
            ++next;
        }
        u32 value = 0;
        for (u32 i = 0; i < 1 + (round % 16) && queue.pop(value); ++i) {
            REQUIRE(value == read);
            ++read;
        }
    }
    CHECK(testing::allocation_count() == before);
    CHECK(read > 50'000);
}

// The producer and the consumer on two threads (C20 T6, the sound's orders):
// every value arrives once, in order, whatever the timing; a group arrives
// whole. Run under ThreadSanitizer by `just test-threads`.
TEST_CASE("spsc queue: two threads, every value once and in order") {
    struct Pair {
        u32 value = 0;
        u32 check = 0; // value * 3: a torn read would break it
    };
    constexpr u32 kCount = 200'000;
    auto          queue  = std::make_unique<SpscQueue<Pair, 64>>();
    std::thread   producer([&queue] {
        u32 next = 0;
        while (next < kCount) {
            const std::array<Pair, 2> group{Pair{next, next * 3}, Pair{next + 1, (next + 1) * 3}};
            if (queue->push_all(group)) {
                next += 2;
            } else {
                std::this_thread::yield();
            }
        }
    });
    u32           expected = 0;
    bool          in_order = true;
    while (expected < kCount) {
        Pair pair;
        if (!queue->pop(pair)) {
            std::this_thread::yield();
            continue;
        }
        in_order = in_order && pair.value == expected && pair.check == expected * 3;
        ++expected;
    }
    producer.join();
    CHECK(in_order);
    CHECK(queue->size() == 0);
}
