#include <g2t/view/runner_camera.hpp>
#include <g2t/view/takeoff.hpp>

#include <algorithm>

namespace g2t::view {

namespace {

// How far along the run the plane is at `k` (the look's seconds): from
// `start` of the speed, a steady acceleration for `accel`, then a steady
// speed; 1 at `end`.
[[nodiscard]] f32 rolled(f32 k, f32 start, f32 accel, f32 end) noexcept {
    const auto distance = [start, accel](f32 t) {
        const f32 gained = 1.0f - start;
        return t < accel ? (start * t) + (gained * t * t / (2.0f * accel))
                         : (start * accel) + (0.5f * gained * accel) + (t - accel);
    };
    return distance(std::clamp(k, 0.0f, end)) / distance(end);
}

} // namespace

TakeoffPose takeoff_pose(Seconds time, Seconds duration, f32 run, f32 drop,
                         const TakeoffLook& look) noexcept {
    // In the look's seconds: its times are for its own length.
    const auto end = static_cast<f32>(look.lift_off + look.climb);
    const f32  k   = duration > 0.0 ? static_cast<f32>(time / duration) * end : end;

    const auto lift_off = static_cast<f32>(look.lift_off);
    const auto climb    = static_cast<f32>(look.climb);
    const auto from     = static_cast<f32>(look.pitch_from);
    const f32  up       = anim::ease(look.pitch_ease, saturate((k - from) / (lift_off - from)));
    const f32  level =
        anim::ease(look.level_ease, saturate((k - lift_off - (climb * look.level_from)) /
                                             (climb * (1.0f - look.level_from))));
    return {
        .behind = run * (1.0f - rolled(k, look.start_share, static_cast<f32>(look.accel), end)),
        .below  = drop * (1.0f - anim::ease(look.climb_ease, saturate((k - lift_off) / climb))),
        .pitch  = look.pitch * up * (1.0f - level),
    };
}

f32 takeoff_camera_below(Seconds time, Seconds duration, f32 run, f32 drop, f32 aspect,
                         const TakeoffLook& look) noexcept {
    const auto end  = look.lift_off + look.climb;
    const auto lag  = duration > 0.0 ? look.camera_lag * duration / end : 0.0;
    const f32  late = takeoff_pose(time - lag, duration, run, drop, look).below;
    const f32  hold = lerp(look.landscape_hold, look.portrait_hold, portrait_amount(aspect));
    return late * (1.0f - hold);
}

} // namespace g2t::view
