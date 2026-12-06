#include <g2t/anim/spring.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <cmath>
#include <numbers>

using namespace g2t;
using namespace g2t::anim;
using g2t::testing::near;

namespace {

// Reference trajectory, integrated independently with tiny RK4 steps.
struct Reference {
    f64 value;
    f64 velocity;
};

Reference integrate(f64 value, f64 velocity, f64 target, f64 frequency, f64 damping_ratio,
                    f64 duration) {
    const f64  omega        = 2.0 * std::numbers::pi * frequency;
    const auto acceleration = [&](f64 x, f64 v) {
        return -2.0 * damping_ratio * omega * v - omega * omega * (x - target);
    };
    constexpr int kSteps = 20'000;
    const f64     h      = duration / kSteps;
    for (int i = 0; i < kSteps; ++i) {
        const f64 k1x = velocity;
        const f64 k1v = acceleration(value, velocity);
        const f64 k2x = velocity + 0.5 * h * k1v;
        const f64 k2v = acceleration(value + 0.5 * h * k1x, k2x);
        const f64 k3x = velocity + 0.5 * h * k2v;
        const f64 k3v = acceleration(value + 0.5 * h * k2x, k3x);
        const f64 k4x = velocity + h * k3v;
        const f64 k4v = acceleration(value + h * k3x, k4x);
        value += h / 6.0 * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
        velocity += h / 6.0 * (k1v + 2.0 * k2v + 2.0 * k3v + k4v);
    }
    return {value, velocity};
}

constexpr f32 kDampingRatios[] = {0.0f, 0.3f, 0.9999f, 1.0f, 1.00005f, 1.5f, 4.0f};

} // namespace

TEST_CASE("one update matches the exact motion of the spring") {
    for (const f32 damping_ratio : kDampingRatios) {
        CAPTURE(damping_ratio);
        Spring<f32> spring{
            .value         = 3.0f,
            .velocity      = -2.0f,
            .target        = 1.0f,
            .frequency     = 1.5f,
            .damping_ratio = damping_ratio,
        };
        spring.update(0.4f);
        const Reference reference = integrate(3.0, -2.0, 1.0, 1.5, damping_ratio, 0.4);
        CHECK(near(spring.value, static_cast<f32>(reference.value), 1e-4f));
        CHECK(near(spring.velocity, static_cast<f32>(reference.velocity), 1e-3f));
    }
}

TEST_CASE("the motion does not depend on how time is split") {
    for (const f32 damping_ratio : kDampingRatios) {
        CAPTURE(damping_ratio);
        Spring<Vec3> coarse{.value = {4, -1, 2}, .frequency = 2.0f, .damping_ratio = damping_ratio};
        Spring<Vec3> fine = coarse;
        for (int step = 0; step < 8; ++step) {
            coarse.update(0.25f);
            for (int i = 0; i < 100; ++i) {
                fine.update(0.0025f);
            }
            CHECK(near(coarse.value, fine.value, 1e-3f));
        }
    }
}

TEST_CASE("the spring stays stable with a quarter-second time step") {
    for (const f32 damping_ratio : {0.1f, 0.5f, 1.0f, 2.0f}) {
        CAPTURE(damping_ratio);
        // Stiff enough that an explicit integrator would blow up at this dt.
        Spring<f32> spring{.value = 10.0f, .frequency = 5.0f, .damping_ratio = damping_ratio};
        f32         largest = 0.0f;
        for (int step = 0; step < 400; ++step) {
            spring.update(0.25f);
            largest = std::fmax(largest, std::fabs(spring.value));
        }
        CHECK(largest <= 10.0f);
        CHECK(near(spring.value, 0.0f, 1e-3f));
    }
}

TEST_CASE("critical damping settles without overshooting") {
    Spring<f32> spring{.target = 1.0f, .frequency = 3.0f, .damping_ratio = 1.0f};
    f32         previous = spring.value;
    for (int frame = 0; frame < 240; ++frame) {
        spring.update(1.0f / 60.0f);
        CHECK(spring.value >= previous);
        CHECK(spring.value <= 1.0f);
        previous = spring.value;
    }
    CHECK(near(spring.value, 1.0f, 1e-4f));
}

TEST_CASE("under-damped springs bounce past the target") {
    Spring<f32> spring{.target = 1.0f, .frequency = 3.0f, .damping_ratio = 0.3f};
    f32         peak = 0.0f;
    for (int frame = 0; frame < 240; ++frame) {
        spring.update(1.0f / 60.0f);
        peak = std::fmax(peak, spring.value);
    }
    // Overshoot of a damped oscillator: exp(-πζ / sqrt(1 - ζ²)), about 37 %.
    CHECK(peak ==
          doctest::Approx(1.0f + std::exp(-kPi * 0.3f / std::sqrt(1.0f - 0.09f))).epsilon(0.01));
    CHECK(near(spring.value, 1.0f, 1e-3f));
}

TEST_CASE("a spring without damping oscillates at its frequency forever") {
    Spring<f32> spring{.value = 1.0f, .frequency = 2.0f, .damping_ratio = 0.0f};
    spring.update(0.25f); // half a period
    CHECK(near(spring.value, -1.0f, 1e-5f));
    for (int period = 0; period < 100; ++period) {
        spring.update(0.5f);
    }
    CHECK(near(spring.value, -1.0f, 1e-3f));
}
