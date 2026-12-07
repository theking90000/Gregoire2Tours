#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

#include <optional>

namespace g2t {

// The first moment a moving box touches a fixed one.
struct SweepHit {
    // Fraction of the motion, 0 to 1, when the boxes start to overlap.
    f32 time = 0.0f;
    // The face of `fixed` that was hit, pointing out of it towards the
    // moving box: one axis, ±1.
    Vec3 normal{};
    // When each axis started to overlap, in fractions of the motion (the
    // latest one is `time` and gives the normal); -infinity for an axis
    // that overlaps all along. What tells a corner (two axes entering at
    // almost the same time) from a clean hit on a face.
    Vec3 entry{};
    // Already overlapping at the start: `time` is 0 and `normal` the axis
    // of least penetration, the shortest way out.
    bool started_inside = false;
};

// Swept test of `moving` travelling by `motion` (in a straight line)
// against `fixed`: the whole path is tested, not only where it ends, so a
// thin box is never jumped over in one step. Boxes that only touch never
// hit. Exact up to rounding; never allocates.
//
//     if (const auto hit = sweep(plane_box, motion, obstacle_box)) {
//         if (hit->normal.z < 0.0f) { /* ran into its front */ }
//     }
[[nodiscard]] std::optional<SweepHit> sweep(const Box& moving, Vec3 motion,
                                            const Box& fixed) noexcept;

} // namespace g2t
