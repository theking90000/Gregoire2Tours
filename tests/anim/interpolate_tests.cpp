#include <g2t/anim/interpolate.hpp>
#include <g2t/anim/tween.hpp>
#include <g2t/core/fixed_step.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <array>

using namespace g2t;
using namespace g2t::anim;
using g2t::testing::near;

namespace {

// What a game state looks like: it opts in by declaring `interpolate`.
struct PlaneState {
    Vec3 position{};
    Quat attitude{};
    f32  heading = 0.0f; // radians, wraps at ±π
};

PlaneState interpolate(const PlaneState& from, const PlaneState& to, f32 t) noexcept {
    const StateBlend blend{t};
    return {
        .position = blend(from.position, to.position),
        .attitude = blend(from.attitude, to.attitude),
        .heading  = blend.angle(from.heading, to.heading),
    };
}

static_assert(Interpolable<f32>);
static_assert(Interpolable<Vec3>);
static_assert(Interpolable<Quat>);
static_assert(Interpolable<PlaneState>);

} // namespace

TEST_CASE("StateBlend picks the right interpolation for each value") {
    const StateBlend blend{0.25f};

    CHECK(blend(0.0f, 8.0f) == doctest::Approx(2.0f));
    CHECK(near(blend(Vec3{}, Vec3{4, 0, -8}), Vec3{1, 0, -2}));
    CHECK(near(blend(Quat{}, Quat::from_axis_angle(kUp, radians(80.0f))),
               Quat::from_axis_angle(kUp, radians(20.0f))));
    CHECK(near(blend.angle(radians(170.0f), radians(-170.0f)), radians(175.0f), 1e-5f));
}

TEST_CASE("alpha 0 shows the previous state and alpha 1 the current one") {
    const PlaneState previous{.position = {1, 2, 3}, .heading = 1.0f};
    const PlaneState current{.position = {2, 2, 1}, .heading = 1.5f};

    CHECK(near(StateBlend{0.0f}(previous, current).position, previous.position));
    CHECK(near(StateBlend{1.0f}(previous, current).position, current.position));
    CHECK(near(StateBlend{1.0f}(previous, current).heading, current.heading));
}

TEST_CASE("a whole game state blends, across the ±π seam") {
    const PlaneState previous{
        .position = {0, 10, 0},
        .attitude = Quat::from_euler({.roll = 0.0f}),
        .heading  = radians(178.0f),
    };
    const PlaneState current{
        .position = {0, 10, -2},
        .attitude = Quat::from_euler({.roll = radians(30.0f)}),
        .heading  = radians(-178.0f),
    };

    const PlaneState shown = StateBlend{0.5f}(previous, current);
    CHECK(near(shown.position, Vec3{0, 10, -1}));
    CHECK(near(shown.attitude, Quat::from_euler({.roll = radians(15.0f)})));
    CHECK(near(std::fabs(shown.heading), kPi, 1e-5f)); // through 180°, not 0°
}

TEST_CASE("game states that interpolate can be tweened too") {
    Tween<PlaneState> tween{
        .from     = {.position = {0, 0, 0}},
        .to       = {.position = {0, 0, -10}},
        .duration = 2.0f,
    };
    tween.update(1.0f);
    CHECK(near(tween.value().position, Vec3{0, 0, -5}));
}

TEST_CASE("blending fixed steps gives smooth motion at any frame rate") {
    // A body moving at constant speed, simulated in fixed steps; it is
    // already in motion, one step past `previous`.
    constexpr f32  kSpeed = 3.0f;
    FixedStepClock clock(1.0 / 64.0);
    f32            previous = -kSpeed * static_cast<f32>(clock.step());
    f32            current  = 0.0f;
    Seconds        time     = 0.0;

    // Irregular frames, as a real display produces.
    constexpr std::array kFrameTimes{
        1.0 / 144.0, 1.0 / 37.0,  1.0 / 60.0, 1.0 / 90.0,
        1.0 / 23.0,  1.0 / 144.0, 1.0 / 30.0, 1.0 / 75.0,
    };
    for (const Seconds frame : kFrameTimes) {
        time += frame;
        for (u32 steps = clock.advance(frame); steps > 0; --steps) {
            previous = current;
            current += kSpeed * static_cast<f32>(clock.step());
        }
        // What the view shows is exactly the true motion, one step late:
        // no judder, whatever the frame time.
        const f32 shown    = StateBlend{clock.alpha()}(previous, current);
        const f32 expected = kSpeed * static_cast<f32>(time - clock.step());
        CHECK(near(shown, expected, 1e-5f));
    }
}
