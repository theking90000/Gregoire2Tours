#pragma once

#include <g2t/core/types.hpp>

namespace g2t::sim {

// What the plane rides on (C05, decision 29): the height of the surface
// under each lane, along z, that the world provides (C07, C08: ramps,
// roofs). 0 is the street; a ramp rises continuously, a roof ends with a
// drop. The plane rides Lanes::ground_height above it.
//
// Must be deterministic: the same lane and z always give the same height.
//
//     class Roofs final : public sim::Ground {
//         f32 surface(i32 lane, f64 z) const noexcept override { ... }
//     };
class Ground {
public:
    // Height above the street of the surface under lane `lane` (0 left,
    // 1 middle, 2 right) at `z`, in metres.
    [[nodiscard]] virtual f32 surface(i32 lane, f64 z) const noexcept = 0;

    // How high the sides of lane `lane` are at `z` (C07 T7b): the surface
    // itself, or more when it is to be climbed from its front only (a
    // ramp's sides are walls up to its roof). A plane coming from the side
    // off a lower surface runs into them; from a surface as high (a ramp
    // beside a ramp) or higher (a roof), it does not.
    [[nodiscard]] virtual f32 flank(i32 lane, f64 z) const noexcept { return surface(lane, z); }

    // A rise the plane can ride over from the front even when its nose
    // reaches it before the centre lifts. Its sides still use flank().
    [[nodiscard]] virtual bool climbable(i32 /*lane*/, f64 /*z*/) const noexcept { return false; }

protected:
    Ground()                         = default;
    Ground(const Ground&)            = default;
    Ground(Ground&&)                 = default;
    Ground& operator=(const Ground&) = default;
    Ground& operator=(Ground&&)      = default;
    ~Ground()                        = default; // never owned through a Ground
};

// The street everywhere: no ramps, no roofs.
class FlatGround final : public Ground {
public:
    [[nodiscard]] f32 surface(i32 /*lane*/, f64 /*z*/) const noexcept override { return 0.0f; }
};

inline constexpr FlatGround kFlatGround{};

} // namespace g2t::sim
