#pragma once

#include <g2t/anim/burst.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/types.hpp>

#include <array>

namespace g2t::view {

// The explosion of a crash into the front of something (C18, decisions 4
// to 6), in place of C06's dive: the plane vanishes in a white flash (the
// interface's veil), a fireball (balls swelling from white-hot through
// yellow, orange and red to soot), a column of smoke rising, debris in the
// plane's colours thrown up and falling, sparks; the camera shakes hard
// and pulls back. Its animation starts slowed down, back to full speed
// after `slow_ramp`: the end of the game (rules, 1.5 s) is not slowed.
// Not for the end of two bumps: the plane then surrenders to the jets
// (C10, `surrender`). Starting values, tuned by eye. Colours are sRGB.
struct ExplosionLook {
    Seconds flash         = 0.1;   // the white veil, fading out
    f32     flash_opacity = 0.85f; // at its start
    // The slow motion (decision 5): the explosion's time runs at
    // `slow_rate` at the crash, back to 1 linearly over `slow_ramp`.
    f32     slow_rate = 0.3f;
    Seconds slow_ramp = 0.5;
    // The camera: kicked this many times as hard as by a bump, pulled back
    // this many metres (decision 6).
    f32 shake  = 3.0f;
    f32 recoil = 30.0f;

    // The fireball's looks, hot to cold (its last, soot); the smoke's,
    // dark to light; the debris', the plane's colours.
    std::array<u32, 5> fire{0xFFE9A0, 0xFFC93F, 0xFF8A22, 0xD8461F, 0x5A524B};
    std::array<f32, 5> fire_glow{0.9f, 0.8f, 0.7f, 0.45f, 0.0f};
    std::array<u32, 2> smoke{0x6A635D, 0xA39D96};
    std::array<u32, 4> debris{0xF3EFE8, 0xDCD8D2, 0x3B3E45, 0xE07A3A};

    // A short bright core, the size of the plane.
    anim::BurstSettings flare{
        .count    = 6,
        .speed    = 14.0f,
        .drag     = 4.0f,
        .lifetime = 0.3f,
        .size     = 20.0f,
        .jitter   = 0.5f,
        .normal   = {0.0f, 1.0f, 0.0f},
        .shape    = anim::BurstShape::Cone,
        .spread   = kPi,
        .swell    = 0.3f,
        .birth    = 0.5f,
        .death    = 0.0f,
        .spin     = 0.5f,
    };
    anim::BurstSettings fireball{
        .count        = 34,
        .speed        = 75.0f,
        .drag         = 3.5f,
        .lifetime     = 1.3f,
        .size         = 16.0f,
        .jitter       = 0.6f,
        .normal       = {0.0f, 1.0f, 0.0f},
        .shape        = anim::BurstShape::Cone,
        .spread       = kPi,
        .gravity      = {0.0f, 7.0f, 0.0f}, // hot air rises
        .life_jitter  = 0.35f,
        .start_out    = 4.0f,
        .swell        = 0.2f,
        .birth        = 0.3f,
        .death        = 0.3f,
        .spin         = 0.3f,
        .stages       = 5,
        .stage_jitter = 0.8f,
    };
    anim::BurstSettings smoke_column{
        .count        = 30,
        .speed        = 30.0f,
        .drag         = 1.0f,
        .lifetime     = 2.4f,
        .size         = 15.0f,
        .jitter       = 0.6f,
        .normal       = {0.0f, 1.0f, 0.0f},
        .shape        = anim::BurstShape::Cone,
        .spread       = 0.5f,
        .gravity      = {0.0f, 18.0f, 0.0f},
        .emit         = 1.6f,
        .life_jitter  = 0.3f,
        .start_out    = 4.0f,
        .swell        = 0.4f,
        .birth        = 0.4f,
        .death        = 0.5f,
        .spin         = 0.2f,
        .stages       = 2,
        .stage_jitter = 0.6f,
    };
    anim::BurstSettings debris_burst{
        .count       = 40,
        .speed       = 60.0f,
        .drag        = 0.7f,
        .lifetime    = 1.8f,
        .size        = 5.0f,
        .jitter      = 0.7f,
        .normal      = {0.0f, 1.0f, -0.45f}, // up, and back towards the camera
        .shape       = anim::BurstShape::Cone,
        .spread      = 1.35f,
        .gravity     = {0.0f, -55.0f, 0.0f},
        .life_jitter = 0.3f,
        .start_out   = 3.0f,
        .death       = 0.5f,
        .spin        = 1.6f,
        .variants    = 4,
    };
    anim::BurstSettings sparks{
        .count       = 24,
        .speed       = 110.0f,
        .drag        = 3.0f,
        .lifetime    = 0.7f,
        .size        = 2.0f,
        .jitter      = 0.6f,
        .normal      = {0.0f, 1.0f, 0.0f},
        .shape       = anim::BurstShape::Cone,
        .spread      = kPi,
        .gravity     = {0.0f, -40.0f, 0.0f},
        .life_jitter = 0.4f,
    };
};

// The explosion's own time, `since` seconds after the crash: slowed down
// to `rate` at first, back to full speed over `ramp` (linearly), then
// running on at full speed. Continuous, never going back.
[[nodiscard]] constexpr f32 slowed_time(f32 since, f32 rate, f32 ramp) noexcept {
    if (since <= 0.0f) {
        return 0.0f;
    }
    if (ramp <= 0.0f) {
        return since;
    }
    // The integral of a rate going from `rate` to 1 over `ramp`.
    const f32 t = since < ramp ? since : ramp;
    const f32 w = (rate * t) + ((1.0f - rate) * t * t / (2.0f * ramp));
    return w + (since - t);
}

// The white flash's opacity `since` seconds after the crash (real time).
[[nodiscard]] constexpr f32 flash_opacity(f32 since, const ExplosionLook& look) noexcept {
    const auto flash = static_cast<f32>(look.flash);
    if (since < 0.0f || since >= flash || flash <= 0.0f) {
        return 0.0f;
    }
    const f32 left = 1.0f - (since / flash);
    return look.flash_opacity * left * left;
}

} // namespace g2t::view
