#include <g2t/view/lab_layout.hpp>

#include <algorithm>

namespace g2t::view {

LabLayout lab_layout(const Rect& safe, f32 aspect_ratio) noexcept {
    // Square panels need equal units on both axes: work in screen units, 1
    // high and `aspect_ratio` wide, then come back to normalized coordinates.
    const f32  aspect = std::max(aspect_ratio, 1e-6f);
    const Vec2 to_units{aspect, 1.0f};
    const Vec2 to_normalized{1.0f / aspect, 1.0f};
    const Vec2 size   = safe.size() * to_units;
    const Vec2 center = safe.center() * to_units;

    // Three panels in a row (or column), with a small margin all around.
    constexpr f32 kFill     = 0.94f;
    const bool    landscape = size.x >= size.y;
    const f32     side =
        kFill * (landscape ? std::min(size.x / 3.0f, size.y) : std::min(size.x, size.y / 3.0f));
    const Vec2 step = landscape ? Vec2{side, 0.0f} : Vec2{0.0f, side};

    const auto panel = [&](Vec2 panel_center) {
        const Vec2 half{0.5f * side, 0.5f * side};
        return Rect{
            .min = (panel_center - half) * to_normalized,
            .max = (panel_center + half) * to_normalized,
        };
    };
    return {
        .grid      = panel(center - step),
        .easing    = panel(center),
        .demos     = panel(center + step),
        .landscape = landscape,
    };
}

} // namespace g2t::view
