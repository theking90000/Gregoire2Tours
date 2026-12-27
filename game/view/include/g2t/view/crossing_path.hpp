#pragma once

#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/world/world.hpp>

#include <array>
#include <string_view>

namespace g2t::view {

struct CourseFrame {
    Vec3d               origin{};
    f64                 station = 0;
    f32                 yaw     = 0;
    [[nodiscard]] Vec3d place(Vec3d point) const noexcept;
    [[nodiscard]] Quat  turn() const noexcept { return Quat::from_axis_angle(kUp, yaw); }
};

struct CrossingPose {
    f32 lift  = 0;
    f32 pitch = 0;
    f32 bank  = 0;
    f32 orbit = 0;
    f32 climb = 0;
};

// One centreline shared by the chase camera, the two shores, the scenery
// and the three lanes. The current tangent is +z so the simulation, its
// controls and the runner spring can all stay in their ordinary frame.
class CrossingPath {
public:
    void follow(const world::World& world, f64 distance, f64 horizon) noexcept;
    void follow(const world::Block* block, std::string_view from, std::string_view to,
                f64 distance) noexcept;
    [[nodiscard]] CourseFrame at(f64 station) const noexcept;
    [[nodiscard]] Vec3d       place(Vec3d point) const noexcept { return at(point.z).place(point); }
    [[nodiscard]] CrossingPose        pose() const noexcept;
    [[nodiscard]] f64                 distance() const noexcept { return aircraft_.station; }
    [[nodiscard]] const world::Block* passage() const noexcept { return block_; }
    [[nodiscard]] const CourseFrame&  departure() const noexcept { return departure_; }
    [[nodiscard]] const CourseFrame&  arrival() const noexcept { return arrival_; }
    [[nodiscard]] f64                 side() const noexcept { return sign_; }

private:
    struct Sample {
        f32 x      = 0;
        f32 z      = 0;
        f32 yaw    = 0;
        f32 height = 0;
    };
    static constexpr usize         kSteps = 64;
    std::array<Sample, kSteps + 1> points_{};
    void                           trace(std::string_view from, std::string_view to) noexcept;
    [[nodiscard]] Sample           interpolate(f64 station) const noexcept;
    [[nodiscard]] CourseFrame      sample(f64 station) const noexcept;
    [[nodiscard]] CourseFrame      local(CourseFrame frame) const noexcept;

    const world::Block* block_ = nullptr;
    f32                 sign_  = 1;
    f64                 begin_ = 0;
    f64                 end_   = 0;
    usize               from_  = 0;
    usize               to_    = 0;
    CourseFrame         aircraft_;
    CourseFrame         departure_;
    CourseFrame         arrival_;
};
} // namespace g2t::view
