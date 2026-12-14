#pragma once

#include <g2t/core/types.hpp>

namespace g2t::audio {

// A value that moves linearly to a target over a number of audio frames, in
// the audio domain: it advances with the frames mixed, never with the
// display's frames, so a fade lasts the same whatever the frame rate (C17
// decision 16). `anim::Tween` is the display-time counterpart.
//
// A new target starts from the value of this instant, never from an end;
// asking again for the target it already has (moving or reached) changes
// nothing, so a request repeated every frame does not restart the ramp.
class Ramp {
public:
    constexpr Ramp() noexcept = default;
    explicit constexpr Ramp(f32 value) noexcept : value_(value), target_(value) {}

    // Moves to `target` over `frames` frames (at once for 0).
    constexpr void set(f32 target, u32 frames) noexcept {
        if (target == target_) {
            return;
        }
        target_ = target;
        if (frames == 0) {
            value_ = target;
            left_  = 0;
            return;
        }
        step_ = (static_cast<f64>(target) - value_) / static_cast<f64>(frames);
        left_ = frames;
    }

    // Goes to `value` at once.
    constexpr void jump(f32 value) noexcept {
        value_  = value;
        target_ = value;
        left_   = 0;
    }

    // The value of this frame, then one frame later.
    constexpr f32 next() noexcept {
        const f32 now = static_cast<f32>(value_);
        advance(1);
        return now;
    }

    // `frames` frames later.
    constexpr void advance(u32 frames) noexcept {
        if (left_ == 0) {
            return;
        }
        if (frames >= left_) {
            value_ = target_; // lands exactly, whatever the rounding on the way
            left_  = 0;
            return;
        }
        value_ += step_ * static_cast<f64>(frames);
        left_ -= frames;
    }

    [[nodiscard]] constexpr f32  value() const noexcept { return static_cast<f32>(value_); }
    [[nodiscard]] constexpr f32  target() const noexcept { return target_; }
    [[nodiscard]] constexpr bool moving() const noexcept { return left_ != 0; }
    [[nodiscard]] constexpr u32  frames_left() const noexcept { return left_; }

private:
    f64 value_  = 0.0; // f64: no drift over a ramp of a few hundred thousand frames
    f64 step_   = 0.0;
    f32 target_ = 0.0f;
    u32 left_   = 0;
};

} // namespace g2t::audio
