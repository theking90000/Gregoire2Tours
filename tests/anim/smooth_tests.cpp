#include <g2t/anim/smooth.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <array>

using namespace g2t;
using namespace g2t::anim;
using g2t::testing::near;

namespace {

// 30, 60 and 144 Hz all land on multiples of 1/6 s: that is where their
// trajectories are compared.
constexpr std::array<usize, 3> kFrameRates{30, 60, 144};
constexpr usize                kCheckpointsPerSecond = 6;
constexpr usize                kCheckpoints          = 2 * kCheckpointsPerSecond; // two seconds

// Runs `step(dt, time)` at `rate` Hz and records the value it returns at
// every checkpoint.
template <typename T, typename Step>
std::array<T, kCheckpoints> run_at(usize rate, Step step) {
    std::array<T, kCheckpoints> checkpoints{};
    const f32                   dt = 1.0f / static_cast<f32>(rate);
    for (usize c = 0; c < kCheckpoints; ++c) {
        const f32 time = static_cast<f32>(c) / static_cast<f32>(kCheckpointsPerSecond);
        for (usize frame = 0; frame < rate / kCheckpointsPerSecond; ++frame) {
            checkpoints[c] = step(dt, time);
        }
    }
    return checkpoints;
}

// The target jumps halfway through, while the follower is still moving: the
// velocity carried across frames must stay consistent too.
constexpr f32 target_at(f32 time) {
    return time < 1.0f ? 10.0f : -4.0f;
}
constexpr Vec3 target3_at(f32 time) {
    return time < 1.0f ? Vec3{10, -2, 5} : Vec3{-4, 3, 0};
}

template <typename T, typename Step>
void check_frame_rate_independent(Step make_step, f32 tolerance) {
    const auto reference = run_at<T>(kFrameRates[0], make_step());
    for (const usize rate : kFrameRates) {
        CAPTURE(rate);
        const auto trajectory = run_at<T>(rate, make_step());
        for (usize c = 0; c < trajectory.size(); ++c) {
            CAPTURE(c);
            CHECK(near(trajectory[c], reference[c], tolerance));
        }
    }
}

} // namespace

TEST_CASE("damp covers half the distance every half-life") {
    CHECK(damp(0.0f, 8.0f, 0.5f, 0.5f) == doctest::Approx(4.0f));
    CHECK(damp(0.0f, 8.0f, 0.5f, 1.0f) == doctest::Approx(6.0f));
    CHECK(damp(3.0f, 8.0f, 0.0f, 0.1f) == 8.0f); // no half-life: snaps
    CHECK(near(damp(Vec2{}, Vec2{4, -4}, 1.0f, 1.0f), Vec2{2, -2}));
}

TEST_CASE("damp is frame-rate independent") {
    check_frame_rate_independent<f32>(
        [] {
            return [value = 0.0f](f32 dt, f32 time) mutable {
                return value = damp(value, target_at(time), 0.2f, dt);
            };
        },
        1e-4f);
    check_frame_rate_independent<Vec3>(
        [] {
            return [value = Vec3{}](f32 dt, f32 time) mutable {
                return value = damp(value, target3_at(time), 0.2f, dt);
            };
        },
        1e-4f);
}

TEST_CASE("smooth_damp reaches the target without overshooting from rest") {
    f32 value    = 0.0f;
    f32 velocity = 0.0f;
    f32 previous = value;
    for (int frame = 0; frame < 600; ++frame) {
        value = smooth_damp(value, 10.0f, velocity, 0.3f, 1.0f / 60.0f);
        CHECK(value >= previous); // monotonic: never turns back
        CHECK(value <= 10.0f);
        previous = value;
    }
    CHECK(value == doctest::Approx(10.0f));
    CHECK(velocity == doctest::Approx(0.0f).epsilon(1e-4));
}

TEST_CASE("smooth_damp is frame-rate independent") {
    check_frame_rate_independent<f32>(
        [] {
            return [value = 0.0f, velocity = 0.0f](f32 dt, f32 time) mutable {
                return value = smooth_damp(value, target_at(time), velocity, 0.3f, dt);
            };
        },
        1e-4f);
    check_frame_rate_independent<Vec3>(
        [] {
            return [value = Vec3{}, velocity = Vec3{}](f32 dt, f32 time) mutable {
                return value = smooth_damp(value, target3_at(time), velocity, 0.3f, dt);
            };
        },
        1e-4f);
}

TEST_CASE("angles are smoothed along the shortest arc") {
    const f32 from = radians(170.0f);
    const f32 to   = radians(-170.0f);

    SUBCASE("damp_angle") {
        const f32 halfway = damp_angle(from, to, 1.0f, 1.0f);
        CHECK(near(std::fabs(halfway), kPi, 1e-5f)); // through ±180°, not through 0°
    }
    SUBCASE("smooth_damp_angle") {
        f32 angle    = from;
        f32 velocity = 0.0f;
        for (int frame = 0; frame < 120; ++frame) {
            angle = smooth_damp_angle(angle, to, velocity, 0.2f, 1.0f / 60.0f);
            // Never sweeps through the 340° long way round.
            CHECK(std::fabs(angle) >= radians(169.9f));
        }
        CHECK(near(angle, to, 1e-3f));
    }
    SUBCASE("frame-rate independent across the ±π seam") {
        check_frame_rate_independent<f32>(
            [&] {
                return [angle = from, velocity = 0.0f, to](f32 dt, f32) mutable {
                    return angle = smooth_damp_angle(angle, to, velocity, 0.3f, dt);
                };
            },
            1e-4f);
    }
}

TEST_CASE("quaternions are smoothed along the shortest arc") {
    const Quat from = Quat::from_axis_angle(kUp, 0.0f);
    const Quat to   = Quat::from_axis_angle(kUp, radians(90.0f));

    SUBCASE("damp") {
        CHECK(near(damp(from, to, 1.0f, 1.0f), Quat::from_axis_angle(kUp, radians(45.0f))));
        // The same rotation with the opposite sign must not take the long way.
        const Quat negated{-to.x, -to.y, -to.z, -to.w};
        CHECK(near(damp(from, negated, 1.0f, 1.0f), Quat::from_axis_angle(kUp, radians(45.0f))));
    }
    SUBCASE("damp is frame-rate independent") {
        check_frame_rate_independent<Quat>(
            [&] {
                return [q = from, to](f32 dt, f32) mutable { return q = damp(q, to, 0.2f, dt); };
            },
            1e-4f);
    }
    SUBCASE("smooth_damp settles on the target and stays a unit rotation") {
        Quat q = from;
        Vec4 velocity{};
        for (int frame = 0; frame < 300; ++frame) {
            q = smooth_damp(q, to, velocity, 0.3f, 1.0f / 60.0f);
            CHECK(near(length(q), 1.0f));
        }
        CHECK(near(q, to, 1e-5f));
    }
    SUBCASE("smooth_damp is frame-rate independent, to a small tolerance") {
        // Renormalizing after each step is not linear: the trajectories agree
        // closely, but not to the last bit like the scalar version.
        check_frame_rate_independent<Quat>(
            [&] {
                return [q = from, velocity = Vec4{}, to](f32 dt, f32) mutable {
                    return q = smooth_damp(q, to, velocity, 0.3f, dt);
                };
            },
            1e-3f);
    }
}
