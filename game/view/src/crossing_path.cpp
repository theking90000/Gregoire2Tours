#include <g2t/anim/curve.hpp>
#include <g2t/view/crossing_path.hpp>
#include <g2t/world/world.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {

namespace {

struct Approach {
    anim::Curve azimuth; // degrees from the outgoing runway
    anim::Curve height;  // metres above the riding height
};

// Distance keys, not a clock. A short climb around the cape and a long
// flare over the inlet. An oblique climb between roofs. A weave through
// the docks before the fields. Each arrival has its own vertical profile.
using anim::Curve;
constexpr Approach kCove{
    Curve::smooth({{0, 0}, {.16f, 24}, {.35f, 82}, {.52f, 73}, {.82f, 20}, {1, 31}}),
    Curve::smooth({{0, 0}, {.16f, 53}, {.32f, 119}, {.51f, 82}, {.78f, 9}, {1, 0}})};
constexpr Approach kRooftops{
    Curve::smooth({{0, 0}, {.19f, 28}, {.43f, 36}, {.64f, 83}, {.86f, 60}, {1, 48}}),
    Curve::smooth({{0, 0}, {.22f, 42}, {.47f, 128}, {.61f, 144}, {.82f, 54}, {1, 0}})};
constexpr Approach kFields{
    Curve::smooth({{0, 0}, {.19f, -29}, {.35f, -19}, {.66f, 68}, {.84f, 62}, {1, 42}}),
    Curve::smooth({{0, 0}, {.21f, 41}, {.39f, 25}, {.64f, 98}, {.84f, 39}, {1, 0}})};
constexpr Approach kHarbour{Curve::smooth({{0, 0}, {.27f, 59}, {.55f, 76}, {.77f, 36}, {1, 24}}),
                            Curve::smooth({{0, 0}, {.26f, 104}, {.54f, 90}, {.80f, 20}, {1, 0}})};
constexpr Approach kGorge{Curve::smooth({{0, 0}, {.25f, 22}, {.48f, 78}, {.75f, 41}, {1, 53}}),
                          Curve::smooth({{0, 0}, {.27f, 50}, {.58f, 141}, {.83f, 67}, {1, 0}})};
constexpr Approach kBelfry{Curve::smooth({{0, 0}, {.23f, 55}, {.42f, 68}, {.71f, 26}, {1, 37}}),
                           Curve::smooth({{0, 0}, {.29f, 106}, {.50f, 119}, {.77f, 78}, {1, 0}})};
constexpr Approach kTowers{Curve::smooth({{0, 0}, {.16f, -14}, {.52f, 49}, {.79f, 79}, {1, 63}}),
                           Curve::smooth({{0, 0}, {.15f, 28}, {.46f, 160}, {.70f, 135}, {1, 0}})};

[[nodiscard]] const Approach& approach(std::string_view to) noexcept {
    if (to == "cote") {
        return kCove;
    }
    if (to == "bruxelles") {
        return kRooftops;
    }
    if (to == "campagne") {
        return kFields;
    }
    if (to == "port") {
        return kHarbour;
    }
    if (to == "canyon") {
        return kGorge;
    }
    if (to == "mons") {
        return kBelfry;
    }
    return kTowers;
}

// Bias the first turn and climb according to the terrain being left.
struct Exit {
    f32 angle;
    f32 rise;
};
[[nodiscard]] Exit exit_from(std::string_view from) noexcept {
    if (from == "canyon") {
        return {7, 21};
    }
    if (from == "port") {
        return {-5, 6};
    }
    if (from == "cote") {
        return {12, -12};
    }
    if (from == "campagne") {
        return {4, -7};
    }
    if (from == "mons") {
        return {-8, 12};
    }
    if (from == "bruxelles") {
        return {10, 15};
    }
    return {-10, 23};
}

[[nodiscard]] Vec3d rotate_y(Vec3d v, f64 angle) noexcept {
    if (angle == 0) {
        return v;
    }
    const f64 c = std::cos(angle);
    const f64 s = std::sin(angle);
    return {c * v.x + s * v.z, v.y, c * v.z - s * v.x};
}
} // namespace

Vec3d CourseFrame::place(Vec3d point) const noexcept {
    point.z -= station;
    return origin + rotate_y(point, yaw);
}

void CrossingPath::trace(std::string_view from, std::string_view to) noexcept {
    const auto& route = approach(to);
    const Exit  exit  = exit_from(from);
    const f32   step  = static_cast<f32>(end_ - begin_) / kSteps;
    points_.front()   = {};
    for (usize i = 1; i <= kSteps; ++i) {
        const f32     t       = static_cast<f32>(i) / kSteps;
        const f32     takeoff = smoothstep(0, .27f, t) * (1 - smoothstep(.27f, .64f, t));
        const f32     yaw     = sign_ * radians(route.azimuth(t) + exit.angle * takeoff);
        const f32     y       = std::max(0.0f, route.height(t) + exit.rise * takeoff);
        const Sample& last    = points_.at(i - 1);
        const f32     bearing = (last.yaw + yaw) * 0.5f;
        points_.at(i) = {last.x + step * std::sin(bearing), last.z + step * std::cos(bearing), yaw,
                         y};
    }
}

CrossingPath::Sample CrossingPath::interpolate(f64 station) const noexcept {
    const f64   index = std::clamp((station - begin_) / (end_ - begin_), 0.0, 1.0) * kSteps;
    const usize i     = std::min(static_cast<usize>(index), kSteps - 1);
    const f32   f     = static_cast<f32>(index - static_cast<f64>(i));
    const auto& a     = points_.at(i);
    const auto& b     = points_.at(i + 1);
    return {lerp(a.x, b.x, f), lerp(a.z, b.z, f), lerp(a.yaw, b.yaw, f),
            lerp(a.height, b.height, f)};
}

CourseFrame CrossingPath::sample(f64 station) const noexcept {
    const Sample p = interpolate(station);
    CourseFrame  frame{{p.x, 0, p.z}, std::clamp(station, begin_, end_), p.yaw};
    frame.origin  = frame.place({0, 0, station});
    frame.station = station;
    return frame;
}

CourseFrame CrossingPath::local(CourseFrame frame) const noexcept {
    frame.origin = rotate_y(frame.origin - aircraft_.origin, -aircraft_.yaw);
    frame.origin.z += aircraft_.station;
    frame.yaw -= aircraft_.yaw;
    return frame;
}

void CrossingPath::follow(const world::World& world, f64 distance, f64 horizon) noexcept {
    const world::Block* crossing = nullptr;
    world.for_each_block([&](const world::Block& b) {
        if (crossing == nullptr && b.transition() && b.end > distance &&
            b.start < distance + horizon) {
            crossing = &b;
        }
    });
    if (crossing == nullptr) {
        block_            = nullptr;
        aircraft_.station = distance;
        return;
    }
    const auto& scenes = world.settings().biomes;
    follow(crossing, scenes.at(crossing->biome).segments, scenes.at(crossing->next_biome).segments,
           distance);
}

void CrossingPath::follow(const world::Block* block, std::string_view from, std::string_view to,
                          f64 distance) noexcept {
    aircraft_.station = distance;
    if (block == nullptr || !block->transition() || block->end <= block->start ||
        block->obstacle_count != 0 || block->coin_count != 0 || block->power_up_count != 0) {
        block_ = nullptr;
        return;
    }
    // A slot can be reused by the world stream. Key the trace on its
    // endpoints and biomes, never on the address of the block.
    const f64 length = block->end - block->start;
    const f64 begin  = block->start + .065 * length;
    const f64 end    = block->start + .84 * length;
    if (block_ == nullptr || begin_ != begin || end_ != end || from_ != block->biome ||
        to_ != block->next_biome) {
        begin_ = begin;
        end_   = end;
        from_  = block->biome;
        to_    = block->next_biome;
        sign_  = from_ > to_ ? 1.f : -1.f;
        trace(from, to);
    }
    block_     = block;
    aircraft_  = sample(distance);
    departure_ = local(sample(begin_));
    arrival_   = local(sample(end_));
}

CourseFrame CrossingPath::at(f64 station) const noexcept {
    if (block_ == nullptr) {
        return {};
    }
    if (station <= begin_) {
        return departure_;
    }
    if (station >= end_) {
        return arrival_;
    }
    return local(sample(station));
}

CrossingPose CrossingPath::pose() const noexcept {
    if (block_ == nullptr || distance() <= begin_ || distance() >= end_) {
        return {};
    }
    const f64  span      = end_ - begin_;
    const auto sample_at = [&](f64 t) { return interpolate(distance() + t * span); };
    const auto centre    = sample_at(0);
    const f32  slope =
        (sample_at(.032).height - sample_at(-.032).height) / static_cast<f32>(.064 * span);
    const f32 curve = sample_at(.105).yaw - sample_at(-.035).yaw;
    // Dampen the chase heading across the next reversal without moving
    // either runway. Average in the departure frame, then look back
    // along the aircraft tangent.
    const f32 look =
        (sample_at(-.24).yaw + sample_at(-.16).yaw * 2 + sample_at(-.08).yaw * 3 + centre.yaw * 4 +
         sample_at(.08).yaw * 3 + sample_at(.16).yaw * 2 + sample_at(.24).yaw) /
        16;
    const f32 lag  = (sample_at(-.16).yaw - sample_at(.16).yaw) * .17f;
    const f32 t    = static_cast<f32>((distance() - begin_) / span);
    const f32 ease = smoothstep(0, .12f, t) * (1 - smoothstep(.84f, 1, t));
    return {centre.height, std::atan(slope) * ease, std::atan(1.7f * curve) * ease,
            clamp(look - centre.yaw + lag, -.48f, .48f) * ease, centre.height / 135.0f};
}

} // namespace g2t::view
