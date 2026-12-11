#pragma once

#include <g2t/core/types.hpp>

#include <optional>
#include <string_view>

namespace g2t::anim {

// The classic easing curves (see easings.net). Each maps progress in [0, 1]
// to eased progress, with f(0) = 0 and f(1) = 1; Back and Elastic overshoot
// in between. An enum rather than function pointers so that animations can
// later be described in data files.
//
// Out is In played backwards, and InOut is In for the first half and Out for
// the second: all three are built from the same In curve, so they are exactly
// symmetric. (Back and Elastic InOut are therefore a touch softer than
// Penner's originals, which tweak the constants.)
// clang-format off
enum class Ease : u8 {
    Linear,
    SineIn, SineOut, SineInOut,
    QuadIn, QuadOut, QuadInOut,
    CubicIn, CubicOut, CubicInOut,
    QuartIn, QuartOut, QuartInOut,
    QuintIn, QuintOut, QuintInOut,
    ExpoIn, ExpoOut, ExpoInOut,
    CircIn, CircOut, CircInOut,
    BackIn, BackOut, BackInOut,
    ElasticIn, ElasticOut, ElasticInOut,
    BounceIn, BounceOut, BounceInOut,
};
// clang-format on

inline constexpr usize kEaseCount = static_cast<usize>(Ease::BounceInOut) + 1;

// Eased progress. `t` is clamped to [0, 1].
[[nodiscard]] f32 ease(Ease curve, f32 t) noexcept;

// A curve's name in data files: "linear", "sine-in", "sine-out",
// "sine-in-out", "quad-in"... "bounce-in-out"; and back (nullopt when unknown).
[[nodiscard]] std::string_view    name(Ease curve) noexcept;
[[nodiscard]] std::optional<Ease> parse_ease(std::string_view name) noexcept;

// A CSS-style `cubic-bezier(x1, y1, x2, y2)` timing function: a curve drawn
// in a design tool (or copied from a stylesheet) can be reused as is. The
// curve runs from (0, 0) to (1, 1); x1 and x2 must lie in [0, 1], y1 and y2
// may overshoot.
struct CubicBezier {
    f32 x1 = 0.0f;
    f32 y1 = 0.0f;
    f32 x2 = 1.0f;
    f32 y2 = 1.0f;

    // Eased progress. `t` is clamped to [0, 1].
    [[nodiscard]] f32 operator()(f32 t) const noexcept;
};

// The CSS keywords.
inline constexpr CubicBezier kCssEase{0.25f, 0.1f, 0.25f, 1.0f};
inline constexpr CubicBezier kCssEaseIn{0.42f, 0.0f, 1.0f, 1.0f};
inline constexpr CubicBezier kCssEaseOut{0.0f, 0.0f, 0.58f, 1.0f};
inline constexpr CubicBezier kCssEaseInOut{0.42f, 0.0f, 0.58f, 1.0f};

} // namespace g2t::anim
