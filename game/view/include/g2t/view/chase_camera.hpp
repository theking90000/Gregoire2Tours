#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/gfx/camera.hpp>

namespace g2t::view {

// Where the demo's camera goes, behind and above the plane, like the
// gallery's lane view (`just gallery`, /lanes.html). Provisional: the real
// chase camera, with its lag and effects, is C05's.
struct ChaseCameraSettings {
    f32 follow          = 0.5f;   // how much of the plane's sideways and vertical moves it follows
    f32 back            = 120.0f; // metres behind the plane (at least)
    f32 height          = 30.0f;  // metres above it, for `back` metres behind
    f32 look_ahead      = 160.0f; // what it looks at, ahead of the plane
    f32 landscape_fov_y = 50.0f;  // degrees, on a wide screen
    f32 portrait_fov_y  = 64.0f;  // degrees, on a phone held upright
    // Half the width that must stay visible where the camera looks: the
    // three lanes and a little of the streets.
    f32 half_width = 100.0f;
    f32 z_near     = 1.0f;
};

struct ChaseCamera {
    Vec3d       eye; // in the world: everything else is drawn relative to it
    gfx::Camera camera;
};

// Frames the plane at `plane` (its centre) on a screen `aspect` wide for 1
// high, whose visible part is `safe` (normalized, y down, like
// platform::safe_rect()). The picture is centred on the safe area (lens
// shift); on a narrow screen the field of view widens and the camera steps
// back until the lanes fit in the safe area's width. `z_far` is the fog's end.
[[nodiscard]] ChaseCamera chase_camera(Vec3d plane, f32 aspect, const Rect& safe, f32 z_far,
                                       const ChaseCameraSettings& settings = {}) noexcept;

} // namespace g2t::view
