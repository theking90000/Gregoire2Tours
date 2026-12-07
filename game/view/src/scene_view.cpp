#include <g2t/anim/ease.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math.hpp>
#include <g2t/sim/demo_scenery.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/scene_view.hpp>

#include <array>
#include <cmath>
#include <utility>

namespace g2t::view {

namespace {

// The light and the sky of the demo, after the gallery (tools/gallery):
// ambient 0.45 and a white sun of 0.6 from the front left, above; the
// gallery's pale sky at the horizon. To be tuned at the pause (C01).
gfx::FrameParams demo_frame() {
    gfx::FrameParams frame;
    frame.lighting = {
        .sun_direction  = normalize(Vec3{0.55f, 1.0f, 0.4f}),
        .sun            = {0.62f, 0.60f, 0.56f},
        .sky_ambient    = {0.50f, 0.52f, 0.56f},
        .ground_ambient = {0.40f, 0.38f, 0.35f},
        .exposure       = 1.0f,
    };
    frame.sky = {
        .horizon  = gfx::srgb(0xDDE8F0),
        .zenith   = gfx::srgb(0x8DB4DE),
        .gradient = 0.6f,
    };
    frame.fog = {.start = 450.0f, .end = 1400.0f};
    return frame;
}

// 8-bit linear, like the models' vertex colours.
[[nodiscard]] std::array<u8, 4> vertex_color(u32 hex) noexcept {
    const gfx::Color c = gfx::srgb(hex);
    const auto       q = [](f32 v) { return static_cast<u8>(std::lround(saturate(v) * 255.0f)); };
    return {q(c.r), q(c.g), q(c.b), 255};
}

// The ground under the camera: grass on both sides, a paler strip under the
// grid (as in the gallery's lane view), one flat mesh without overlaps.
// Follows the camera along z; x stays on the world's axis.
constexpr f32 kGroundHalfWidth = 3000.0f;
constexpr f32 kGroundBehind    = 600.0f;
constexpr f32 kGroundAhead     = 2600.0f;

gfx::MeshId make_ground(gfx::MeshStore& store, const sim::Lanes& lanes) {
    const f32               strip    = (1.5f * lanes.lane_spacing) + 15.0f;
    const f32               edges[]  = {-kGroundHalfWidth, -strip, strip, kGroundHalfWidth};
    const std::array<u8, 4> colors[] = {
        vertex_color(0xA3D18F),
        vertex_color(0xDCD5C6),
        vertex_color(0xA3D18F),
    };
    std::array<gfx::Vertex, 12> vertices{};
    std::array<u32, 18>         indices{};
    for (u32 band = 0; band < 3; ++band) {
        const f32 x0 = edges[band];
        const f32 x1 = edges[band + 1];
        const u32 v  = band * 4;
        // Counter-clockwise seen from above.
        const Vec3 corners[] = {
            {x0, 0.0f, -kGroundBehind},
            {x0, 0.0f, kGroundAhead},
            {x1, 0.0f, kGroundAhead},
            {x1, 0.0f, -kGroundBehind},
        };
        for (u32 i = 0; i < 4; ++i) {
            vertices[v + i] = {.position = corners[i], .normal = kUp, .color = colors[band]};
        }
        const u32 quad[] = {v, v + 1, v + 2, v, v + 2, v + 3};
        for (u32 i = 0; i < 6; ++i) {
            indices[(band * 6) + i] = quad[i];
        }
    }
    return store.add({
        .vertices = vertices,
        .indices  = indices,
        .bounds =
            {
                .min = {-kGroundHalfWidth, 0.0f, -kGroundBehind},
                .max = {kGroundHalfWidth, 0.0f, kGroundAhead},
            },
        .label = "ground",
    });
}

// The test ramp (C05, decision 29, provisional until C07/C08): a slope from
// the street up to a flat roof, as wide as a lane less a gap, with its
// sides and the roof's end wall; flat faces. Its origin is the foot of the
// slope, on the lane's axis; its top follows sim::DemoRamp::surface.
gfx::MeshId make_ramp(gfx::MeshStore& store, const sim::Lanes& lanes) {
    const f32  half  = 0.5f * (lanes.lane_spacing - 8.0f);
    const auto slope = static_cast<f32>(sim::kDemoRampLength);
    const auto end   = static_cast<f32>(sim::kDemoRampLength + sim::kDemoRoofLength);
    const f32  top   = sim::kDemoRoofHeight;

    const std::array<u8, 4>     deck = vertex_color(0x8FA3B8);
    const std::array<u8, 4>     wall = vertex_color(0x6E7F91);
    std::array<gfx::Vertex, 20> vertices{};
    std::array<u32, 30>         indices{};
    u32                         quads = 0;
    // A flat quad facing `outward`, its corners put counter-clockwise seen
    // from there.
    const auto quad = [&](std::array<Vec3, 4> corners, Vec3 outward, std::array<u8, 4> color) {
        if (dot(cross(corners[1] - corners[0], corners[2] - corners[0]), outward) < 0.0f) {
            std::swap(corners[1], corners[3]);
        }
        const Vec3 normal = normalize(cross(corners[1] - corners[0], corners[2] - corners[0]));
        const u32  v      = quads * 4;
        for (u32 i = 0; i < 4; ++i) {
            vertices[v + i] = {.position = corners[i], .normal = normal, .color = color};
        }
        const u32 order[] = {v, v + 1, v + 2, v, v + 2, v + 3};
        for (u32 i = 0; i < 6; ++i) {
            indices[(quads * 6) + i] = order[i];
        }
        ++quads;
    };
    const Vec3 slope_up{0.0f, slope, -top}; // perpendicular to the slope, up and back
    quad({{{half, 0.0f, 0.0f}, {half, top, slope}, {-half, top, slope}, {-half, 0.0f, 0.0f}}},
         slope_up, deck);
    quad({{{half, top, slope}, {half, top, end}, {-half, top, end}, {-half, top, slope}}}, kUp,
         deck); // the roof
    quad({{{half, 0.0f, end}, {-half, 0.0f, end}, {-half, top, end}, {half, top, end}}},
         {0.0f, 0.0f, 1.0f}, wall); // the end wall
    quad({{{half, 0.0f, 0.0f}, {half, 0.0f, end}, {half, top, end}, {half, top, slope}}}, kRight,
         wall); // the left side
    quad({{{-half, 0.0f, 0.0f}, {-half, 0.0f, end}, {-half, top, end}, {-half, top, slope}}},
         -kRight, wall); // the right side
    return store.add({
        .vertices = vertices,
        .indices  = indices,
        .bounds   = {.min = {-half, 0.0f, 0.0f}, .max = {half, top, end}},
        .label    = "test ramp",
    });
}

} // namespace

SceneView::SceneView(const gfx::Device& device, const sim::Lanes& lanes)
    : clip_depth_(device.clip_depth()), meshes_(kMaxMeshes), uploader_(meshes_), models_(uploader_),
      list_(kMaxInstances, kMaxMeshes), renderer_(device, kMaxInstances), frame_(demo_frame()) {
    const gfx::MeshId ground = make_ground(meshes_, lanes);
    ground_ = {.mesh = ground, .bounds = meshes_.info(ground).sphere, .is_silhouette = false};
    const gfx::MeshId ramp = make_ramp(meshes_, lanes);
    ramp_ = {.mesh = ramp, .bounds = meshes_.info(ramp).sphere, .is_silhouette = false};
}

void SceneView::update(const assets::Library& library) {
    models_.update(library);
}

void SceneView::add(ModelRef model, Vec3d position, Quat rotation, Vec3d eye) noexcept {
    list_.add(model.mesh, model.bounds,
              {.position = relative_to(position, eye), .rotation = rotation});
}

void SceneView::render(const sim::Simulation& simulation, anim::StateBlend blend,
                       const FrameContext& context) noexcept {
    const sim::State& previous = simulation.previous();
    const sim::State& current  = simulation.current();

    // Where the simulation says the plane is (C05, decision 1).
    const sim::Flight& flight = current.flight;
    const Vec3d        plane{
        blend(previous.flight.x, flight.x),
        blend(previous.flight.y, flight.y),
        blend(previous.flight.distance, flight.distance),
    };
    const Vec2        velocity     = blend(previous.flight.velocity, flight.velocity);
    const f32         speed_factor = blend(previous.flight.speed_factor(simulation.settings()),
                                           flight.speed_factor(simulation.settings()));
    const sim::Lanes& lanes        = simulation.settings().lanes;

    // The animations follow the time played: they freeze during a pause.
    const Seconds play_time = blend(previous.play_time, current.play_time);
    if (last_play_time_ && play_time < *last_play_time_) {
        // A new game: its plane starts afresh.
        attitude_ = PlaneAttitude{attitude_.settings()};
        camera_   = RunnerCamera{camera_.settings()};
        edge_bumps_.reset();
        side_bumps_.reset();
        last_play_time_.reset();
    }
    const f32 dt =
        last_play_time_ ? static_cast<f32>(std::fmax(play_time - *last_play_time_, 0.0)) : 0.0f;
    last_play_time_ = play_time;

    attitude_.update(velocity, flight.edge_bumps, flight.last_bump, dt);
    if (edge_bumps_ && *edge_bumps_ != flight.edge_bumps) {
        camera_.shake(flight.last_bump == sim::Command::Left ? 1.0f : -1.0f);
    }
    edge_bumps_ = flight.edge_bumps;
    if (side_bumps_ && *side_bumps_ != flight.side_bumps) {
        // Thrown away from what it hit: jolted towards it.
        attitude_.jolt(-flight.last_side_bump);
        camera_.shake(-flight.last_side_bump);
    }
    side_bumps_ = flight.side_bumps;

    // The camera does not follow the impact with the wall: the plane is
    // seen leaving its lane.
    const f32       impact  = blend(previous.flight.impact.value(), flight.impact.value());
    const f32       floor_y = blend(previous.flight.floor_y, flight.floor_y);
    const Vec3d     followed{plane.x - impact, plane.y, plane.z};
    const CameraRig rig        = camera_.update(followed, floor_y, speed_factor, dt, context.aspect,
                                                context.safe, frame_.fog.end, lanes);
    frame_.camera              = rig.camera;
    const Mat4 view_projection = rig.camera.view_projection(clip_depth_);
    list_.begin(Frustum::from(view_projection, clip_depth_));

    if (const ModelRef model = models_.find(kPlaneModel); model.mesh != gfx::kNoMesh) {
        Quat  rotation = attitude_.rotation();
        Vec3d centre   = plane;
        if (context.crash) {
            // The dive: nose down, a roll, down towards the floor.
            const f32 t = anim::ease(anim::Ease::QuadOut, clamp(*context.crash, 0.0f, 1.0f));
            const f32 sink =
                clamp(static_cast<f32>(plane.y) - floor_y - 2.0f, 0.0f, crash_settings_.max_sink);
            rotation = rotation *
                       flight_rotation(crash_settings_.bank * t, crash_settings_.pitch * t, 0.0f);
            centre.y -= static_cast<f64>(sink * t);
        }
        // The model's origin is at its base: place it so that the plane
        // turns around its centre, where the simulation puts it.
        add(model, centre + (rotation * Vec3{0.0f, -model.bounds.center.y, 0.0f}), rotation,
            rig.eye);
    }

    add(ground_, {0.0, 0.0, rig.eye.z}, {}, rig.eye);
    sim::for_each_demo_ramp(
        plane.z - 150.0, plane.z + frame_.fog.end, [&](const sim::DemoRamp& ramp) {
            add(ramp_, {sim::lane_x(ramp.lane, lanes), 0.0, ramp.start}, {}, rig.eye);
        });

    sim::for_each_demo_object(
        plane.z - 150.0, plane.z + frame_.fog.end,
        [&](const sim::DemoObject& object) {
            const AssetId id       = sim::demo_model(object.kind);
            const usize   variants = models_.variant_count(id);
            if (variants == 0) {
                return;
            }
            add(models_.find(id, object.variant % variants), object.position,
                Quat::from_axis_angle(kUp, object.yaw), rig.eye);
        },
        lanes);

    list_.finish();
    renderer_.draw(frame_, list_, meshes_);
    stats_.record(list_.stats(), renderer_.counters(), context.frame_time, context.now);
}

} // namespace g2t::view
