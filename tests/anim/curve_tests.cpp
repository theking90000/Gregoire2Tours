#include <g2t/anim/curve.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using namespace g2t::anim;
using g2t::testing::near;

namespace {

// Same as the example in curve.hpp: a dip, a rise, a settle.
constexpr Curve kDip{
    {.time = 0.0f, .value = 0.0f},
    {.time = 0.2f, .value = -1.0f},
    {.time = 0.6f, .value = 0.3f, .in_slope = 1.0f, .out_slope = 1.0f},
    {.time = 1.0f, .value = 0.0f},
};

// Slope just before and just after `time`, by second-order one-sided
// differences, which stay accurate where the curve bends sharply.
f32 slope_before(const Curve& curve, f32 time) {
    const f32 h = 1e-3f;
    return (3.0f * curve(time) - 4.0f * curve(time - h) + curve(time - 2.0f * h)) / (2.0f * h);
}

f32 slope_after(const Curve& curve, f32 time) {
    const f32 h = 1e-3f;
    return (-3.0f * curve(time) + 4.0f * curve(time + h) - curve(time + 2.0f * h)) / (2.0f * h);
}

} // namespace

static_assert(kDip(0.2f) == -1.0f, "curves evaluate at compile time");
static_assert(Curve::smooth({{0.0f, 1.0f}, {1.0f, 2.0f}}).end_time() == 1.0f);

TEST_CASE("a curve passes through its keys") {
    for (const CurveKey& key : kDip.keys()) {
        CAPTURE(key.time);
        CHECK(kDip(key.time) == doctest::Approx(key.value));
    }
    CHECK(kDip.start_time() == 0.0f);
    CHECK(kDip.end_time() == 1.0f);
}

TEST_CASE("a curve holds its end values outside its keys") {
    CHECK(kDip(-5.0f) == 0.0f);
    CHECK(kDip(5.0f) == 0.0f);
    CHECK(Curve{}(1.0f) == 0.0f);
    CHECK(Curve{{.time = 1.0f, .value = 4.0f}}(0.0f) == 4.0f);
}

TEST_CASE("a curve is smooth across its keys") {
    for (const CurveKey& key : kDip.keys().subspan(1, 2)) {
        CAPTURE(key.time);
        CHECK(near(kDip(key.time - 1e-4f), kDip(key.time + 1e-4f), 1e-3f)); // continuous
        CHECK(near(slope_before(kDip, key.time), key.in_slope, 0.01f));     // arrives as set
        CHECK(near(slope_after(kDip, key.time), key.out_slope, 0.01f));     // leaves as set
    }
}

TEST_CASE("different in and out slopes make a corner") {
    const Curve corner{
        {.time = 0.0f, .value = 0.0f, .out_slope = 2.0f},
        {.time = 1.0f, .value = 2.0f, .in_slope = 2.0f, .out_slope = -2.0f},
        {.time = 2.0f, .value = 0.0f, .in_slope = -2.0f},
    };
    CHECK(near(slope_before(corner, 1.0f), 2.0f, 0.01f));
    CHECK(near(slope_after(corner, 1.0f), -2.0f, 0.01f));
    // Slopes that match the straight line between keys give that line.
    CHECK(corner(0.25f) == doctest::Approx(0.5f));
    CHECK(corner(1.5f) == doctest::Approx(1.0f));
}

TEST_CASE("smooth curves pick Catmull-Rom slopes and flat ends") {
    const Curve curve = Curve::smooth({{0.0f, 0.0f}, {1.0f, 1.0f}, {3.0f, 0.0f}});
    REQUIRE(curve.keys().size() == 3);
    CHECK(curve.keys()[0].out_slope == 0.0f);
    CHECK(curve.keys()[1].in_slope == doctest::Approx(0.0f)); // (0 - 0) / (3 - 0)
    CHECK(curve.keys()[2].in_slope == 0.0f);

    const Curve rising = Curve::smooth({{0.0f, 0.0f}, {1.0f, 1.0f}, {2.0f, 4.0f}});
    CHECK(rising.keys()[1].in_slope == doctest::Approx(2.0f));
    CHECK(near(slope_before(rising, 1.0f), slope_after(rising, 1.0f), 0.01f));
}
