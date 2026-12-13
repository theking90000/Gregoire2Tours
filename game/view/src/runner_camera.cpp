#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/view/runner_camera.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {

f32 portrait_amount(f32 aspect) noexcept {
    return saturate(inverse_lerp(4.0f / 3.0f, 0.5f, aspect));
}

Vec2 runner_anchor(Vec2 plane, f32 floor_y, f32 aspect,
                   const RunnerCameraSettings& settings) noexcept {
    const f32 follow_x =
        lerp(settings.landscape_follow_x, settings.portrait_follow_x, portrait_amount(aspect));
    return {plane.x * follow_x, floor_y + ((plane.y - floor_y) * settings.follow_y)};
}

CameraRig runner_camera(f64 distance, Vec2 anchor, f32 speed_factor, f32 aspect, const Rect& safe,
                        f32 z_far, const sim::Lanes& lanes, const RunnerCameraSettings& settings,
                        bool steady_tilt) noexcept {
    // Wider field of view in portrait, as in the gallery.
    const f32 portrait = portrait_amount(aspect);
    const f32 base_fov = radians(lerp(settings.landscape_fov_y, settings.portrait_fov_y, portrait));

    // The framing follows the field of view without the speed's widening:
    // at top speed the same camera sees more around the plane, which looks
    // smaller and faster.
    const f32 safe_width = std::max(safe.size().x, 0.1f);
    const f32 tan_x      = std::tan(0.5f * base_fov) * aspect * safe_width;

    // Tilted down so that the plane is plane_screen_y down the safe area:
    // that far below the middle of the picture, in the field of view.
    const f32 elevation =
        radians(lerp(settings.landscape_elevation, settings.portrait_elevation, portrait));
    const f32  below    = (2.0f * settings.plane_screen_y) - 1.0f; // -1 top, 1 bottom
    const auto off_axis = [&](f32 fov) {
        return std::atan(below * safe.size().y * std::tan(0.5f * fov));
    };

    // Back far enough for the plane, wings included, in an outer lane once
    // the camera has caught up with it. Seen off the axis, the plane is a
    // little nearer than `back` along it, hence the cosines.
    const f32 follow_x = lerp(settings.landscape_follow_x, settings.portrait_follow_x, portrait);
    const f32 plane_offset = (lanes.lane_spacing * (1.0f - follow_x)) + settings.plane_half_width;
    const f32 depth_ratio  = std::cos(off_axis(base_fov)) / std::cos(elevation);
    const f32 back         = std::max(settings.back, plane_offset / (tan_x * depth_ratio));
    const f32 fov_y = base_fov + radians((settings.speed_fov * saturate(speed_factor)) +
                                         (settings.boost_fov * saturate(speed_factor - 1.0f)));
    // Steady: tilted as without the speed's widening, and higher by the
    // plane's angle under the axis that the widening adds.
    const f32 tilt   = elevation - off_axis(steady_tilt ? base_fov : fov_y);
    const f32 height = back * std::tan(steady_tilt ? tilt + off_axis(fov_y) : elevation);

    CameraRig rig;
    rig.eye    = Vec3d{anchor.x, anchor.y, distance} + Vec3{0.0f, height, -back};
    rig.camera = {
        .forward = {0.0f, -std::sin(tilt), std::cos(tilt)},
        .up      = kUp,
        .fov_y   = fov_y,
        .aspect  = aspect,
        .z_near  = settings.z_near,
        .z_far   = z_far,
        // The safe area's centre becomes the picture's centre (normalized
        // device coordinates: y up).
        .lens_shift = {(2.0f * safe.center().x) - 1.0f, 1.0f - (2.0f * safe.center().y)},
    };
    return rig;
}

CameraRig RunnerCamera::update(Vec3d plane, f32 floor_y, f32 speed_factor, f32 dt, f32 aspect,
                               const Rect& safe, f32 z_far, const sim::Lanes& lanes,
                               std::optional<f32> height, bool soaring) noexcept {
    follow_.frequency     = soaring ? settings_.soar_frequency : settings_.frequency;
    follow_.damping_ratio = settings_.damping_ratio;
    follow_.target = runner_anchor({static_cast<f32>(plane.x), static_cast<f32>(plane.y)}, floor_y,
                                   aspect, settings_);
    if (!started_) {
        follow_.value = follow_.target; // no swoop in at the start
        started_      = true;
    }
    follow_.update(dt);
    if (height) {
        // Pinned: its speed is the height's, for the spring to go on with.
        follow_.velocity.y = pinned_ && dt > 0.0f ? (*height - *pinned_) / dt : 0.0f;
        follow_.value.y    = *height;
    }
    pinned_              = height;
    shake_.frequency     = settings_.shake_frequency;
    shake_.damping_ratio = settings_.shake_damping;
    shake_.update(dt);
    recoil_.frequency     = settings_.recoil_frequency;
    recoil_.damping_ratio = settings_.recoil_damping;
    recoil_.update(dt);
    CameraRig rig = runner_camera(plane.z, follow_.value + shake_.value, speed_factor, aspect, safe,
                                  z_far, lanes, settings_, height.has_value());
    // Pulled back along its view: the same picture, smaller.
    rig.eye = rig.eye - to_vec3d(rig.camera.forward * recoil_.value);

    // The tremor: the view turns a little about the eye, wearing off.
    tremor_time_ += dt;
    trauma_ = std::fmax(trauma_ - (settings_.trauma_decay * dt), 0.0f);
    if (trauma_ > 0.0f) {
        const Vec3 angles  = tremor_angles(trauma_, tremor_time_, settings_);
        const Vec3 forward = rig.camera.forward;
        const Vec3 right   = normalize(cross(forward, rig.camera.up));
        const Quat turn    = Quat::from_axis_angle(rig.camera.up, angles.x) *
                             Quat::from_axis_angle(right, angles.y) *
                             Quat::from_axis_angle(forward, angles.z);
        rig.camera.forward = normalize(turn * forward);
        rig.camera.up      = normalize(turn * rig.camera.up);
    }
    return rig;
}

Vec3 tremor_angles(f32 trauma, f32 time, const RunnerCameraSettings& settings) noexcept {
    const f32 shake = saturate(trauma) * saturate(trauma);
    const f32 phase = kTau * settings.tremor_frequency * time;
    // Two sines a non-multiple apart per axis, each axis its own: a wobble
    // in [-1, 1] that does not repeat soon.
    const auto wobble = [&](f32 a, f32 b, f32 offset) {
        return 0.6f * std::sin((phase * a) + offset) + 0.4f * std::sin((phase * b) + 2.0f * offset);
    };
    return {
        radians(settings.tremor_angle) * shake * wobble(1.0f, 1.73f, 0.4f),
        radians(settings.tremor_angle) * shake * wobble(0.87f, 2.11f, 1.9f),
        radians(settings.tremor_roll) * shake * wobble(0.61f, 1.37f, 3.1f),
    };
}

void RunnerCamera::shake(f32 side, f32 strength) noexcept {
    shake_.velocity += Vec2{side, 0.5f} * (settings_.shake_speed * strength);
    trauma_ = std::fmin(trauma_ + (settings_.trauma_per_shake * strength), 1.0f);
}

void RunnerCamera::crash(f32 side, f32 strength, f32 recoil) noexcept {
    shake_.velocity += Vec2{side, 0.5f} * (settings_.shake_speed * strength);
    trauma_        = 1.0f;
    recoil_.target = recoil;
}

} // namespace g2t::view
