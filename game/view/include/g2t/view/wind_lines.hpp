#pragma once

#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/camera.hpp>

#include <optional>

namespace g2t::view {

// The wind rushing past (C18, decision 8): thin light streaks around the
// edges of the picture, none below a speed, more and more above it. Each
// streak is born far ahead, already off the centre of the screen and away
// from the plane (low in the middle of the picture), and rushes towards the
// camera along its view: seen from there it flies outwards from the
// centre, never towards it, never over the plane. Nothing is kept: where
// each is follows from the distance flown (frozen by a pause) and its
// number. Starting values, tuned by eye.
struct WindLinesSettings {
    u32 count = 28; // at most, in fixed memory: one batch
    // Under the afterburner's boost (C25), up to this many: denser.
    u32 boosted_count = 48;

    // None at or below this share of the speed ramp (sim::Flight::
    // speed_factor), all of them at its top.
    f32 threshold = 0.15f;

    // Where each is born on the screen: this far from its centre, of the
    // way to its edge (an ellipse), at an angle from the horizontal of at
    // least `lowest` (radians, negative: a little below it) on either side;
    // never in the bottom sector, where the plane and its lanes are.
    f32 near_screen = 0.55f;
    f32 far_screen  = 1.0f;
    f32 lowest      = radians(-10.0f);
    // How far ahead along the view it is born (m), how far behind the
    // camera it is gone.
    f32 nearest  = 60.0f;
    f32 furthest = 150.0f;
    f32 behind   = 10.0f;
    // How fast it rushes past, of the plane's speed (wind on top of it).
    f32 rush = 1.3f;

    f32 thickness = 0.2f;  // m
    f32 trail     = 0.07f; // s: its length is the plane's speed times this
    f32 grow      = 0.2f;  // of its way: its length grows in from nothing

    u32 color = 0xEEF4FF; // sRGB
    f32 glow  = 0.7f;     // of its colour given off, unlit
};

// A streak as drawn: its middle relative to the eye, turned from +z along
// its way, its length and its thickness (m).
struct WindLine {
    Vec3 centre;
    Quat rotation;
    f32  length    = 0.0f;
    f32  thickness = 0.0f;
};

// How many of the streaks fly at `speed_factor` (0 to 1): their share.
[[nodiscard]] f32 wind_density(f32 speed_factor, const WindLinesSettings& settings = {}) noexcept;

// Streak `index` once the plane has flown `distance` metres at `speed`
// (m/s, its length) with `density` of them about (wind_density), for
// `camera` (its direction and lens); nullopt when it is not flying.
[[nodiscard]] std::optional<WindLine> wind_line(u32 index, f64 distance, f32 speed, f32 density,
                                                const gfx::Camera&       camera,
                                                const WindLinesSettings& settings = {}) noexcept;

} // namespace g2t::view
