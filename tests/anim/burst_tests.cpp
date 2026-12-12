#include <g2t/anim/burst.hpp>

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace g2t;
using namespace g2t::anim;

namespace {

// A spark that must be alive.
[[nodiscard]] Spark spark_at(const BurstSettings& burst, u64 seed, u32 index, f32 since) {
    const auto spark = burst_spark(burst, seed, index, since);
    REQUIRE(spark.has_value());
    return spark.value_or(Spark{});
}

} // namespace

TEST_CASE("burst: sparks fly out in a star across the normal, slowing down") {
    const BurstSettings burst{.count = 8, .speed = 40.0f, .drag = 9.0f, .lifetime = 0.35f};
    f32                 previous = 0.0f;
    for (const f32 since : {0.05f, 0.1f, 0.2f, 0.3f}) {
        const Spark spark = spark_at(burst, 7, 3, since);
        CHECK(std::fabs(spark.offset.z) < 1e-4f); // across the normal (z)
        const f32 out = length(spark.offset);
        CHECK(out > previous);
        previous = out;
    }
    // It slows down: the second 0.1 s covers less than the first.
    const f32 first  = burst_distance(40.0f, 9.0f, 0.1f);
    const f32 second = burst_distance(40.0f, 9.0f, 0.2f) - first;
    CHECK(second < first);
    CHECK(burst_distance(40.0f, 0.0f, 0.5f) == doctest::Approx(20.0f));

    // All around: the sparks' directions cover the circle.
    Vec3 sum{};
    for (u32 i = 0; i < burst.count; ++i) {
        sum = sum + normalize(spark_at(burst, 7, i, 0.1f).offset);
    }
    CHECK(length(sum) < 2.0f);
}

TEST_CASE("burst: a spark at an instant depends only on the burst, the index and the time") {
    const BurstSettings burst{};
    const Spark         a = spark_at(burst, 42, 5, 0.17f);
    const Spark         b = spark_at(burst, 42, 5, 0.17f);
    CHECK(a.offset == b.offset);
    CHECK(a.size == b.size);
    // Another seed: another star.
    CHECK(spark_at(burst, 43, 5, 0.17f).offset != a.offset);
}

TEST_CASE("burst: sparks live from the burst for its lifetime, shrinking to nothing") {
    const BurstSettings burst{.count = 6, .lifetime = 0.4f, .size = 2.0f};
    CHECK_FALSE(burst_spark(burst, 1, 0, -0.01f).has_value()); // not yet
    CHECK(spark_at(burst, 1, 0, 0.0f).size == doctest::Approx(2.0f));
    CHECK(spark_at(burst, 1, 0, 0.2f).size == doctest::Approx(1.5f));
    CHECK(spark_at(burst, 1, 0, 0.39f).size < 0.1f);
    CHECK_FALSE(burst_spark(burst, 1, 0, 0.4f).has_value()); // over
    CHECK_FALSE(burst_spark(burst, 1, 6, 0.1f).has_value()); // past the count
}

TEST_CASE("burst: a full ring forgets the oldest bursts, and dead ones are not visited") {
    BurstRing<int, 4> ring;
    for (int i = 0; i < 6; ++i) {
        ring.add(i, 0.1 * i, static_cast<u64>(i));
    }
    CHECK(ring.size() == 4);
    std::vector<int> alive;
    ring.for_each_alive(0.55, 1.0, [&](const auto& entry) { alive.push_back(entry.where); });
    CHECK(alive == std::vector<int>{2, 3, 4, 5}); // 0 and 1 forgotten, oldest first

    alive.clear();
    ring.for_each_alive(0.55, 0.2, [&](const auto& entry) { alive.push_back(entry.where); });
    CHECK(alive == std::vector<int>{4, 5}); // the others have died out

    ring.clear();
    CHECK(ring.size() == 0);
}
