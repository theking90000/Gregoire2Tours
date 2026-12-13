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
    const auto   level_at = static_cast<f32>(look.level_from);
    const f32    up       = anim::ease(look.pitch_ease, saturate((k - from) / (lift_off - from)));
    const f32    level = anim::ease(look.level_ease, saturate((k - level_at) / (end - level_at)));
    const Rolled now   = rolled(k, look);
    const Rolled all   = rolled(end, look);
    return {
        .behind = run * (1.0f - (now.distance / all.distance)),
        .below  = drop * (1.0f - anim::ease(look.climb_ease, saturate((k - lift_off) / climb))),
        .pitch  = look.pitch * up * (1.0f - level),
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
