#pragma once

#include <g2t/anim/spring.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/gfx/camera.hpp>
#include <g2t/sim/lanes.hpp>

namespace g2t::view {

// The runner's camera (C05, decisions 7 and 21): low and close behind the
// plane, following its moves with a slight lag, looking ahead along the
// lanes with the plane low on the screen, its field of view widening with
// the speed. The same angle on every screen; on a phone held upright it
// comes closer and centres on the plane. Starting values, tuned by eye.
struct RunnerCameraSettings {
    f32 back = 75.0f; // metres behind the plane (at least)
    // How far above the plane it is, seen from the plane: degrees above the
    // horizontal.
    f32 elevation = 12.0f;
    // Where the plane sits on the screen (at rest, in its lane): 0 at the
    // top of the safe area, 1 at its bottom. The camera looks ahead, the
    // plane below the middle.
    f32 plane_screen_y = 0.7f;

    // How much of the plane's sideways offset from the grid's centre the
    // camera follows: on a wide screen the plane moves on the screen and
    // the other lanes stay in view; upright, the camera follows it all and
    // the opposite lane may be cut when the plane is on an edge.
    f32 landscape_follow_x = 0.75f;
    f32 portrait_follow_x  = 1.0f;
    // How much of a jump or a duck it follows (a floor change, all of it).
    f32 follow_y = 0.6f;
    // The lag: a spring pulling the camera after the plane.
    f32 frequency     = 2.2f; // Hz
    f32 damping_ratio = 0.9f;

    f32 landscape_fov_y = 50.0f; // degrees, on a wide screen
    f32 portrait_fov_y  = 72.0f; // degrees, on a phone held upright
    f32 speed_fov       = 8.0f;  // degrees added at the top speed

    // Must stay visible: the plane this far either side of its centre.
    f32 plane_half_width = 28.0f;
    f32 z_near           = 1.0f;
};

struct CameraRig {
    Vec3d       eye; // in the world: everything else is drawn relative to it
    gfx::Camera camera;
};

// 0 on a wide screen, 1 on a phone held upright (`aspect`: width / height).
[[nodiscard]] f32 portrait_amount(f32 aspect) noexcept;

// Where the camera centres itself (x, y) when the plane is at `plane`
// (x, y) above a floor at `floor_y` and has stopped moving.
[[nodiscard]] Vec2 runner_anchor(Vec2 plane, f32 floor_y, f32 aspect,
                                 const RunnerCameraSettings& settings = {}) noexcept;

// Frames the plane flying `distance` metres along, the camera centred on
// `anchor` (x, y), on a screen `aspect` wide for 1 high, whose visible part
// is `safe` (normalized, y down, like platform::safe_rect()). The picture is
// centred on the safe area (lens shift). On a narrow screen the camera
// widens its field of view and steps back until the plane fits in the safe
// area; the lanes next to the plane's are visible further ahead.
// `speed_factor` (0 to 1, sim::Flight::speed_factor) widens the field of
// view; `z_far` is the fog's end.
[[nodiscard]] CameraRig runner_camera(f64 distance, Vec2 anchor, f32 speed_factor, f32 aspect,
                                      const Rect& safe, f32 z_far, const sim::Lanes& lanes,
                                      const RunnerCameraSettings& settings = {}) noexcept;

// The camera of a game: runner_camera() with the lag.
//
//     const CameraRig rig =
//         camera.update(plane, floor_y, speed_factor, dt, aspect, safe, fog_end, lanes);
class RunnerCamera {
public:
    explicit RunnerCamera(const RunnerCameraSettings& settings = {}) noexcept
        : settings_(settings) {}

    // `dt` is the animation's time step (zero during a pause: it freezes).
    // `floor_y`: the height of the floor under the plane (sim::Flight).
    [[nodiscard]] CameraRig update(Vec3d plane, f32 floor_y, f32 speed_factor, f32 dt, f32 aspect,
                                   const Rect& safe, f32 z_far, const sim::Lanes& lanes) noexcept;

    [[nodiscard]] const RunnerCameraSettings& settings() const noexcept { return settings_; }

private:
    RunnerCameraSettings settings_;
    anim::Spring<Vec2>   follow_;
    bool                 started_ = false;
};

} // namespace g2t::view
