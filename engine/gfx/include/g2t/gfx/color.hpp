#pragma once

#include <g2t/core/types.hpp>

#include <cmath>

namespace g2t::gfx {

// A colour in linear RGB, the space where light adds up. Every colour the
// renderer is given (vertex colours, light, sky, clear colour) is linear;
// the conversion to sRGB for the screen happens once, at the very end.
struct Color {
    f32 r = 0.0f;
    f32 g = 0.0f;
    f32 b = 0.0f;
    f32 a = 1.0f;

    friend constexpr bool operator==(const Color&, const Color&) noexcept = default;
};

// The exact sRGB transfer function (IEC 61966-2-1), linear → encoded. The
// shaders use the same formula (shaders/lit.glsl).
[[nodiscard]] inline f32 linear_to_srgb(f32 linear) noexcept {
    if (linear <= 0.0031308f) {
        return linear <= 0.0f ? 0.0f : 12.92f * linear;
    }
    return linear >= 1.0f ? 1.0f : (1.055f * std::pow(linear, 1.0f / 2.4f)) - 0.055f;
}

// Encoded sRGB → linear, e.g. for a colour picked by eye as #RRGGBB.
[[nodiscard]] inline f32 srgb_to_linear(f32 encoded) noexcept {
    if (encoded <= 0.04045f) {
        return encoded / 12.92f;
    }
    return std::pow((encoded + 0.055f) / 1.055f, 2.4f);
}

// The colour a #RRGGBB hex code means, in linear RGB:
// `constexpr`-free but cheap, `srgb(0xA3D18F)`.
[[nodiscard]] inline Color srgb(u32 hex) noexcept {
    const auto channel = [hex](u32 shift) {
        return srgb_to_linear(static_cast<f32>((hex >> shift) & 0xFFu) / 255.0f);
    };
    return {channel(16), channel(8), channel(0), 1.0f};
}

// Encodes a linear colour for an 8-bit, non-sRGB target (alpha untouched).
[[nodiscard]] inline Color encode_srgb(Color linear) noexcept {
    return {linear_to_srgb(linear.r), linear_to_srgb(linear.g), linear_to_srgb(linear.b), linear.a};
}

// The sRGB code 0xRRGGBB of a linear colour (the inverse of srgb()), e.g.
// for the web page's CSS (C16 T6).
[[nodiscard]] inline u32 srgb_code(Color linear) noexcept {
    const Color e       = encode_srgb(linear);
    const auto  channel = [](f32 v) {
        return static_cast<u32>(std::lround(std::fmin(std::fmax(v, 0.0f), 1.0f) * 255.0f));
    };
    return (channel(e.r) << 16u) | (channel(e.g) << 8u) | channel(e.b);
}

} // namespace g2t::gfx
