#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/animation_lab.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using g2t::testing::near;

namespace {

constexpr f32 kDt = static_cast<f32>(kStep);

void run(sim::AnimationLab& lab, f32 seconds) {
    const auto steps = static_cast<int>(seconds / kDt);
    for (int i = 0; i < steps; ++i) {
        lab.step(kDt);
    }
}

} // namespace

TEST_CASE("the followers catch the target before it jumps again") {
    sim::AnimationLab lab;
    run(lab, sim::AnimationLab::kTargetPeriod - 0.1f);
    const sim::LabState& state = lab.state();
    CHECK(distance(state.smooth_follower, state.target) < 0.02f);
    CHECK(distance(state.spring_follower, state.target) < 0.2f); // still bouncing a little

    const Vec2 first_target = state.target;
    run(lab, 0.2f);
    CHECK(lab.state().target != first_target);
}

TEST_CASE("the sequence keeps looping without exhausting the timeline") {
    sim::AnimationLab lab;
    run(lab, 600.0f); // ten minutes

    const Vec2 before = lab.state().sequence_position;
    run(lab, 0.3f);
    CHECK_FALSE(near(lab.state().sequence_position, before)); // still moving
}

TEST_CASE("lab states blend field by field") {
    const sim::LabState from{.target = {0, 0}, .sequence_size = 1.0f};
    const sim::LabState to{.target = {1, -1}, .sequence_size = 2.0f};
    const sim::LabState half = interpolate(from, to, 0.5f);
    CHECK(near(half.target, Vec2{0.5f, -0.5f}));
    CHECK(half.sequence_size == doctest::Approx(1.5f));
}
