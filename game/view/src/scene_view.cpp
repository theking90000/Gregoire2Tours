#include <g2t/assets/asset_id.hpp>
#include <g2t/core/math.hpp>
#include <g2t/sim/demo_scenery.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/scene_view.hpp>

#include <array>
#include <cmath>

namespace g2t::view {

namespace {

using assets::asset_id;

constexpr assets::AssetId kPlane = asset_id("plane.airliner");

[[nodiscard]] constexpr assets::AssetId model_of(sim::DemoKind kind) noexcept {
    switch (kind) {
    case sim::DemoKind::BuildingLow: return asset_id("building.low");
    case sim::DemoKind::BuildingMid: return asset_id("building.mid");
    case sim::DemoKind::BuildingTall: return asset_id("building.tall");
    case sim::DemoKind::Crane: return asset_id("obstacle.crane");
    case sim::DemoKind::Antenna: return asset_id("obstacle.antenna");
    case sim::DemoKind::Balloon: return asset_id("obstacle.balloon");
    case sim::DemoKind::Tree: return asset_id("scenery.tree");
    case sim::DemoKind::WaterTower: return asset_id("scenery.water-tower");
    case sim::DemoKind::Sign: return asset_id("scenery.sign");
    }
    return {};
}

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

} // namespace

SceneView::SceneView(const gfx::Device& device, const sim::Lanes& lanes)
    : clip_depth_(device.clip_depth()), meshes_(kMaxMeshes), uploader_(meshes_), models_(uploader_),
      list_(kMaxInstances, kMaxMeshes), renderer_(device, kMaxInstances), frame_(demo_frame()) {
    const gfx::MeshId ground = make_ground(meshes_, lanes);
    ground_ = {.mesh = ground, .bounds = meshes_.info(ground).sphere, .is_silhouette = false};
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
    const f32     dt =
        last_play_time_ ? static_cast<f32>(std::fmax(play_time - *last_play_time_, 0.0)) : 0.0f;
    last_play_time_ = play_time;

    attitude_.update(velocity, flight.edge_bumps, flight.last_bump, dt);
    const f32       floor_y    = blend(previous.flight.floor_y, flight.floor_y);
    const CameraRig rig        = camera_.update(plane, floor_y, speed_factor, dt, context.aspect,
                                                context.safe, frame_.fog.end, lanes);
    frame_.camera              = rig.camera;
    const Mat4 view_projection = rig.camera.view_projection(clip_depth_);
    list_.begin(Frustum::from(view_projection, clip_depth_));

    if (const ModelRef model = models_.find(kPlane); model.mesh != gfx::kNoMesh) {
        // The model's origin is at its base: place it so that the plane
        // turns around its centre, where the simulation puts it.
        const Quat rotation = attitude_.rotation();
        add(model, plane + (rotation * Vec3{0.0f, -model.bounds.center.y, 0.0f}), rotation,
            rig.eye);
    }

    add(ground_, {0.0, 0.0, rig.eye.z}, {}, rig.eye);

    sim::for_each_demo_object(
        plane.z - 150.0, plane.z + frame_.fog.end,
        [&](const sim::DemoObject& object) {
            const assets::AssetId id       = model_of(object.kind);
            const usize           variants = models_.variant_count(id);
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
