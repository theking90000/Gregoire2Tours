#include <g2t/anim/interpolate.hpp>
#include <g2t/anim/smooth.hpp>
#include <g2t/sim/animation_lab.hpp>

#include <array>

namespace g2t::sim {

namespace {

using anim::Ease;

// Where the target goes, in turn: spread out so that every jump is long and
// changes direction.
constexpr std::array kTargets{
    Vec2{-0.7f, 0.5f},  Vec2{0.6f, -0.5f}, Vec2{0.1f, 0.7f},
    Vec2{-0.5f, -0.6f}, Vec2{0.8f, 0.6f},  Vec2{-0.1f, -0.1f},
};

constexpr f32 kSmoothTime = 0.35f;

constexpr Vec2 kSequenceStart{-0.6f, -0.6f};

} // namespace

LabState interpolate(const LabState& from, const LabState& to, f32 t) noexcept {
    const anim::StateBlend blend{t};
    return {
        .target            = blend(from.target, to.target),
        .smooth_follower   = blend(from.smooth_follower, to.smooth_follower),
        .spring_follower   = blend(from.spring_follower, to.spring_follower),
        .sequence_position = blend(from.sequence_position, to.sequence_position),
        .sequence_size     = blend(from.sequence_size, to.sequence_size),
    };
}

AnimationLab::AnimationLab()
    : spring_{.frequency = 1.2f, .damping_ratio = 0.35f}, timeline_({.tracks = 2, .steps = 16}),
      sequence_position_(timeline_.add(kSequenceStart)), sequence_size_(timeline_.add(1.0f)) {
    state_.target            = kTargets[0];
    state_.sequence_position = kSequenceStart;
    spring_.target           = kTargets[0];
    queue_sequence();
}

void AnimationLab::step(f32 dt) noexcept {
    target_age_ += dt;
    if (target_age_ >= kTargetPeriod) {
        target_age_ -= kTargetPeriod;
        target_index_ = (target_index_ + 1) % kTargets.size();
    }
    const Vec2 target = kTargets[target_index_];

    state_.target = target;
    state_.smooth_follower =
        anim::smooth_damp(state_.smooth_follower, target, smooth_velocity_, kSmoothTime, dt);
    spring_.target = target;
    spring_.update(dt);
    state_.spring_follower = spring_.value;

    timeline_.update(dt);
    if (!timeline_.is_playing(sequence_position_) && !timeline_.is_playing(sequence_size_)) {
        queue_sequence();
    }
    state_.sequence_position = timeline_.value(sequence_position_);
    state_.sequence_size     = timeline_.value(sequence_size_);
}

// One lap around the box, each leg with its own easing, the size popping in
// between: a sequence on each track, with wait_for to hand over between them.
void AnimationLab::queue_sequence() noexcept {
    const auto position = sequence_position_;
    const auto size     = sequence_size_;

    timeline_.tween(position, Vec2{0.6f, -0.6f}, 0.7f, Ease::BackOut);
    timeline_.wait_for(size, position);
    timeline_.tween(size, 1.8f, 0.2f, Ease::BackOut);
    timeline_.tween(size, 1.0f, 0.4f, Ease::BounceOut);
    timeline_.wait_for(position, size);
    timeline_.tween(position, Vec2{0.6f, 0.6f}, 0.9f, Ease::ElasticOut);
    timeline_.tween(position, Vec2{-0.6f, 0.6f}, 0.6f, Ease::CubicInOut);
    timeline_.wait(position, 0.2f);
    timeline_.tween(position, kSequenceStart, 0.8f, Ease::BounceOut);
    timeline_.wait(position, 0.4f);
}

} // namespace g2t::sim
