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
    const auto lifted = [&](f32 at) { return look.climb_curve(saturate((at - lift_off) / climb)); };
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
        const f32 rise  = drop * (look.climb_curve(a + kH) - look.climb_curve(a)) / (kH * climb);
        const f32 ahead = run * rolled(at, look).speed / all.distance;
        return std::atan2(rise, ahead);
    };
    const auto nose = [&](f32 at) {
        const f32 up = anim::ease(look.pitch_ease, saturate((at - from) / (lift_off - from)));
        return at < lift_off ? up * slope(lift_off) : slope(at);
    };
    // Smoothed (the mean of a few samples back), then levelled at the end.
    constexpr int kSamples  = 5;
    const auto    smoothing = static_cast<f32>(look.pitch_smoothing);
    f32           mean      = 0.0f;
    for (int i = 0; i < kSamples; ++i) {
        mean += nose(k - (smoothing * static_cast<f32>(i) / (kSamples - 1)));
    }
    mean /= static_cast<f32>(kSamples);
    const auto level = static_cast<f32>(look.level);
    const f32  flat  = anim::ease(look.level_ease, saturate((k - (end - level)) / level));
    return {
        .behind = run * (1.0f - (now.distance / all.distance)),
        .below  = drop * (1.0f - lifted(k)),
        .pitch  = mean * (1.0f - flat),
        .speed  = k > 0.0f ? now.speed : 0.0f,
    };
}

f32 takeoff_camera_below(Seconds time, Seconds duration, f32 run, f32 drop, f32 aspect,
                         const TakeoffLook& look) noexcept {
    const auto lag  = duration > 0.0 ? look.camera_lag * duration / look.length : 0.0;
    const f32  late = takeoff_pose(time - lag, duration, run, drop, look).below;
    const f32  now  = takeoff_pose(time, duration, run, drop, look).below;
    const f32  hold = lerp(look.landscape_hold, look.portrait_hold, portrait_amount(aspect));
    return std::min(late * (1.0f - hold), now);
}

} // namespace g2t::view
