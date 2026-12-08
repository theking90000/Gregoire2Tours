#include <g2t/core/assert.hpp>
#include <g2t/core/math/box.hpp>
#include <g2t/sim/simulation.hpp>

#include <array>

namespace g2t::sim {

bool Overhead::over(Vec3d at, f32 ahead) const noexcept {
    const Box& plane = collision_->plane_box;
    // The column over the plane, relative to its centre: its width, from
    // its belly up, from its rear to `ahead` past its nose.
    const f32 belly = plane.min.y;
    const f32 back  = plane.max.y;
    const f32 rear  = plane.min.z;
    const f32 front = plane.max.z + ahead;

    std::array<Obstacle, kMaxNearObstacles> near{};
    const usize                             count = environment_->obstacles->gather(
        at.z + static_cast<f64>(rear), at.z + static_cast<f64>(front), time_, near);
    for (const Obstacle& obstacle : std::span<const Obstacle>(near).first(count)) {
        G2T_ASSERT(environment_->shapes != nullptr, "obstacles need their shape table");
        const Vec3 position = relative_to(obstacle.position_at(time_), at);
        for (const Box& shape : environment_->shapes->boxes(obstacle.shape)) {
            const Box box =
                translated(quarter_turned(shape, static_cast<u32>(obstacle.turn)), position);
            const bool column = box.max.x > plane.min.x && box.min.x < plane.max.x &&
                                box.max.z > rear && box.min.z < front;
            if (column && box.min.y > belly && box.max.y > back) {
                return true;
            }
        }
    }
    return false;
}

} // namespace g2t::sim
