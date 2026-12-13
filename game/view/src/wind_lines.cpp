#include <g2t/core/random.hpp>
#include <g2t/view/wind_lines.hpp>

#include <cmath>

namespace g2t::view {

namespace {

// The streaks' own numbers: the same wind for every game.
constexpr u64 kWindSeed = 0x57196D11E5ULL;

} // namespace

f32 wind_density(f32 speed_factor, const WindLinesSettings& settings) noexcept {
    if (settings.threshold >= 1.0f) {
        return 0.0f;
    }
    return saturate((speed_factor - settings.threshold) / (1.0f - settings.threshold));
}

std::optional<WindLine> wind_line(u32 index, f64 distance, f32 speed, f32 density,
                                  const gfx::Camera&       camera,
                                  const WindLinesSettings& settings) noexcept {
    if (index >= settings.count || density <= 0.0f || speed <= 0.0f) {
        return std::nullopt;
    }
    // Each streak goes round and round its own way, from where it is born
    // to behind the camera; each round it is drawn again (or not, as many
    // as the density asks), somewhere else on the screen.
    Random     line(mix64(kWindSeed, index));
    const f32  born  = lerp(settings.nearest, settings.furthest, line.unit());
    const auto way   = static_cast<f64>(born + settings.behind);
    const f64  turns = (distance * static_cast<f64>(settings.rush) / way) + line.unit();
    const f64  round = std::floor(turns);
    const auto phase = static_cast<f32>(turns - round);
    Random     drawn(mix64(mix64(kWindSeed, index), static_cast<u64>(static_cast<i64>(round))));
    if (drawn.unit() >= density) {
        return std::nullopt;
    }
    const f32 angle = lerp(settings.lowest, kPi - settings.lowest, drawn.unit());
    const f32 reach = lerp(settings.near_screen, settings.far_screen, drawn.unit());

    // Born there on the screen, `born` metres along the view; it rushes
    // along it, so it stays at that angle from the centre, ever further.
    const f32  tan_y   = std::tan(0.5f * camera.fov_y);
    const f32  tan_x   = tan_y * camera.aspect;
    const Vec3 forward = normalize(camera.forward);
    const Vec3 right   = normalize(cross(forward, camera.up));
    const Vec3 up      = cross(right, forward);
    const Vec3 aside   = (right * (reach * std::cos(angle) * tan_x * born)) +
                         (up * (reach * std::sin(angle) * tan_y * born));
    const f32  depth   = born - (phase * static_cast<f32>(way));
    const f32  grown   = settings.grow > 0.0f ? saturate(phase / settings.grow) : 1.0f;
    return WindLine{
        .centre    = aside + (forward * depth),
        .rotation  = rotation_between({0.0f, 0.0f, 1.0f}, forward),
        .length    = speed * settings.trail * grown,
        .thickness = settings.thickness,
    };
}

} // namespace g2t::view
