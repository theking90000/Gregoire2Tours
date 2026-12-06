#pragma once

#include <g2t/core/types.hpp>

namespace g2t {

// Duration of one simulation tick.
inline constexpr Seconds kStep = 1.0 / 60.0;

// Converts variable frame times into a whole number of fixed simulation steps.
//
//     const u32 steps = clock.advance(frame_time);
//     for (u32 i = 0; i < steps; ++i) sim.step(input, kStep);
//     view.render(sim, clock.alpha());
class FixedStepClock {
public:
    // Frames longer than this (debugger pause, backgrounded tab) are clamped,
    // so the simulation never has to catch up on an unbounded backlog: the
    // "spiral of death" where catching up makes the next frame even longer.
    static constexpr Seconds kMaxFrameTime = 0.25;

    explicit constexpr FixedStepClock(Seconds step = kStep) noexcept : step_(step) {}

    // Accumulates `frame_time` and returns how many steps to simulate now.
    [[nodiscard]] constexpr u32 advance(Seconds frame_time) noexcept {
        accumulator_ += frame_time < kMaxFrameTime ? frame_time : kMaxFrameTime;
        u32 steps = 0;
        while (accumulator_ >= step_) {
            accumulator_ -= step_;
            ++steps;
        }
        return steps;
    }

    // Progress towards the next step, in [0, 1): how far to interpolate
    // between the previous and the current simulation state when rendering.
    [[nodiscard]] constexpr f32 alpha() const noexcept {
        return static_cast<f32>(accumulator_ / step_);
    }

    // Time accumulated towards the next step, in [0, step): together with the
    // simulated time, where the simulation "virtually" is right now.
    [[nodiscard]] constexpr Seconds accumulated() const noexcept { return accumulator_; }

    [[nodiscard]] constexpr Seconds step() const noexcept { return step_; }

private:
    Seconds step_;
    Seconds accumulator_ = 0.0;
};

} // namespace g2t
