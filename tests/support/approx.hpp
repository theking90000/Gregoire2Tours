#pragma once

#include <g2t/core/math.hpp>

#include <doctest/doctest.h>

#include <cmath>
#include <string>

// Tolerant comparisons for the math types: `CHECK(near(a, b))`, with the
// values printed by doctest when the check fails.
namespace g2t::testing {

inline constexpr f32 kTolerance = 1e-5f;

[[nodiscard]] inline bool near(f32 a, f32 b, f32 tolerance = kTolerance) {
    return std::fabs(a - b) <= tolerance;
}

template <Vector V>
[[nodiscard]] bool near(V a, V b, f32 tolerance = kTolerance) {
    const V d = a - b;
    return dot(d, d) <= tolerance * tolerance;
}

// q and -q are the same rotation.
[[nodiscard]] inline bool near(Quat a, Quat b, f32 tolerance = kTolerance) {
    return std::fabs(std::fabs(dot(a, b)) - 1.0f) <= tolerance;
}

[[nodiscard]] inline bool near(const Mat4& a, const Mat4& b, f32 tolerance = kTolerance) {
    for (usize c = 0; c < 4; ++c) {
        if (!near(a[c], b[c], tolerance)) {
            return false;
        }
    }
    return true;
}

} // namespace g2t::testing

namespace doctest {

template <>
struct StringMaker<g2t::Vec2> {
    static String convert(g2t::Vec2 v) {
        return ("(" + std::to_string(v.x) + ", " + std::to_string(v.y) + ")").c_str();
    }
};

template <>
struct StringMaker<g2t::Vec3> {
    static String convert(g2t::Vec3 v) {
        return ("(" + std::to_string(v.x) + ", " + std::to_string(v.y) + ", " +
                std::to_string(v.z) + ")")
            .c_str();
    }
};

template <>
struct StringMaker<g2t::Vec4> {
    static String convert(g2t::Vec4 v) {
        return ("(" + std::to_string(v.x) + ", " + std::to_string(v.y) + ", " +
                std::to_string(v.z) + ", " + std::to_string(v.w) + ")")
            .c_str();
    }
};

template <>
struct StringMaker<g2t::Quat> {
    static String convert(g2t::Quat q) {
        return StringMaker<g2t::Vec4>::convert({q.x, q.y, q.z, q.w});
    }
};

} // namespace doctest
