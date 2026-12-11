#include <g2t/view/sun_shadow.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace g2t::view {

namespace {

[[nodiscard]] f64 dot(Vec3 axis, Vec3d p) noexcept {
    return (static_cast<f64>(axis.x) * p.x) + (static_cast<f64>(axis.y) * p.y) +
           (static_cast<f64>(axis.z) * p.z);
}

// `value` moved down to a whole number of `step`s.
[[nodiscard]] f64 snap(f64 value, f64 step) noexcept {
    return std::floor(value / step) * step;
}

} // namespace

SunShadow sun_shadow(Vec3d focus, Vec3d eye, Vec3 sun, const ShadowSettings& settings, u32 texels,
                     ClipDepth depth) noexcept {
    // The sun's axes, as Mat4::look_at builds them (it looks down -sun).
    const Vec3 forward = normalize(sun) * -1.0f;
    const Vec3 hint    = std::fabs(forward.y) > 0.99f ? Vec3{0.0f, 0.0f, 1.0f} : kUp;
    const Vec3 right   = normalize(cross(forward, hint));
    const Vec3 up      = cross(right, forward);

    // The box's corners on those axes (absolute, in double precision).
    std::array<f64, 3> low{1e300, 1e300, 1e300};
    std::array<f64, 3> high{-1e300, -1e300, -1e300};
    for (u32 i = 0; i < 8; ++i) {
        const Vec3d corner{
            focus.x + static_cast<f64>((i & 1u) != 0 ? settings.half_width : -settings.half_width),
            static_cast<f64>((i & 2u) != 0 ? settings.high : settings.low),
            focus.z + static_cast<f64>((i & 4u) != 0 ? settings.ahead : -settings.behind),
        };
        const std::array<f64, 3> along{dot(right, corner), dot(up, corner), dot(forward, corner)};
        for (usize a = 0; a < 3; ++a) {
            low.at(a)  = std::min(low.at(a), along.at(a));
            high.at(a) = std::max(high.at(a), along.at(a));
        }
    }
    // The map's extent does not depend on where the box is: its centre
    // moves by whole texels.
    const f64  half_r   = 0.5 * (high[0] - low[0]);
    const f64  half_u   = 0.5 * (high[1] - low[1]);
    const f64  texel_r  = 2.0 * half_r / static_cast<f64>(std::max(texels, 1u));
    const f64  texel_u  = 2.0 * half_u / static_cast<f64>(std::max(texels, 1u));
    const f64  centre_r = snap(0.5 * (low[0] + high[0]), texel_r);
    const f64  centre_u = snap(0.5 * (low[1] + high[1]), texel_u);
    const f64  nearest  = low[2] - static_cast<f64>(settings.toward_sun); // towards the sun
    const auto range    = static_cast<f32>(high[2] - nearest);

    // The sun's view of camera-relative positions: its axes as rows, the
    // eye's offset in double precision first (small once subtracted).
    const auto off_r = static_cast<f32>(dot(right, eye) - centre_r);
    const auto off_u = static_cast<f32>(dot(up, eye) - centre_u);
    const auto off_f = static_cast<f32>(dot(forward, eye) - nearest);
    // clang-format off
    const Mat4 view = Mat4::from_columns({right.x, up.x, -forward.x, 0},
                                         {right.y, up.y, -forward.y, 0},
                                         {right.z, up.z, -forward.z, 0},
                                         {off_r,   off_u, -off_f,    1});
    // clang-format on
    const auto r          = static_cast<f32>(half_r);
    const auto u          = static_cast<f32>(half_u);
    const Mat4 projection = Mat4::orthographic(-r, r, -u, u, 0.0f, range, depth);
    return {.view_projection = projection * view, .depth_range = range};
}

} // namespace g2t::view
