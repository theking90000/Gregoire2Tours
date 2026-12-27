#pragma once

#include <g2t/core/math/quat.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/runner_camera.hpp>

#include <optional>

namespace g2t::view {

class CrossingPath;

// Apply the banked turn to this frame's race camera and craft centre.
// The lane and the collision body stay in the simulation. A manual move
// releases both offsets and keeps them off until the next crossing.
class CrossingFlight {
public:
    [[nodiscard]] Quat apply(const CrossingPath& path, const sim::Flight& flight, Seconds time,
                             Vec3d& pilot, CameraRig& rig) noexcept;

private:
    std::optional<u64>     rank_;
    std::optional<Seconds> released_;
    bool                   high_ = false;
};

} // namespace g2t::view
