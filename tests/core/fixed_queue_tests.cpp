#include <g2t/core/fixed_queue.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <vector>

using namespace g2t;

TEST_CASE("FixedQueue hands elements back oldest first") {
    FixedQueue<int, 4> queue;
    CHECK(queue.empty());
    CHECK(queue.push(1));
    CHECK(queue.push(2));
    CHECK(queue.push(3));
    CHECK(queue.size() == 3);
    CHECK(queue.front() == 1);
    queue.pop();
    CHECK(queue.front() == 2);
    CHECK(queue[1] == 3);
}

TEST_CASE("FixedQueue refuses elements once full") {
    FixedQueue<int, 2> queue;
    CHECK(queue.push(1));
    CHECK(queue.push(2));
    CHECK(queue.full());
    CHECK_FALSE(queue.push(3));
    CHECK(queue.size() == 2);
    CHECK(queue[0] == 1);
    CHECK(queue[1] == 2);
}

TEST_CASE("FixedQueue wraps around its storage") {
    FixedQueue<int, 3> queue;
    for (int round = 0; round < 10; ++round) {
        CHECK(queue.push(round));
        CHECK(queue.push(round + 100));
        const std::vector<int> seen(queue.begin(), queue.end());
        CHECK(seen == std::vector<int>{round, round + 100});
        queue.pop();
        queue.pop();
    }
    CHECK(queue.empty());
}

TEST_CASE("FixedQueue clear empties the queue") {
    FixedQueue<int, 3> queue;
    CHECK(queue.push(1));
    queue.pop();
    CHECK(queue.push(2));
    queue.clear();
    CHECK(queue.empty());
    CHECK(queue.begin() == queue.end());
    CHECK(queue.push(5));
    CHECK(queue.front() == 5);
}

TEST_CASE("FixedQueue never allocates") {
    const usize            before = testing::allocation_count();
    FixedQueue<double, 64> queue;
    double                 sum = 0.0;
    for (int round = 0; round < 1000; ++round) {
        static_cast<void>(queue.push(round));
        if (queue.full()) {
            for (const double value : queue) {
                sum += value;
            }
            queue.clear();
        }
    }
    CHECK(sum > 0.0);
    CHECK(testing::allocation_count() == before);
}
