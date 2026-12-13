#pragma once

#include <g2t/anim/burst.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/flight.hpp>

#include <optional>

namespace g2t::view {

// What the plane's actions show (C18, T5): a puff of air pushed down under
// it at a jump, spread around it at its landing, pushed up over it as it
// ducks; sparks off a wingtip at a bump against the wall or the side of an
// obstacle (the camera's shake is the rules' and the flight's, unchanged).
// Brief and small, never over the plane's way ahead: each rides along
// with the plane at `ride` of its speed (left behind slowly, never
// thrown at the camera). Starting values, tuned by eye. Colours are sRGB.
struct ActionLook {
    f32 ride = 0.85f; // of the plane's speed the bursts keep

    u32 puff_color = 0xF4F6FA; // air: balls of one colour
    f32 puff_glow  = 0.35f;

    // Metres from the plane's centre: under it, over it.
    f32 under = 5.0f;
    f32 over  = 6.0f;

    anim::BurstSettings jump_puff{
        .count       = 8,
        .speed       = 35.0f,
        .drag        = 7.0f,
        .lifetime    = 0.35f,
        .size        = 2.6f,
        .jitter      = 0.5f,
        .normal      = {0.0f, -1.0f, 0.0f},
        .shape       = anim::BurstShape::Cone,
        .spread      = radians(55.0f),
        .life_jitter = 0.3f,
        .start_out   = 1.5f,
        .swell       = 0.25f,
        .birth       = 0.3f,
        .death       = 0.0f,
    };
    // A flat ring around the plane (across `normal`, up).
    anim::BurstSettings land_puff{
        .count       = 10,
        .speed       = 80.0f,
        .drag        = 9.0f,
        .lifetime    = 0.32f,
        .size        = 2.2f,
        .jitter      = 0.4f,
        .normal      = {0.0f, 1.0f, 0.0f},
        .shape       = anim::BurstShape::Ring,
        .life_jitter = 0.3f,
        .start_out   = 4.0f,
        .swell       = 0.4f,
        .birth       = 0.0f, // born small near the fuselage, grown out by the wings
        .death       = 0.0f,
    };
    anim::BurstSettings duck_puff{
        .count       = 6,
        .speed       = 22.0f,
        .drag        = 8.0f,
        .lifetime    = 0.28f,
        .size        = 2.2f,
        .jitter      = 0.5f,
        .normal      = {0.0f, 1.0f, 0.0f},
        .shape       = anim::BurstShape::Cone,
        .spread      = radians(45.0f),
        .life_jitter = 0.3f,
        .start_out   = 1.0f,
        .swell       = 0.25f,
        .birth       = 0.3f,
        .death       = 0.0f,
    };
    // Off the wingtip that hit, outwards (`normal` set to that side), a
    // little up and back, falling: the coins' golden sparks' mesh.
    anim::BurstSettings sparks{
        .count       = 14,
        .speed       = 70.0f,
        .drag        = 6.0f,
        .lifetime    = 0.4f,
        .size        = 1.4f,
        .jitter      = 0.6f,
        .normal      = {1.0f, 0.3f, -0.4f},
        .shape       = anim::BurstShape::Cone,
        .spread      = radians(50.0f),
        .gravity     = {0.0f, -120.0f, 0.0f},
        .life_jitter = 0.4f,
        .death       = 0.2f,
        .spin        = 2.0f,
    };
};

// The actions' bursts, as numbered in SceneView's effects.
enum class ActionBurst : u8 {
    JumpPuff,
    LandPuff,
    DuckPuff,
    Sparks,
};

// A burst that a change of the plane's hop calls for, from `before` to
// `now`: a jump's take-off (up into the air), a landing (out of the air:
// onto a surface, or slammed into a duck), a duck. None for the rest (off
// a roof's end, rising out of a duck).
[[nodiscard]] constexpr std::optional<ActionBurst> hop_burst(sim::Hop before, sim::Hop now,
                                                             sim::AirPhase phase) noexcept {
    if (before == now) {
        return std::nullopt;
    }
    if (now == sim::Hop::Air) {
        return phase == sim::AirPhase::Rise ? std::optional{ActionBurst::JumpPuff} : std::nullopt;
    }
    if (before == sim::Hop::Air) {
        return ActionBurst::LandPuff;
    }
    if (now == sim::Hop::Duck) {
        return ActionBurst::DuckPuff;
    }
    return std::nullopt;
}

// Where a burst emitted at `origin` (z: the distance flown then) is drawn
// once the plane is at `plane_z`: it rides along at `ride` of its speed.
[[nodiscard]] constexpr Vec3d riding(Vec3d origin, f64 plane_z, f32 ride) noexcept {
    return {origin.x, origin.y, origin.z + ((plane_z - origin.z) * static_cast<f64>(ride))};
}

} // namespace g2t::view
