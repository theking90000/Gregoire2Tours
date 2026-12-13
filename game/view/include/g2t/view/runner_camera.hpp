#pragma once

#include <g2t/anim/spring.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/gfx/camera.hpp>
#include <g2t/sim/lanes.hpp>

#include <optional>

namespace g2t::view {

// The runner's camera (C05, decisions 7 and 21): low and close behind the
// plane, following its moves with a slight lag, looking ahead along the
// lanes with the plane low on the screen, its field of view widening with
// the speed. On a phone held upright it comes closer, centres on the plane
// and looks down more, for less sky (decisions 21, 31). Starting values,
// tuned by eye.
struct RunnerCameraSettings {
    f32 back = 75.0f; // metres behind the plane (at least)
    // How far above the plane it is, seen from the plane: degrees above the
    // horizontal, on a wide screen and upright.
    f32 landscape_elevation = 12.0f;
    f32 portrait_elevation  = 34.0f;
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
    // Under the afterburner (C25 T5), climbing and coming down some 240 m
    // in about a second: a stiffer spring, which keeps the plane in view
    // (the climb is eased by the simulation already).
    f32 soar_frequency = 7.0f; // Hz

    f32 landscape_fov_y = 50.0f; // degrees, on a wide screen
    f32 portrait_fov_y  = 72.0f; // degrees, on a phone held upright
    f32 speed_fov       = 8.0f;  // degrees added at the top speed
    // Under the afterburner's boost (C25: three times as fast), degrees
    // more: the speed felt, kept short of a fish-eye.
    f32 boost_fov = 7.0f;

    // A short shake when the plane hits the grid's wall (decision 30): a
    // kick of shake_speed m/s on a stiff spring, moving the whole rig.
    f32 shake_speed     = 40.0f;
    f32 shake_frequency = 7.0f; // Hz
    f32 shake_damping   = 0.3f;
    // And a tremor of the view (C18, the user's feedback of 2026-12-13: the
    // rig's shake alone does not show, the plane moving with it): each
    // shake adds `trauma_per_shake` × its strength to a trauma (at most
    // 1, a crash's), which wears off at `trauma_decay` per second; the
    // view turns by up to `tremor_angle` (yaw, pitch) and `tremor_roll`
    // degrees × trauma², along a deterministic wobble of about
    // `tremor_frequency` Hz.
    f32 trauma_per_shake = 0.8f;
    f32 trauma_decay     = 1.4f;
    f32 tremor_angle     = 10.0f;
    f32 tremor_roll      = 6.0f;
    f32 tremor_frequency = 8.0f;
    // A bump the rules count (or a front contact they forgive) that did not
    // hit the wall or a side (a debug bump, a front contact got clear of):
    // a shake this share of the wall's (C18, the user's request of
    // 2026-12-13: the first bump shakes a little; below the wall's, far
    // below a crash's, whose trauma is full).
    f32 bump_shake = 0.7f;
    // The pull back at a crash (C18, decision 6): a spring to the distance
    // asked of crash().
    f32 recoil_frequency = 1.4f; // Hz
    f32 recoil_damping   = 0.8f;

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
// view, and beyond 1 (to 2: the afterburner's boost, C25) a little more; `z_far` is the fog's end.
// The plane stays where it is on the screen: the camera tilts with the field of view, or with
// `steady_tilt` (C13 T4: the take-off's speed peak, which comes and goes in a second) keeps its
// tilt, the horizon where it was, and rises to see the plane there.
[[nodiscard]] CameraRig runner_camera(f64 distance, Vec2 anchor, f32 speed_factor, f32 aspect,
                                      const Rect& safe, f32 z_far, const sim::Lanes& lanes,
                                      const RunnerCameraSettings& settings    = {},
                                      bool                        steady_tilt = false) noexcept;

// The view's tremor (C18): yaw, pitch and roll in radians for a trauma (0
// to 1) at `time` seconds of shaking. Deterministic, smooth, never
// repeating soon (sums of sines at frequencies that are not multiples).
[[nodiscard]] Vec3 tremor_angles(f32 trauma, f32 time,
                                 const RunnerCameraSettings& settings = {}) noexcept;

// What a frame's bumps have done so far (C18): against the wall and the
// sides of obstacles (the flight's), and counted by the rules (bumps and
// forgiven front contacts).
struct BumpCounts {
    u32 edge    = 0;
    u32 side    = 0;
    u32 counted = 0;
};

// Whether the rules counted a bump since `before` that hit neither the wall
// nor a side (those shake already, the same frame): the camera then
// shakes by `bump_shake`. None before the first frame.
[[nodiscard]] constexpr bool counted_only(const std::optional<BumpCounts>& before,
                                          const BumpCounts&                now) noexcept {
    return before && now.counted != before->counted && now.edge == before->edge &&
           now.side == before->side;
}

// The camera of a game: runner_camera() with the lag.
//
//     const CameraRig rig =
//         camera.update(plane, floor_y, speed_factor, dt, aspect, safe, fog_end, lanes);
class RunnerCamera {
public:
    explicit RunnerCamera(const RunnerCameraSettings& settings = {}) noexcept
        : settings_(settings) {}

    // `plane`: what to follow (without the impact with the wall, which the
    // camera lets the plane do on the screen). `floor_y`: the riding height
    // over the surface under it (sim::Flight). `dt`: the animation's time
    // step (zero during a pause: it freezes). `height`: during the take-off
    // (C13 decision 16, view::takeoff_camera_below), the height the camera
    // centres itself on, exactly; its spring goes on from there, at the
    // speed it had, once the plane flies. Its tilt is then steady
    // (runner_camera). `soaring`: under the afterburner (C25 T5), the
    // floor at the plane's soaring height, the spring stiffer.
    [[nodiscard]] CameraRig update(Vec3d plane, f32 floor_y, f32 speed_factor, f32 dt, f32 aspect,
                                   const Rect& safe, f32 z_far, const sim::Lanes& lanes,
                                   std::optional<f32> height  = std::nullopt,
                                   bool               soaring = false) noexcept;

    // Shakes the camera, sideways towards `side` (+1 left, -1 right) and up,
    // `strength` times as hard as against the wall.
    void shake(f32 side, f32 strength = 1.0f) noexcept;

    // A crash (C18, decision 6): a shake `strength` times a bump's, towards
    // `side`, a full trauma, and the camera pulls back `recoil` metres
    // further behind the plane (on a spring), framing the explosion; until
    // the next game.
    void crash(f32 side, f32 strength, f32 recoil) noexcept;

    [[nodiscard]] const RunnerCameraSettings& settings() const noexcept { return settings_; }
    [[nodiscard]] f32                         trauma() const noexcept { return trauma_; }

private:
    RunnerCameraSettings settings_;
    anim::Spring<Vec2>   follow_;
    anim::Spring<Vec2>   shake_;
    anim::Spring<f32>    recoil_;             // metres further back (C18)
    f32                  trauma_      = 0.0f; // the tremor (C18)
    f32                  tremor_time_ = 0.0f;
    bool                 started_     = false;
    std::optional<f32>   pinned_; // the last take-off height
};

} // namespace g2t::view
