#include <g2t/core/math/sweep.hpp>

#include <algorithm>
#include <array>
#include <limits>

namespace g2t {

namespace {

constexpr f32 kInfinity = std::numeric_limits<f32>::infinity();

// One axis of the slab method: the moving interval [low, high] travels by
// `motion` against [fixed_low, fixed_high]. When it starts and stops
// overlapping, in fractions of the motion; nullopt if it never does.
struct Slab {
    f32 enter = -kInfinity;
    f32 exit  = kInfinity;
};

[[nodiscard]] std::optional<Slab> slab(f32 low, f32 high, f32 motion, f32 fixed_low,
                                       f32 fixed_high) noexcept {
    if (motion == 0.0f) {
        if (high > fixed_low && low < fixed_high) {
            return Slab{};
        }
        return std::nullopt;
    }
    const f32 a = (fixed_low - high) / motion;
    const f32 b = (fixed_high - low) / motion;
    return motion > 0.0f ? Slab{.enter = a, .exit = b} : Slab{.enter = b, .exit = a};
}

} // namespace

std::optional<SweepHit> sweep(const Box& moving, Vec3 motion, const Box& fixed) noexcept {
    std::array<Slab, 3> slabs{};
    for (usize axis = 0; axis < 3; ++axis) {
        const auto s =
            slab(component(moving.min, axis), component(moving.max, axis), component(motion, axis),
                 component(fixed.min, axis), component(fixed.max, axis));
        if (!s) {
            return std::nullopt;
        }
        slabs.at(axis) = *s;
    }

    usize latest = 0;
    for (usize axis = 1; axis < 3; ++axis) {
        if (slabs.at(axis).enter > slabs.at(latest).enter) {
            latest = axis;
        }
    }
    const f32 enter = slabs.at(latest).enter;
    const f32 exit  = std::min({slabs[0].exit, slabs[1].exit, slabs[2].exit});
    if (!(enter < exit) || !(enter < 1.0f) || !(exit > 0.0f)) {
        return std::nullopt;
    }

    SweepHit hit;
    hit.entry = {slabs[0].enter, slabs[1].enter, slabs[2].enter};
    if (enter >= 0.0f) {
        hit.time   = enter;
        hit.normal = along_axis(latest, component(motion, latest) > 0.0f ? -1.0f : 1.0f);
        return hit;
    }

    // Overlapping from the start: out by the shortest way.
    hit.started_inside = true;
    f32 least          = kInfinity;
    for (usize axis = 0; axis < 3; ++axis) {
        const f32 towards_min = component(moving.max, axis) - component(fixed.min, axis);
        const f32 towards_max = component(fixed.max, axis) - component(moving.min, axis);
        if (towards_min < least) {
            least      = towards_min;
            hit.normal = along_axis(axis, -1.0f);
        }
        if (towards_max < least) {
            least      = towards_max;
            hit.normal = along_axis(axis, 1.0f);
        }
    }
    return hit;
}

} // namespace g2t
