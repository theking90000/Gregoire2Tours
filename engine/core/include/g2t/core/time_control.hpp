#pragma once

#include <g2t/core/fixed_step.hpp>
#include <g2t/core/types.hpp>

#include <array>

namespace g2t {

// Debug time (C19): pause, slow motion and frame by frame. It only changes
// how much time a frame gives the FixedStepClock; the simulation still
// moves by whole fixed steps, so a game stays deterministic (the same seed
// and the same commands, the same game) at any speed.
//
//     const u32 steps = clock.advance(time.frame(frame_time));
class TimeControl {
public:
    static constexpr std::array<f64, 3> kSpeeds = {1.0, 0.5, 0.25};

    explicit constexpr TimeControl(Seconds step = kStep) noexcept : step_(step) {}

    constexpr void toggle_pause() noexcept {
        paused_        = !paused_;
        pending_steps_ = 0;
    }
    // One step of the simulation, while paused.
    constexpr void step_once() noexcept {
        if (paused_) {
            ++pending_steps_;
        }
    }
    constexpr void slower() noexcept { speed_ = speed_ + 1 < kSpeeds.size() ? speed_ + 1 : speed_; }
    constexpr void faster() noexcept { speed_ = speed_ > 0 ? speed_ - 1 : 0; }

    // The time this frame gives the simulation's clock: `frame_time` at the
    // current speed, nothing while paused, but one whole step for a
    // step_once().
    [[nodiscard]] constexpr Seconds frame(Seconds frame_time) noexcept {
        if (!paused_) {
            return frame_time * speed();
        }
        if (pending_steps_ == 0) {
            return 0.0;
        }
        --pending_steps_;
        return step_;
    }

    [[nodiscard]] constexpr bool paused() const noexcept { return paused_; }
    [[nodiscard]] constexpr f64  speed() const noexcept { return kSpeeds.at(speed_); }
    // Neither paused nor slowed down.
    [[nodiscard]] constexpr bool normal() const noexcept { return !paused_ && speed_ == 0; }

private:
    Seconds step_;
    usize   speed_         = 0; // index in kSpeeds
    u32     pending_steps_ = 0;
    bool    paused_        = false;
};

} // namespace g2t
