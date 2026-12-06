#include <g2t/assets/stream_queue.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <optional>

using namespace g2t;
using assets::StreamQueue;

TEST_CASE("stream queue: first come, first served at equal priority") {
    StreamQueue queue(4, 1);
    CHECK(queue.push(2, 0));
    CHECK(queue.push(0, 0));
    CHECK(queue.push(3, 0));
    CHECK(queue.queued_count() == 3);

    CHECK(queue.next() == std::optional<u32>{2});
    CHECK(queue.next() == std::nullopt); // one download at a time
    queue.finish(2);
    CHECK(queue.next() == std::optional<u32>{0});
    queue.finish(0);
    CHECK(queue.next() == std::optional<u32>{3});
    queue.finish(3);
    CHECK(queue.next() == std::nullopt);
    CHECK(queue.queued_count() == 0);
}

TEST_CASE("stream queue: higher priorities first") {
    StreamQueue queue(4, 1);
    queue.push(0, 0);
    queue.push(1, 5);
    queue.push(2, -3);
    queue.push(3, 5);
    CHECK(queue.next() == std::optional<u32>{1});
    queue.finish(1);
    CHECK(queue.next() == std::optional<u32>{3}); // same priority as 1, queued later
    queue.finish(3);
    CHECK(queue.next() == std::optional<u32>{0});
    queue.finish(0);
    CHECK(queue.next() == std::optional<u32>{2});
}

TEST_CASE("stream queue: a queued model can be moved up or down") {
    StreamQueue queue(3, 1);
    queue.push(0, 0);
    queue.push(1, 0);
    queue.push(2, 0);
    CHECK(queue.push(2, 10)); // "needed soon"
    CHECK(queue.push(0, -1));
    CHECK(queue.next() == std::optional<u32>{2});
    queue.finish(2);
    CHECK(queue.next() == std::optional<u32>{1});
    queue.finish(1);
    CHECK(queue.next() == std::optional<u32>{0});
}

TEST_CASE("stream queue: downloads in flight are limited") {
    StreamQueue queue(5, 2);
    for (u32 model = 0; model < 5; ++model) {
        queue.push(model, 0);
    }
    CHECK(queue.next().has_value());
    CHECK(queue.next().has_value());
    CHECK(queue.in_flight_count() == 2);
    CHECK_FALSE(queue.next().has_value());
    CHECK(queue.is_in_flight(0));
    CHECK(queue.is_in_flight(1));
    CHECK(queue.is_queued(2));

    queue.finish(1); // success or failure alike
    CHECK(queue.next() == std::optional<u32>{2});
    CHECK(queue.in_flight_count() == 2);
}

TEST_CASE("stream queue: models in flight or done are not queued again") {
    StreamQueue queue(2, 1);
    queue.push(0, 0);
    CHECK(queue.next() == std::optional<u32>{0});
    CHECK_FALSE(queue.push(0, 9)); // in flight
    queue.finish(0);
    CHECK_FALSE(queue.push(0, 9)); // done (a failure is not retried)
    CHECK(queue.next() == std::nullopt);
}

TEST_CASE("stream queue: no allocation once built") {
    StreamQueue queue(8, 2);
    const usize before = g2t::testing::allocation_count();
    for (u32 model = 0; model < 8; ++model) {
        queue.push(model, static_cast<assets::Priority>(model % 3));
    }
    while (const auto model = queue.next()) {
        queue.finish(*model);
    }
    CHECK(g2t::testing::allocation_count() == before);
}
