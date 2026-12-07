#include <g2t/core/random.hpp>

#include <doctest/doctest.h>

#include <array>

using namespace g2t;

TEST_CASE("mix64 is splitmix64's well-known sequence") {
    // splitmix64 seeded with 0: its first outputs are mix64(0), mix64(golden)…
    static_assert(mix64(0) == 0xE220'A839'7B1D'CDAFull);
    CHECK(mix64(0x9E37'79B9'7F4A'7C15ull) == 0x6E78'9E6A'A1B9'65F4ull);
    CHECK(mix64(1) != mix64(2));
    CHECK(mix64(7, 1) != mix64(7, 2));
    CHECK(mix64(7, 1) != mix64(8, 1));
}

TEST_CASE("Random gives the same numbers for the same seed") {
    Random a(42);
    Random b(42);
    Random c(43);
    bool   differs = false;
    for (int i = 0; i < 100; ++i) {
        const u64 next = a.next();
        CHECK(next == b.next());
        differs = differs || next != c.next();
    }
    CHECK(differs);
    CHECK(Random(0).next() == mix64(0));
}

TEST_CASE("Random::below and unit stay in range and spread out") {
    Random             random(5);
    std::array<u32, 6> counts{};
    constexpr int      kDraws  = 6000;
    f32                lowest  = 1.0f;
    f32                highest = 0.0f;
    for (int i = 0; i < kDraws; ++i) {
        const u32 pick = random.below(6);
        REQUIRE(pick < 6);
        counts.at(pick) += 1;
        const f32 unit = random.unit();
        REQUIRE(unit >= 0.0f);
        REQUIRE(unit < 1.0f);
        lowest  = unit < lowest ? unit : lowest;
        highest = unit > highest ? unit : highest;
    }
    for (const u32 count : counts) {
        CHECK(count > 800); // ~1000 each
        CHECK(count < 1200);
    }
    CHECK(lowest < 0.01f);
    CHECK(highest > 0.99f);
    CHECK(random.below(0) == 0);
    CHECK(random.below(1) == 0);
}
