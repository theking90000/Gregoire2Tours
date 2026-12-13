#include <g2t/view/runner_camera.hpp>
#include <g2t/view/takeoff.hpp>

#include <algorithm>

namespace g2t::view {

namespace {

// The speed (shares of the start speed) at `k` (the look's seconds), and
// the distance covered since the first order: up to the peak at a steady
// rate, then braking back to 1, quadratically.
struct Rolled {
    f32 distance = 0.0f;
    f32 speed    = 0.0f;
};

[[nodiscard]] Rolled rolled(f32 k, const TakeoffLook& look) noexcept {
    const auto length = static_cast<f32>(look.length);
    const auto boost  = static_cast<f32>(look.boost);
    const f32  start  = look.start_share;
    const f32  peak   = look.peak_share;
    const f32  t      = std::clamp(k, 0.0f, length);
    if (t < boost) {
        return {
            .distance = (start * t) + ((peak - start) * t * t / (2.0f * boost)),
            .speed    = lerp(start, peak, t / boost),
        };
    }
    const f32 boosted = 0.5f * (start + peak) * boost;
    const f32 span    = length - boost;
    const f32 u       = (t - boost) / span;
    const f32 left    = 1.0f - u;
    return {
        .distance = boosted + (span * (u + ((peak - 1.0f) * (1.0f - (left * left * left)) / 3.0f))),
        .speed    = 1.0f + ((peak - 1.0f) * left * left),
    };
}

} // namespace

TakeoffPose takeoff_pose(Seconds time, Seconds duration, f32 run, f32 drop,
                         const TakeoffLook& look) noexcept {
    // In the look's seconds: its times are for its own length.
    const auto end = static_cast<f32>(look.length);
    const f32  k   = duration > 0.0 ? static_cast<f32>(time / duration) * end : end;

    const auto   lift_off = static_cast<f32>(look.lift_off);
    const auto   climb    = static_cast<f32>(look.climb);
    const auto   from     = static_cast<f32>(look.pitch_from);
    const Rolled now      = rolled(k, look);
    const Rolled all      = rolled(end, look);
    const auto   lifted   = [&](f32 at) {
        return anim::ease(look.climb_ease, saturate((at - lift_off) / climb));
    };
    // The nose follows the path (decision 15, 2026-12-13): the slope of the
    // climb over the run, per look-second; on the runway it comes up to the
    // climb's first slope by the lift-off.
    const auto slope = [&](f32 at) {
        constexpr f32 kH = 1e-3f;
        const f32     u  = (at - lift_off) / climb;
        if (u >= 1.0f) {
            return 0.0f;
        }
        const f32 a     = std::clamp(u, 0.0f, 1.0f - kH);
        const f32 rise  = drop *
                          (anim::ease(look.climb_ease, a + kH) - anim::ease(look.climb_ease, a)) /
                          (kH * climb);
        const f32 ahead = run * rolled(at, look).speed / all.distance;
        return std::atan2(rise, ahead);
    };
    const f32 up = anim::ease(look.pitch_ease, saturate((k - from) / (lift_off - from)));
    return {
        .behind = run * (1.0f - (now.distance / all.distance)),
        .below  = drop * (1.0f - lifted(k)),
        .pitch  = k < lift_off ? up * slope(lift_off) : slope(k),
        .speed  = k > 0.0f ? now.speed : 0.0f,
    };
}

f32 takeoff_camera_below(Seconds time, Seconds duration, f32 run, f32 drop, f32 aspect,
                         const TakeoffLook& look) noexcept {
    const auto lag  = duration > 0.0 ? look.camera_lag * duration / look.length : 0.0;
    const f32  late = takeoff_pose(time - lag, duration, run, drop, look).below;
    const f32  hold = lerp(look.landscape_hold, look.portrait_hold, portrait_amount(aspect));
    return late * (1.0f - hold);
}

} // namespace g2t::view
