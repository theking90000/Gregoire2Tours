#include <g2t/anim/burst.hpp>

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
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

// C11's burst_spark, before C18 extended it: the coins' sparks must stay
// exactly as they were.
[[nodiscard]] std::optional<Spark> c11_spark(const BurstSettings& burst, u64 seed, u32 index,
                                             f32 since) {
    if (index >= burst.count || since < 0.0f || since >= burst.lifetime) {
        return std::nullopt;
    }
    const u64  hash = mix64(seed, index);
    const auto unit = [](u64 bits) { return (static_cast<f32>(bits & 0xFFFFu) / 32768.0f) - 1.0f; };
    const f32  step = kTau / static_cast<f32>(burst.count);
    const f32  angle  = step * (static_cast<f32>(index) + 0.5f * burst.jitter * unit(hash));
    const f32  speed  = burst.speed * (1.0f + 0.5f * burst.jitter * unit(hash >> 16u));
    const Vec3 normal = normalize(burst.normal);
    const Vec3 helper =
        std::fabs(normal.y) < 0.9f ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
    const Vec3 across = normalize(cross(helper, normal));
    const Vec3 up     = cross(normal, across);
    const Vec3 way    = (across * std::cos(angle)) + (up * std::sin(angle));
    const f32  life   = since / burst.lifetime;
    return Spark{
        .offset = way * burst_distance(speed, burst.drag, since),
        .size   = burst.size * (1.0f - (life * life)),
    };
}

} // namespace

TEST_CASE("burst: the coins' sparks are exactly C11's") {
    const BurstSettings coins{
        .count    = 8,
        .speed    = 60.0f,
        .drag     = 8.0f,
        .lifetime = 0.35f,
        .size     = 2.2f,
        .jitter   = 0.35f,
        .normal   = {0.3f, 0.4f, -0.8f},
    };
    for (const u64 seed : {0ull, 7ull, 0x12345ull}) {
        for (u32 i = 0; i < 9; ++i) {
            for (const f32 since : {-0.1f, 0.0f, 0.05f, 0.2f, 0.34f, 0.35f}) {
                const auto now    = burst_spark(coins, seed, i, since);
                const auto before = c11_spark(coins, seed, i, since);
                REQUIRE(now.has_value() == before.has_value());
                if (now && before) {
                    CHECK(now->offset == before->offset);
                    CHECK(now->size ==
                          doctest::Approx(before->size).epsilon(1e-6)); // to the last bit
                    CHECK(now->look == 0);
                    CHECK(now->spin == Quat{});
                }
            }
        }
    }
}

TEST_CASE("burst: a pull, slowed by the drag like the speed") {
    // Without drag: free fall.
    const BurstSettings fall{
        .count    = 1,
        .speed    = 0.0f,
        .drag     = 0.0f,
        .lifetime = 2.0f,
        .shape    = BurstShape::Cone,
        .gravity  = {0.0f, -10.0f, 0.0f},
    };
    CHECK(spark_at(fall, 3, 0, 1.0f).offset.y == doctest::Approx(-5.0f));
    // With drag: it tends to the terminal speed, gravity / drag.
    CHECK(burst_fall(0.0f, 1.0f) == doctest::Approx(0.5f));
    const f32 late = burst_fall(4.0f, 10.0f) - burst_fall(4.0f, 9.0f);
    CHECK(late == doctest::Approx(0.25f).epsilon(1e-3));
    CHECK(burst_fall(4.0f, 0.5f) < 0.5f * 0.5f * 0.5f);
    // Smoke rises.
    BurstSettings smoke = fall;
    smoke.gravity       = {0.0f, 3.0f, 0.0f};
    smoke.drag          = 1.0f;
    CHECK(spark_at(smoke, 3, 0, 1.0f).offset.y > 0.0f);
}

TEST_CASE("burst: a cone flies within its spread of the normal, all around it") {
    const BurstSettings cone{
        .count    = 64,
        .speed    = 10.0f,
        .drag     = 0.0f,
        .lifetime = 1.0f,
        .jitter   = 0.0f,
        .normal   = {0.0f, 1.0f, 0.0f},
        .shape    = BurstShape::Cone,
        .spread   = radians(60.0f),
    };
    Vec3 sum{};
    f32  widest = 0.0f;
    for (u32 i = 0; i < cone.count; ++i) {
        const Vec3 way = normalize(spark_at(cone, 11, i, 0.5f).offset);
        CHECK(way.y >= std::cos(radians(60.0f)) - 1e-4f);
        widest = std::fmax(widest, std::acos(clamp(way.y, -1.0f, 1.0f)));
        sum    = sum + Vec3{way.x, 0.0f, way.z};
    }
    CHECK(widest > radians(45.0f));                            // it fills the cone
    CHECK(length(sum) < 0.25f * static_cast<f32>(cone.count)); // all around the axis
    CHECK(length(spark_at(cone, 11, 0, 0.5f).offset) == doctest::Approx(5.0f));
}

TEST_CASE("burst: particles born one after the other, living a little less each") {
    const BurstSettings smoke{.count = 4, .lifetime = 1.0f, .emit = 2.0f, .life_jitter = 0.3f};
    CHECK(burst_duration(smoke) == doctest::Approx(3.0f));
    // The third is born at 1 s.
    CHECK_FALSE(burst_spark(smoke, 5, 2, 0.99f).has_value());
    CHECK(spark_at(smoke, 5, 2, 1.01f).life < 0.05f);
    for (u32 i = 0; i < smoke.count; ++i) {
        const f32 born = 0.5f * static_cast<f32>(i);
        CHECK(burst_spark(smoke, 5, i, born + 0.69f).has_value()); // at least 0.7 s
        CHECK_FALSE(burst_spark(smoke, 5, i, born + 1.0f).has_value());
    }
}

TEST_CASE("burst: a size that swells from its birth, then shrinks to its death") {
    const BurstSettings ball{
        .count    = 1,
        .lifetime = 1.0f,
        .size     = 4.0f,
        .swell    = 0.25f,
        .birth    = 0.5f,
        .death    = 0.25f,
    };
    CHECK(spark_at(ball, 1, 0, 0.0f).size == doctest::Approx(2.0f));
    CHECK(spark_at(ball, 1, 0, 0.1f).size > 2.0f);
    CHECK(spark_at(ball, 1, 0, 0.25f).size == doctest::Approx(4.0f));
    CHECK(spark_at(ball, 1, 0, 0.6f).size < 4.0f);
    CHECK(spark_at(ball, 1, 0, 0.999f).size == doctest::Approx(1.0f).epsilon(0.01));
}

TEST_CASE("burst: looks over the life, and a variant of its own") {
    const BurstSettings fire{.count = 16, .lifetime = 1.0f, .stages = 4, .variants = 3};
    CHECK(burst_looks(fire) == 12);
    for (u32 i = 0; i < fire.count; ++i) {
        u32 previous = 0;
        u32 variant  = 3;
        for (const f32 since : {0.0f, 0.3f, 0.6f, 0.9f, 0.99f}) {
            const Spark spark = spark_at(fire, 9, i, since);
            CHECK(spark.look < burst_looks(fire));
            const u32 stage = spark.look % fire.stages;
            CHECK(stage >= previous); // in order
            previous = stage;
            if (variant == 3) {
                variant = spark.look / fire.stages;
            }
            CHECK(spark.look / fire.stages == variant); // its own, for its life
        }
        CHECK(spark_at(fire, 9, i, 0.0f).look % fire.stages == 0);
        CHECK(spark_at(fire, 9, i, 0.99f).look % fire.stages == 3);
    }
}

TEST_CASE("burst: a tumble only when asked") {
    BurstSettings debris{.count = 2, .lifetime = 1.0f};
    CHECK(spark_at(debris, 2, 0, 0.5f).spin == Quat{});
    debris.spin      = 2.0f;
    const Quat early = spark_at(debris, 2, 0, 0.1f).spin;
    const Quat later = spark_at(debris, 2, 0, 0.2f).spin;
    CHECK_FALSE(early == Quat{});
    CHECK_FALSE(early == later);
}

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
