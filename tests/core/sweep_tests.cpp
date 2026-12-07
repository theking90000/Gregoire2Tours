#include <g2t/core/math.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <limits>

using namespace g2t;
using g2t::testing::near;

namespace {

// A 2 m cube centred on `centre`.
[[nodiscard]] constexpr Box cube(Vec3 centre, f32 half = 1.0f) noexcept {
    return {.min = centre - Vec3{half, half, half}, .max = centre + Vec3{half, half, half}};
}

// The hit, which the test requires.
[[nodiscard]] SweepHit hit_of(const std::optional<SweepHit>& hit) {
    REQUIRE(hit.has_value());
    return hit.value_or(SweepHit{});
}

} // namespace

// ---------------------------------------------------------------- box helpers

static_assert(overlaps(cube({}), cube({1.5f, 0.0f, 0.0f})));
static_assert(!overlaps(cube({}), cube({2.0f, 0.0f, 0.0f})), "touching faces do not overlap");
static_assert(translated(cube({}), {1.0f, 2.0f, 3.0f}) == cube({1.0f, 2.0f, 3.0f}));
static_assert(inflated(cube({}), {1.0f, 1.0f, 1.0f}) == cube({}, 2.0f));

TEST_CASE("quarter_turned turns a box like the matching rotation") {
    const Box box{.min = {-1.0f, 0.0f, 2.0f}, .max = {3.0f, 5.0f, 4.0f}};
    CHECK(quarter_turned(box, 0) == box);
    CHECK(quarter_turned(box, 4) == box);
    CHECK(quarter_turned(quarter_turned(box, 1), 3) == box);
    for (u32 turns = 1; turns < 4; ++turns) {
        const Quat rotation = Quat::from_axis_angle(kUp, static_cast<f32>(turns) * kPi / 2.0f);
        Box        rotated  = kEmptyBox;
        for (const f32 x : {box.min.x, box.max.x}) {
            for (const f32 z : {box.min.z, box.max.z}) {
                rotated = enclose(rotated, rotation * Vec3{x, box.min.y, z});
                rotated = enclose(rotated, rotation * Vec3{x, box.max.y, z});
            }
        }
        const Box turned = quarter_turned(box, turns);
        CHECK(near(turned.min, rotated.min, 1e-5f));
        CHECK(near(turned.max, rotated.max, 1e-5f));
    }
}

// ---------------------------------------------------------------- sweep

TEST_CASE("sweep finds a head-on hit, its time and the front face") {
    const SweepHit hit = hit_of(sweep(cube({}), {0.0f, 0.0f, 10.0f}, cube({0.0f, 0.0f, 7.0f})));
    CHECK(near(hit.time, 0.5f)); // faces meet after 5 m of 10
    CHECK(hit.normal == Vec3{0.0f, 0.0f, -1.0f});
    CHECK_FALSE(hit.started_inside);
}

TEST_CASE("sweep tells the side, the top and the bottom") {
    const SweepHit side = hit_of(sweep(cube({}), {4.0f, 0.0f, 0.0f}, cube({3.0f, 0.0f, 0.0f})));
    CHECK(side.normal == Vec3{-1.0f, 0.0f, 0.0f});

    const SweepHit other_side =
        hit_of(sweep(cube({}), {-4.0f, 0.0f, 0.0f}, cube({-3.0f, 0.0f, 0.0f})));
    CHECK(other_side.normal == Vec3{1.0f, 0.0f, 0.0f});

    const SweepHit top = hit_of(sweep(cube({}), {0.0f, -4.0f, 0.0f}, cube({0.0f, -3.0f, 0.0f})));
    CHECK(top.normal == Vec3{0.0f, 1.0f, 0.0f});

    const SweepHit bottom = hit_of(sweep(cube({}), {0.0f, 4.0f, 0.0f}, cube({0.0f, 3.0f, 0.0f})));
    CHECK(bottom.normal == Vec3{0.0f, -1.0f, 0.0f});
}

TEST_CASE("sweep gives the face of the axis that overlapped last") {
    // Moving diagonally: already level across x, it enters along z last.
    const SweepHit hit = hit_of(sweep(cube({}), {2.0f, 0.0f, 10.0f}, cube({1.0f, 0.0f, 6.0f})));
    CHECK(hit.normal == Vec3{0.0f, 0.0f, -1.0f});
    CHECK(hit.entry.x < hit.entry.z);
    CHECK(hit.entry.y == -std::numeric_limits<f32>::infinity());
}

TEST_CASE("sweep misses what it passes beside, behind or short of") {
    CHECK_FALSE(sweep(cube({}), {0.0f, 0.0f, 10.0f}, cube({3.0f, 0.0f, 5.0f})));
    // Flying exactly along a face is not a hit.
    CHECK_FALSE(sweep(cube({}), {0.0f, 0.0f, 10.0f}, cube({2.0f, 0.0f, 5.0f})));
    CHECK_FALSE(sweep(cube({}), {0.0f, 0.0f, 10.0f}, cube({0.0f, 0.0f, -5.0f})));
    CHECK_FALSE(sweep(cube({}), {0.0f, 0.0f, 3.0f}, cube({0.0f, 0.0f, 6.0f})));
    // Reaching the face at the very end only touches it.
    CHECK_FALSE(sweep(cube({}), {0.0f, 0.0f, 4.0f}, cube({0.0f, 0.0f, 6.0f})));
    CHECK_FALSE(sweep(cube({}), {}, cube({0.0f, 0.0f, 6.0f})));
}

TEST_CASE("sweep never jumps over a thin box") {
    const Box      wall{.min = {-5.0f, -5.0f, 50.0f}, .max = {5.0f, 5.0f, 50.1f}};
    const SweepHit hit = hit_of(sweep(cube({}), {0.0f, 0.0f, 400.0f}, wall));
    CHECK(near(hit.time, 49.0f / 400.0f));
}

TEST_CASE("sweep starting inside gives the shortest way out") {
    const SweepHit still = hit_of(sweep(cube({}), {}, cube({0.0f, 0.0f, 1.5f})));
    CHECK(still.started_inside);
    CHECK(still.time == 0.0f);
    CHECK(still.normal == Vec3{0.0f, 0.0f, -1.0f}); // 0.5 m in along z: back out

    const SweepHit side = hit_of(sweep(cube({}), {0.0f, 0.0f, 3.0f}, cube({1.8f, 0.0f, 0.0f})));
    CHECK(side.started_inside);
    CHECK(side.normal == Vec3{-1.0f, 0.0f, 0.0f});
}
