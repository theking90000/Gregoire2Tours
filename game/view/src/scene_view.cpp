#include <g2t/anim/ease.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math.hpp>
#include <g2t/view/scene_view.hpp>

#include <cmath>
#include <numbers>

namespace g2t::view {

namespace {

// A light of the ambiance file: its sRGB hue, decoded, times its intensity.
[[nodiscard]] gfx::Color light_color(world::AmbianceLight light) noexcept {
    const gfx::Color hue = gfx::srgb(light.color);
    return {hue.r * light.intensity, hue.g * light.intensity, hue.b * light.intensity, 1.0f};
}

// What is drawn behind the plane (the camera is behind it).
constexpr f64 kBehind = 150.0;

[[nodiscard]] Quat quarter_rotation(sim::QuarterTurn turn) noexcept {
    return Quat::from_axis_angle(kUp, static_cast<f32>(turn) * (0.5f * std::numbers::pi_v<f32>));
}

} // namespace

SceneView::SceneView(const gfx::Device& device)
    : clip_depth_(device.clip_depth()), meshes_(kMaxMeshes), uploader_(meshes_), models_(uploader_),
      list_(kMaxInstances, kMaxMeshes), renderer_(device, kMaxInstances) {
}

void SceneView::set_ambiance(const world::Ambiance& ambiance) noexcept {
    ambiance_       = ambiance;
    frame_.lighting = {
        .sun_direction  = ambiance.sun_direction,
        .sun            = light_color(ambiance.sun),
        .sky_ambient    = light_color(ambiance.sky_ambient),
        .ground_ambient = light_color(ambiance.ground_ambient),
        .exposure       = ambiance.exposure,
    };
    frame_.sky = {
        .horizon     = gfx::srgb(ambiance.horizon),
        .zenith      = gfx::srgb(ambiance.zenith),
        .gradient    = ambiance.gradient,
        .sun_disc    = light_color(ambiance.sun_disc),
        .sun_radius  = radians(ambiance.sun_size),
        .halo        = light_color(ambiance.halo),
        .halo_spread = radians(ambiance.halo_spread),
    };
    // The height fog: per frame, it follows the eye.
    frame_.fog = {.start = ambiance.fog_start, .end = ambiance.fog_end, .height = {}};
}

void SceneView::update(const assets::Library& library) {
    models_.update(library);
}

void SceneView::add(ModelRef model, Vec3d position, Quat rotation, Vec3d eye,
                    f32 stretch) noexcept {
    list_.add(model.mesh, model.bounds,
              {.position = relative_to(position, eye), .rotation = rotation, .stretch = stretch});
}

void SceneView::add_world(const world::World& world, f64 plane_z, Vec3d eye) noexcept {
    const f64 from = plane_z - kBehind;
    const f64 to   = plane_z + static_cast<f64>(frame_.fog.end);

    // The world's pieces: what the simulation collides with and rides on.
    world.for_each_piece(from, to, [&](const world::Piece& piece) {
        add(models_.find(piece.model, piece.variant), piece.position, quarter_rotation(piece.turn),
            eye, piece.stretch);
    });

    // The decor (decision 9): never collides, the same for a seed.
    decor_.decor_variants   = static_cast<u32>(models_.variant_count(world::models::kDecor));
    decor_.skyline_variants = static_cast<u32>(models_.variant_count(world::models::kSkyline));
    world::for_each_decor_tower(world, from, to, decor_, [&](const world::DecorTower& tower) {
        add(models_.find(tower.model, tower.variant), tower.position, quarter_rotation(tower.turn),
            eye);
    });
}

void SceneView::render(const sim::Simulation& simulation, anim::StateBlend blend,
                       const world::World& world, const FrameContext& context) noexcept {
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
    const f32   impact  = blend(previous.flight.impact.value(), flight.impact.value());
    const f32   floor_y = blend(previous.flight.floor_y, flight.floor_y);
    const Vec3d followed{plane.x - impact, plane.y, plane.z};
    rig_ = camera_.update(followed, floor_y, speed_factor, dt, context.aspect, context.safe,
                          frame_.fog.end, lanes);
    const CameraRig& rig       = rig_;
    frame_.camera              = rig.camera;
    const Mat4 view_projection = rig.camera.view_projection(clip_depth_);
    list_.begin(Frustum::from(view_projection, clip_depth_));

    // The height fog, relative to the eye like everything the GPU sees;
    // opaque above the towers' cut, always under its top.
    const auto eye_y  = static_cast<f32>(rig.eye.y);
    const f32  top    = ambiance_.height_fog_top;
    const f32  bottom = std::fmin(ambiance_.height_fog_above_cut - world.heights().cut, top - 1.0f);
    frame_.fog.height = {
        .top    = top - eye_y,
        .bottom = bottom - eye_y,
        .amount = ambiance_.height_fog_amount,
        .color  = gfx::srgb(ambiance_.mist),
    };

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

    add_world(world, plane.z, rig.eye);

    list_.finish();
    renderer_.draw(frame_, list_, meshes_);
    stats_.record(list_.stats(), renderer_.counters(), context.frame_time, context.now);
}

} // namespace g2t::view
