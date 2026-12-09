#include <g2t/core/math/box.hpp>
#include <g2t/gfx/camera.hpp>
#include <g2t/view/debug_scene.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {

namespace {

// Obstacles drawn at once: all those within reach, a few hundred metres.
constexpr usize kMaxDrawnObstacles = 256;

// The segments' gates rise this much over the upper floor's riding height.
constexpr f32 kGateAbove = 10.0f;

// A mark across the grid every this many metres.
constexpr f64 kMetreMark = 100.0;

// The grid's outer edges, x (+x is on the left, seen from behind).
[[nodiscard]] f32 grid_edge(const sim::Lanes& lanes) noexcept {
    return sim::lane_x(0, lanes) + 0.5f * lanes.lane_spacing;
}

[[nodiscard]] bool on_screen(Vec2 position) noexcept {
    return position.x >= 0.0f && position.x <= 1.0f && position.y >= 0.0f && position.y <= 1.0f;
}

// Far away, the segments' labels pile up: a label this close (normalized
// screen) to an earlier, nearer one is left out.
constexpr Vec2 kLabelRoom{0.2f, 0.03f};

} // namespace

std::optional<DebugLayers> parse_debug_layers(std::string_view names) noexcept {
    DebugLayers layers;
    while (!names.empty()) {
        const usize            comma = names.find(',');
        const std::string_view name  = names.substr(0, comma);
        names = comma == std::string_view::npos ? std::string_view{} : names.substr(comma + 1);
        if (name == "collision") {
            layers.collision = true;
        } else if (name == "lanes") {
            layers.lanes = true;
        } else if (name == "segments") {
            layers.segments = true;
        } else {
            return std::nullopt;
        }
    }
    return layers;
}

void DebugScene::build(const DebugLayers& layers, const sim::Simulation& simulation,
                       anim::StateBlend blend, const world::World& world, const CameraRig& rig,
                       ClipDepth depth) noexcept {
    lines_.begin();
    label_count_ = 0;
    // The plane where the scene draws it (SceneView::render).
    const sim::Flight& previous = simulation.previous().flight;
    const sim::Flight& current  = simulation.current().flight;
    const Vec3d        plane{
        blend(previous.x, current.x),
        blend(previous.y, current.y),
        blend(previous.distance, current.distance),
    };
    const sim::Lanes& lanes = simulation.settings().lanes;
    if (layers.lanes) {
        this->lanes(world, lanes, plane.z, rig.eye);
    }
    if (layers.segments) {
        segments(world, lanes, plane.z, rig.eye, rig.camera.view_projection(depth));
    }
    if (layers.collision) {
        collision(simulation, blend, plane, rig.eye);
    }
}

void DebugScene::collision(const sim::Simulation& simulation, anim::StateBlend blend, Vec3d plane,
                           Vec3d eye) noexcept {
    lines_.box(translated(simulation.collision().plane_box, relative_to(plane, eye)),
               debug_colors::kPlane);

    // The obstacles as the simulation sees them (Environment), at the
    // blended time, like the plane.
    const sim::Environment& environment = simulation.environment();
    if (environment.obstacles == nullptr || environment.shapes == nullptr) {
        return;
    }
    const Seconds time = blend(simulation.previous().time, simulation.current().time);
    std::array<sim::Obstacle, kMaxDrawnObstacles> near{};
    const usize                                   count =
        environment.obstacles->gather(plane.z - kBehind, plane.z + kCollisionAhead, time, near);
    for (const sim::Obstacle& obstacle : std::span(near).first(count)) {
        const Vec3 at    = relative_to(obstacle.position_at(time), eye);
        const auto turns = static_cast<u32>(obstacle.turn);
        for (const Box& shape : environment.shapes->boxes(obstacle.shape)) {
            lines_.box(translated(quarter_turned(shape, turns), at), debug_colors::kObstacle);
        }
    }
}

void DebugScene::lanes(const world::World& world, const sim::Lanes& lanes, f64 plane_z,
                       Vec3d eye) noexcept {
    const f64 from = plane_z - kBehind;
    const f64 to   = plane_z + kLanesAhead;
    const f32 edge = grid_edge(lanes);

    // The lanes' edges on the floor.
    for (i32 i = 0; i <= sim::kLaneCount; ++i) {
        const auto x = static_cast<f64>(edge - static_cast<f32>(i) * lanes.lane_spacing);
        lines_.line(relative_to({x, 0.0, from}, eye), relative_to({x, 0.0, to}, eye),
                    debug_colors::kLaneEdge);
    }
    // A mark across them every 100 m, fixed in the world: it shows the speed.
    const auto first_mark = static_cast<i64>(std::ceil(from / kMetreMark));
    const auto last_mark  = static_cast<i64>(std::floor(to / kMetreMark));
    for (i64 mark = first_mark; mark <= last_mark; ++mark) {
        const f64 z = static_cast<f64>(mark) * kMetreMark;
        lines_.line(relative_to({static_cast<f64>(edge), 0.0, z}, eye),
                    relative_to({static_cast<f64>(-edge), 0.0, z}, eye), debug_colors::kMetres);
    }
    // The riding height over each lane's ground: where the plane flies
    // without jumping or ducking (roofs, ramps, steps). Sampled on a grid
    // fixed in the world, so that it does not shimmer.
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        const auto x      = static_cast<f64>(sim::lane_x(lane, lanes));
        const auto riding = [&](f64 z) {
            return relative_to(
                {x, static_cast<f64>(world.surface(lane, z) + lanes.ground_height), z}, eye);
        };
        const auto first = static_cast<i64>(std::floor(from / kRidingStep));
        const auto last  = static_cast<i64>(std::ceil(to / kRidingStep));
        Vec3       end   = riding(static_cast<f64>(first) * kRidingStep);
        for (i64 sample = first + 1; sample <= last; ++sample) {
            const Vec3 next = riding(static_cast<f64>(sample) * kRidingStep);
            lines_.line(end, next, debug_colors::kRiding);
            end = next;
        }
    }
}

void DebugScene::segments(const world::World& world, const sim::Lanes& lanes, f64 plane_z,
                          Vec3d eye, const Mat4& view_projection) noexcept {
    const f64  from    = plane_z - kBehind;
    const f64  to      = plane_z + kSegmentsAhead;
    const auto edge    = static_cast<f64>(grid_edge(lanes));
    const auto top     = static_cast<f64>(lanes.upper_height + kGateAbove);
    const auto crowded = [&](Vec2 position) {
        return std::ranges::any_of(labels(), [&](const ScreenText& other) {
            return std::fabs(other.position.x - position.x) < kLabelRoom.x &&
                   std::fabs(other.position.y - position.y) < kLabelRoom.y;
        });
    };
    const auto label = [&](f64 z, const TextLine& text, u32 rgb) {
        if (label_count_ == labels_.size()) {
            return;
        }
        const auto position = gfx::project(view_projection, relative_to({edge, top, z}, eye));
        if (position && on_screen(*position) && !crowded(*position)) {
            texts_.at(label_count_)  = text;
            labels_.at(label_count_) = {
                .position = *position,
                .text     = texts_.at(label_count_).view(),
                .rgb      = rgb,
            };
            ++label_count_;
        }
    };
    // A line across the floor where a block starts (its junction), and a
    // gate over the grid where its segment's rows start, with its name.
    world.for_each_block([&](const world::Block& block) {
        if (block.end < from || block.start > to) {
            return;
        }
        lines_.line(relative_to({edge, 0.0, block.start}, eye),
                    relative_to({-edge, 0.0, block.start}, eye), debug_colors::kJunctionStart);
        if (block.segment == world::kNoSegment) {
            label(block.start, text_line("{}", block.rank == 0 ? "lead-in" : "rest"),
                  debug_colors::kJunctionStart);
            return;
        }
        const f64 z =
            block.junction_rows < block.row_count ? block.z(block.junction_rows) : block.start;
        const Vec3 floor_left  = relative_to({edge, 0.0, z}, eye);
        const Vec3 floor_right = relative_to({-edge, 0.0, z}, eye);
        const Vec3 top_left    = relative_to({edge, top, z}, eye);
        const Vec3 top_right   = relative_to({-edge, top, z}, eye);
        lines_.line(floor_left, floor_right, debug_colors::kSegmentStart);
        lines_.line(floor_left, top_left, debug_colors::kSegmentStart);
        lines_.line(floor_right, top_right, debug_colors::kSegmentStart);
        lines_.line(top_left, top_right, debug_colors::kSegmentStart);
        const world::Segment& segment =
            world.library()[static_cast<world::SegmentIndex>(block.segment)];
        label(z, text_line("{} {} d{}", segment.family, segment.variant, segment.difficulty),
              debug_colors::kSegmentStart);
    });
}

} // namespace g2t::view
