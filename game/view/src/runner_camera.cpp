#include <g2t/core/math/scalar.hpp>
#include <g2t/view/runner_camera.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {

Vec2 runner_anchor(Vec2 plane, const sim::Lanes& lanes,
                   const RunnerCameraSettings& settings) noexcept {
    const f32 cruise = sim::altitude_y(1, lanes);
    return {plane.x * settings.follow_x, cruise + ((plane.y - cruise) * settings.follow_y)};
}

CameraRig runner_camera(f64 distance, Vec2 anchor, f32 speed_factor, f32 aspect, const Rect& safe,
                        f32 z_far, const sim::Lanes& lanes,
                        const RunnerCameraSettings& settings) noexcept {
    // Wider field of view in portrait, as in the gallery.
    const f32 portrait = saturate(inverse_lerp(4.0f / 3.0f, 0.5f, aspect));
    const f32 base_fov = radians(lerp(settings.landscape_fov_y, settings.portrait_fov_y, portrait));

    // The framing follows the field of view without the speed's widening:
    // at top speed the same camera sees more around the plane, which looks
    // smaller and faster.
    const f32 safe_width = std::max(safe.size().x, 0.1f);
    const f32 tan_x      = std::tan(0.5f * base_fov) * aspect * safe_width;

    // Back far enough for the plane, wings included, in an outer lane once
    // the camera has caught up with it.
    const f32 plane_offset =
        (lanes.lane_spacing * (1.0f - settings.follow_x)) + settings.plane_half_width;
    const f32 back = std::max(settings.back, plane_offset / tan_x);
    const f32 elevation =
        radians(lerp(settings.landscape_elevation, settings.portrait_elevation, portrait));
    const f32 height = back * std::tan(elevation);

    // Tilted down so that the plane is plane_screen_y down the safe area:
    // that far below the middle of the picture, in the field of view.
    const f32 fov_y    = base_fov + radians(settings.speed_fov * saturate(speed_factor));
    const f32 below    = (2.0f * settings.plane_screen_y) - 1.0f; // -1 top, 1 bottom
    const f32 off_axis = std::atan(below * safe.size().y * std::tan(0.5f * fov_y));
    const f32 tilt     = elevation - off_axis;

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

CameraRig RunnerCamera::update(Vec3d plane, f32 speed_factor, f32 dt, f32 aspect, const Rect& safe,
                               f32 z_far, const sim::Lanes& lanes) noexcept {
    follow_.frequency     = settings_.frequency;
    follow_.damping_ratio = settings_.damping_ratio;
    follow_.target =
        runner_anchor({static_cast<f32>(plane.x), static_cast<f32>(plane.y)}, lanes, settings_);
    if (!started_) {
        follow_.value = follow_.target; // no swoop in at the start
        started_      = true;
    }
    follow_.update(dt);
    return runner_camera(plane.z, follow_.value, speed_factor, aspect, safe, z_far, lanes,
                         settings_);
}

} // namespace g2t::view
