#include <g2t/anim/ease.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/math/scalar.hpp>

#include <array>
#include <cmath>

namespace g2t::anim {
namespace {

// ---------------------------------------------------------------- In curves

f32 sine_in(f32 t) noexcept {
    return 1.0f - std::cos(t * kPi / 2.0f);
}
f32 quad_in(f32 t) noexcept {
    return t * t;
}
f32 cubic_in(f32 t) noexcept {
    return t * t * t;
}
f32 quart_in(f32 t) noexcept {
    return t * t * t * t;
}
f32 quint_in(f32 t) noexcept {
    return t * t * t * t * t;
}
f32 circ_in(f32 t) noexcept {
    return 1.0f - std::sqrt(1.0f - t * t);
}

// 2^(10(t-1)) is 1/1024 at t = 0, not 0: pin the start so the curve does not
// jump when it begins.
f32 expo_in(f32 t) noexcept {
    return t <= 0.0f ? 0.0f : std::exp2(10.0f * t - 10.0f);
}

// Pulls back by about 10 % before leaving.
f32 back_in(f32 t) noexcept {
    constexpr f32 kOvershoot = 1.70158f;
    return t * t * ((kOvershoot + 1.0f) * t - kOvershoot);
}

// Three decaying oscillations, growing towards the end.
f32 elastic_in(f32 t) noexcept {
    if (t <= 0.0f || t >= 1.0f) {
        return t <= 0.0f ? 0.0f : 1.0f;
    }
    constexpr f32 kAngularFrequency = kTau / 3.0f;
    return -std::exp2(10.0f * t - 10.0f) * std::sin((10.0f * t - 10.75f) * kAngularFrequency);
}

// A ball dropped on the floor: the bounce is naturally an Out curve.
f32 bounce_out(f32 t) noexcept {
    constexpr f32 kGravity = 7.5625f; // chosen so the first arc lands at t = 1/2.75
    constexpr f32 kSpan    = 2.75f;
    if (t < 1.0f / kSpan) {
        return kGravity * t * t;
    }
    if (t < 2.0f / kSpan) {
        t -= 1.5f / kSpan;
        return kGravity * t * t + 0.75f;
    }
    if (t < 2.5f / kSpan) {
        t -= 2.25f / kSpan;
        return kGravity * t * t + 0.9375f;
    }
    t -= 2.625f / kSpan;
    return kGravity * t * t + 0.984375f;
}

f32 bounce_in(f32 t) noexcept {
    return 1.0f - bounce_out(1.0f - t);
}

// ---------------------------------------------------------------- variants

using Curve = f32 (*)(f32) noexcept;

f32 out(Curve in, f32 t) noexcept {
    return 1.0f - in(1.0f - t);
}

f32 in_out(Curve in, f32 t) noexcept {
    return t < 0.5f ? in(2.0f * t) / 2.0f : 1.0f - in(2.0f - 2.0f * t) / 2.0f;
}

} // namespace

f32 ease(Ease curve, f32 t) noexcept {
    t = saturate(t);
    switch (curve) {
    case Ease::Linear: return t;
    case Ease::SineIn: return sine_in(t);
    case Ease::SineOut: return out(sine_in, t);
    case Ease::SineInOut: return in_out(sine_in, t);
    case Ease::QuadIn: return quad_in(t);
    case Ease::QuadOut: return out(quad_in, t);
    case Ease::QuadInOut: return in_out(quad_in, t);
    case Ease::CubicIn: return cubic_in(t);
    case Ease::CubicOut: return out(cubic_in, t);
    case Ease::CubicInOut: return in_out(cubic_in, t);
    case Ease::QuartIn: return quart_in(t);
    case Ease::QuartOut: return out(quart_in, t);
    case Ease::QuartInOut: return in_out(quart_in, t);
    case Ease::QuintIn: return quint_in(t);
    case Ease::QuintOut: return out(quint_in, t);
    case Ease::QuintInOut: return in_out(quint_in, t);
    case Ease::ExpoIn: return expo_in(t);
    case Ease::ExpoOut: return out(expo_in, t);
    case Ease::ExpoInOut: return in_out(expo_in, t);
    case Ease::CircIn: return circ_in(t);
    case Ease::CircOut: return out(circ_in, t);
    case Ease::CircInOut: return in_out(circ_in, t);
    case Ease::BackIn: return back_in(t);
    case Ease::BackOut: return out(back_in, t);
    case Ease::BackInOut: return in_out(back_in, t);
    case Ease::ElasticIn: return elastic_in(t);
    case Ease::ElasticOut: return out(elastic_in, t);
    case Ease::ElasticInOut: return in_out(elastic_in, t);
    case Ease::BounceIn: return bounce_in(t);
    case Ease::BounceOut: return bounce_out(t);
    case Ease::BounceInOut: return in_out(bounce_in, t);
    }
    return t;
}

namespace {

// In the enum's order.
constexpr std::array<std::string_view, kEaseCount> kEaseNames{
    "linear",        "sine-in",    "sine-out",    "sine-in-out",    "quad-in",   "quad-out",
    "quad-in-out",   "cubic-in",   "cubic-out",   "cubic-in-out",   "quart-in",  "quart-out",
    "quart-in-out",  "quint-in",   "quint-out",   "quint-in-out",   "expo-in",   "expo-out",
    "expo-in-out",   "circ-in",    "circ-out",    "circ-in-out",    "back-in",   "back-out",
    "back-in-out",   "elastic-in", "elastic-out", "elastic-in-out", "bounce-in", "bounce-out",
    "bounce-in-out",
};

} // namespace

std::string_view name(Ease curve) noexcept {
    return kEaseNames.at(static_cast<usize>(curve));
}

std::optional<Ease> parse_ease(std::string_view name) noexcept {
    for (usize i = 0; i < kEaseNames.size(); ++i) {
        if (kEaseNames.at(i) == name) {
            return static_cast<Ease>(i);
        }
    }
    return std::nullopt;
}

f32 CubicBezier::operator()(f32 t) const noexcept {
    G2T_ASSERT(0.0f <= x1 && x1 <= 1.0f && 0.0f <= x2 && x2 <= 1.0f);
    t = saturate(t);

    // Each coordinate is a cubic in the curve parameter s, in Horner form.
    const f32 cx = 3.0f * x1;
    const f32 bx = 3.0f * (x2 - x1) - cx;
    const f32 ax = 1.0f - cx - bx;
    const f32 cy = 3.0f * y1;
    const f32 by = 3.0f * (y2 - y1) - cy;
    const f32 ay = 1.0f - cy - by;

    const auto x_at  = [&](f32 s) { return ((ax * s + bx) * s + cx) * s; };
    const auto y_at  = [&](f32 s) { return ((ay * s + by) * s + cy) * s; };
    const auto dx_at = [&](f32 s) { return (3.0f * ax * s + 2.0f * bx) * s + cx; };

    // The curve gives y as a function of x, but both are parametrized by s:
    // find the s where x(s) = t. Newton converges in a few steps on typical
    // curves but stalls where the curve is nearly vertical; bisection, slower
    // but certain (x is monotonic when x1 and x2 lie in [0, 1]), takes over.
    constexpr f32 kPrecision = 1e-6f;

    f32 s = t;
    for (int i = 0; i < 8; ++i) {
        const f32 error = x_at(s) - t;
        const f32 slope = dx_at(s);
        if (std::fabs(error) < kPrecision) {
            return y_at(s);
        }
        if (std::fabs(slope) < kPrecision) {
            break;
        }
        s -= error / slope;
    }

    f32 low  = 0.0f;
    f32 high = 1.0f;
    s        = t;
    while (high - low > kPrecision) {
        const f32 x = x_at(s);
        if (std::fabs(x - t) < kPrecision) {
            break;
        }
        (x < t ? low : high) = s;
        s                    = 0.5f * (low + high);
    }
    return y_at(s);
}

} // namespace g2t::anim
