#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <cmath>
#include <numbers>
#include <span>

namespace g2t::view {

// A craft of the hangar as the view draws it (C33): its model in a livery,
// where its effects leave from, and its spinning parts. The app fills it
// from assets/crafts.json (progress::CraftCatalog); the view never reads
// the catalog. Every point is in the craft model's own terms (metres, its
// base centred at the origin, nose +z, left +x, up +y), as the catalog's.
// The simulation never sees it: every craft flies in the airliner's
// collision box (C33 decision 2).

// A part turned by the view every frame (C33 decision 5: a propeller, a
// rotor, a leg), a model of its own.
struct CraftPart {
    AssetId model;
    Vec3    at{};             // where its axis goes through the craft
    Vec3    pivot{};          // the same point in the part model's own terms
    Vec3    axis{0, 1.0f, 0}; // unit, in the craft's terms
    f32     speed = 0.0f;     // radians a second
    f32     swing = 0.0f;     // signed amplitude in radians, zero for a continuous spin
};

// Where a part is drawn at `time` (seconds), in the craft model's terms:
// craft × translation(at) × rotation(axis, speed·time) × translation(−pivot),
// as a rotation and the offset of the part model's origin.
struct PartPose {
    Quat rotation;
    Vec3 offset{};
};

[[nodiscard]] inline PartPose part_pose(const CraftPart& part, f64 time, f32 phase = 0) noexcept {
    // The angle wrapped first: f32 keeps it precise however long the game.
    const f64 turn = std::fmod(static_cast<f64>(part.speed) * time + phase, 2.0 * std::numbers::pi);
    const f32 angle = static_cast<f32>(turn);
    const Quat spin =
        Quat::from_axis_angle(part.axis, part.swing == 0.0f ? angle : part.swing * std::sin(angle));
    return {.rotation = spin, .offset = part.at - (spin * part.pivot)};
}

struct CraftLook {
    static constexpr usize kMaxParts = 4;

    AssetId model;
    // The point put where the simulation flies (its collision box's centre).
    Vec3 centre{};
    // Character portrait angle in the hangar only (degrees).
    f32  preview_yaw = 0.0f;
    Vec3 body_at{}; // origin of the body mesh in the assembled craft
    // Where the wing trails (C18) and a bump's sparks leave from, left (+x)
    // then right; none when `trail_count` is 0.
    std::array<Vec3, 2> trails{};
    u32                 trail_count = 0;
    Vec3                explosion{}; // the crash's centre (C18)
    // Where the afterburner's flames leave (C25), left then right.
    std::array<Vec3, 2> nozzles{};
    u32                 nozzle_count = 0;
    // Its moving parts, each drawn once its model is on the GPU.
    std::array<CraftPart, kMaxParts> parts{};
    u32                              part_count = 0;

    [[nodiscard]] std::span<const Vec3> trail_points() const noexcept {
        return std::span{trails}.first(trail_count);
    }
    [[nodiscard]] std::span<const Vec3> nozzle_points() const noexcept {
        return std::span{nozzles}.first(nozzle_count);
    }
    [[nodiscard]] std::span<const CraftPart> spinning() const noexcept {
        return std::span{parts}.first(part_count);
    }
};

// The airliner in its standard livery (C15: Aerolis), essential: drawn
// until crafts.json has arrived, its points those the game had written in
// code before C33 (C18's wingtips, C25's nozzles). The same as its entry
// of assets/crafts.json (tests: crafts_tests.cpp, crafts.test.mjs).
inline constexpr CraftLook kAirlinerLook{
    .model        = asset_id("plane.airliner"),
    .centre       = Vec3{0.0f, 7.747f, 0.0f},
    .trails       = {Vec3{22.5f, 6.147f, -6.0f}, Vec3{-22.5f, 6.147f, -6.0f}},
    .trail_count  = 2,
    .explosion    = {0.0f, 7.747f, 0.0f},
    .nozzles      = {Vec3{6.8f, 4.147f, 1.2f}, Vec3{-6.8f, 4.147f, 1.2f}},
    .nozzle_count = 2,
};

} // namespace g2t::view
