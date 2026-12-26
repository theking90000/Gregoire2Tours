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
    Vec3    fold{};           // duck rotation in degrees around X, Y, Z
    Vec3    slide{};          // travel of the joint in its parent's frame
    u32     parent = 0;       // body or one-based index of an earlier part
    Vec3    jump_fold{};      // rotation at the jump's apex
    Vec3    jump_slide{};
};

// Where a part is drawn at `time` (seconds), in the craft model's terms:
// craft × translation(at) × rotation(axis, speed·time) × translation(−pivot),
// as a rotation and the offset of the part model's origin.
struct PartPose {
    Quat rotation;
    Vec3 offset{};
};

[[nodiscard]] inline Quat part_rotation(const CraftPart& part, f64 time, f32 phase,
                                        f32 stride) noexcept {
    // The angle wrapped first: f32 keeps it precise however long the game.
    const f64 turn = std::fmod(static_cast<f64>(part.speed) * time + phase, 2.0 * std::numbers::pi);
    const f32 angle = static_cast<f32>(turn);
    const f32 swing = part.swing * stride;
    return Quat::from_axis_angle(part.axis, part.swing == 0.0f ? angle : swing * std::sin(angle));
}

[[nodiscard]] inline PartPose part_pose(const CraftPart& part, f64 time, f32 phase = 0) noexcept {
    const Quat spin = part_rotation(part, time, phase, 1.0f);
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
    f32  duck_pitch = 0.0f;
    Vec3 duck_shift{};
    Vec3 jump_turn{};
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

    [[nodiscard]] bool articulated() const noexcept {
        return duck_pitch != 0.0f || duck_shift != Vec3{} || jump_turn != Vec3{};
    }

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

// Both weights are zero at rest or during a stride. A landing briefly
// reuses the start of the crouch to absorb the impact.
struct CraftMotion {
    f32 crouch        = 0.0f;
    f32 jump          = 0.0f;
    f32 remaining_dip = 0.0f; // metres down to the underpass, zero for a landing
    f32 riding        = 0.0f; // feet settle on the board as it opens

    [[nodiscard]] f32 stride() const noexcept { return (1.0f - riding) * (1.0f - crouch - jump); }
};

// All anchors are measured on the assembled character at rest. A knee
// follows its thigh in the running cycle too, including at zero crouch.
using PartPoses = std::array<PartPose, CraftLook::kMaxParts>;
[[nodiscard]] PartPoses craft_parts(const CraftLook& look, Seconds run_time, Seconds spin_time,
                                    CraftMotion motion) noexcept;

// Turn the torso about the craft centre and remove idle lift, bank and pitch
// as it folds. Shift is relative to the simulation, including its six-metre dip.
void pose_body(const CraftLook& look, CraftMotion motion, Quat& rotation, Vec3& shift) noexcept;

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
