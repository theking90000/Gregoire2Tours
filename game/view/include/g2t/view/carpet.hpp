#pragma once

#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

namespace g2t::view {

struct CarpetFrame {
    Seconds left     = 0.0;
    Seconds duration = 0.0;
    Seconds broke    = -1.0; // play time of the rescue
};

// The craft takes the turn first. The carpet can swivel under it about
// the normal to its landing gear, keeping both wheels planted in a bank.
struct CarpetRide {
    Quat craft;
    Quat cloth;
    f32  lift     = 0.0f;
    f32  size     = 0.0f;
    f32  unfurled = 0.0f;
    f32  bend     = 0.0f;
};

class CarpetMotion {
public:
    [[nodiscard]] CarpetRide update(const CarpetFrame& frame, Quat attitude, Vec2 velocity,
                                    f32 boost, f32 dt) noexcept;

private:
    f32 lean_  = 0.0f;
    f32 turn_  = 0.0f;
    f32 climb_ = 0.0f;
};

} // namespace g2t::view
