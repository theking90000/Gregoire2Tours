#pragma once

#include <g2t/core/assert.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <initializer_list>
#include <span>

namespace g2t::anim {

// A point the curve passes through, with the slope (value per second) it
// arrives with and leaves with. Equal slopes give a smooth key; different
// ones, a corner.
struct CurveKey {
    f32 time      = 0.0f;
    f32 value     = 0.0f;
    f32 in_slope  = 0.0f;
    f32 out_slope = 0.0f;
};

// A value over time, through keys joined by cubic Hermite segments: for the
// motions no easing curve describes, such as a nose that dips, rises then
// settles. Defined in code, so a small fixed number of keys suffices and the
// curve is a plain value that never allocates.
//
//     constexpr Curve kDip{{.time = 0.0f, .value = 0.0f},
//                          {.time = 0.2f, .value = -1.0f},
//                          {.time = 0.6f, .value = 0.3f, .in_slope = 1.0f, .out_slope = 1.0f},
//                          {.time = 1.0f, .value = 0.0f}};
//     pitch = kDip(time);
class Curve {
public:
    static constexpr usize kMaxKeys = 16;

    struct Point {
        f32 time  = 0.0f;
        f32 value = 0.0f;
    };

    constexpr Curve() = default;

    // Keys in increasing time order.
    constexpr Curve(std::initializer_list<CurveKey> keys) noexcept {
        for (const CurveKey& key : keys) {
            push(key);
        }
    }

    // Passes through `points` with slopes chosen to flow smoothly: each
    // inner point takes the slope between its neighbours (Catmull-Rom), and
    // the ends are flat so the motion eases out of the first point and into
    // the last.
    [[nodiscard]] static constexpr Curve smooth(std::initializer_list<Point> points) noexcept {
        Curve curve;
        for (const Point& point : points) {
            curve.push({.time = point.time, .value = point.value});
        }
        for (usize i = 1; i + 1 < curve.count_; ++i) {
            const CurveKey& before   = curve.keys_[i - 1];
            const CurveKey& after    = curve.keys_[i + 1];
            const f32       slope    = (after.value - before.value) / (after.time - before.time);
            curve.keys_[i].in_slope  = slope;
            curve.keys_[i].out_slope = slope;
        }
        return curve;
    }

    // Value at `time`; before the first key and after the last, the curve
    // holds their value.
    [[nodiscard]] constexpr f32 operator()(f32 time) const noexcept {
        if (count_ == 0) {
            return 0.0f;
        }
        if (time <= keys_[0].time) {
            return keys_[0].value;
        }
        usize next = 1;
        while (next < count_ && keys_[next].time < time) {
            ++next;
        }
        if (next == count_) {
            return keys_[count_ - 1].value;
        }
        return hermite(keys_[next - 1], keys_[next], time);
    }

    [[nodiscard]] constexpr std::span<const CurveKey> keys() const noexcept {
        return {keys_.data(), count_};
    }

    [[nodiscard]] constexpr f32 start_time() const noexcept {
        return count_ > 0 ? keys_[0].time : 0.0f;
    }
    [[nodiscard]] constexpr f32 end_time() const noexcept {
        return count_ > 0 ? keys_[count_ - 1].time : 0.0f;
    }

private:
    constexpr void push(CurveKey key) noexcept {
        G2T_ASSERT(count_ < kMaxKeys, "too many keys for a Curve");
        G2T_ASSERT(count_ == 0 || keys_[count_ - 1].time < key.time, "keys out of order");
        keys_[count_] = key;
        ++count_;
    }

    // Cubic Hermite interpolation between two keys. Slopes are per second, so
    // they are scaled by the segment's length to become tangents in the
    // segment's own [0, 1] parameter.
    [[nodiscard]] static constexpr f32 hermite(const CurveKey& a, const CurveKey& b,
                                               f32 time) noexcept {
        const f32 span = b.time - a.time;
        const f32 s    = (time - a.time) / span;
        const f32 s2   = s * s;
        const f32 s3   = s2 * s;
        // The Hermite basis: how much each end's value and slope weigh at s.
        const f32 from_value = 2.0f * s3 - 3.0f * s2 + 1.0f;
        const f32 from_slope = s3 - 2.0f * s2 + s;
        const f32 to_value   = 3.0f * s2 - 2.0f * s3;
        const f32 to_slope   = s3 - s2;
        return from_value * a.value + from_slope * span * a.out_slope + to_value * b.value +
               to_slope * span * b.in_slope;
    }

    std::array<CurveKey, kMaxKeys> keys_{};
    usize                          count_ = 0;
};

} // namespace g2t::anim
