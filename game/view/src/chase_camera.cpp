#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/chase_camera.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {

ChaseCamera chase_camera(Vec3d plane, f32 aspect, const Rect& safe, f32 z_far,
                         const ChaseCameraSettings& settings) noexcept {
    // The camera follows a point between the grid's centre and the plane:
    // the plane moves on the screen, and the other lanes stay in view.
    const auto  cruise = static_cast<f64>(sim::altitude_y(1));
    const auto  follow = static_cast<f64>(settings.follow);
    const Vec3d anchor{plane.x * follow, cruise + ((plane.y - cruise) * follow), plane.z};

    // Wider field of view in portrait, as in the gallery.
    const f32 portrait = saturate(inverse_lerp(4.0f / 3.0f, 0.5f, aspect));
    const f32 fov_y    = radians(lerp(settings.landscape_fov_y, settings.portrait_fov_y, portrait));

    // Step back until the grid (half_width either side of its centre, the
    // camera being off-centre by anchor.x) fits in the safe area's width
    // where the camera looks.
    const f32 safe_width = std::max(safe.size().x, 0.1f);
    const f32 tan_x      = std::tan(0.5f * fov_y) * aspect * safe_width;
    const f32 half_width = settings.half_width + std::fabs(static_cast<f32>(anchor.x));
    const f32 back       = std::max(settings.back, (half_width / tan_x) - settings.look_ahead);
    const f32 height     = settings.height * back / settings.back;

    ChaseCamera result;
    result.eye         = anchor + Vec3{0.0f, height, -back};
    const Vec3d target = anchor + Vec3{0.0f, 0.0f, settings.look_ahead};
    result.camera      = {
        .forward = normalize(relative_to(target, result.eye)),
        .up      = kUp,
        .fov_y   = fov_y,
        .aspect  = aspect,
        .z_near  = settings.z_near,
        .z_far   = z_far,
        // The safe area's centre becomes the picture's centre (normalized
        // device coordinates: y up).
        .lens_shift = {(2.0f * safe.center().x) - 1.0f, 1.0f - (2.0f * safe.center().y)},
    };
    return result;
}

} // namespace g2t::view
