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

// Position of a mesh in the assembled craft. Scale acts about the
// mesh's origin, before the rotation and translation.
struct PartPose {
    Quat rotation;
    Vec3 offset{};
    f32  scale = 1.0f;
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
    static constexpr usize kMaxParts = 7;

    AssetId model;
    // The point put where the simulation flies (its collision box's centre).
    Vec3 centre{};
    // Character portrait angle in the hangar only (degrees).
    f32  preview_yaw = 0.0f;
    Vec3 body_at{}; // origin of the body mesh in the assembled craft
    f32  duck_pitch = 0.0f;
    Vec3 duck_shift{};
    Vec3 jump_turn{};
    // Wing trails (C18), also the aircraft's bump sparks, left (+x)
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

// Action weights on the play clock, including the follow-through of
// hanging parts after a jump, a change of lane or a landing.
struct CraftMotion {
    f32 crouch        = 0.0f;
    f32 jump          = 0.0f;
    f32 jump_phase    = 0.0f; // time through a deliberate jump, from take-off to touchdown
    f32 remaining_dip = 0.0f; // metres down to the underpass, zero for a landing
    f32 riding        = 0.0f; // feet settle on the board as it opens

    f32 landing       = 0.0f;
    f32 boost         = 0.0f;
    f32 turn          = 0.0f; // signed bank, positive towards the left
    f32 trailing_turn = 0.0f;
    f32 trailing_lift = 0.0f; // jump positive, compression negative

    [[nodiscard]] f32 stride() const noexcept {
        return saturate(1.0f - riding - boost) * (1.0f - crouch - jump - landing);
    }
};

struct CarpetRide;

// Blend interrupted actions on the play clock, preserving a late duck.
[[nodiscard]] CraftMotion runner_motion(CraftMotion previous, CraftMotion target,
                                        const CarpetRide& ride, f32 boost, f32 turn,
                                        f32 dt) noexcept;

// All anchors are measured on the assembled character at rest. A knee
// follows its thigh in the running cycle too, including at zero crouch.
struct CraftPose {
    PartPose                                   body;
    std::array<PartPose, CraftLook::kMaxParts> parts{};
};
[[nodiscard]] CraftPose craft_pose(const CraftLook& look, Seconds run_time, Seconds spin_time,
                                   CraftMotion motion) noexcept;

// Jet origins in the assembled craft, after posing its limbs.
[[nodiscard]] std::array<Vec3, 2> craft_nozzles(const CraftLook& look,
                                                const CraftPose& pose) noexcept;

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
