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

SceneView::SceneView(const gfx::Device& device, ShadowQuality shadows)
    : clip_depth_(device.clip_depth()), meshes_(kMaxMeshes), uploader_(meshes_), models_(uploader_),
      list_(kMaxInstances, kMaxMeshes), casters_(kMaxInstances, kMaxMeshes),
      shadow_quality_(shadows), renderer_(device, kMaxInstances, shadows.map_size) {
}

void SceneView::set_ambiance(const world::Ambiance& ambiance) noexcept {
    ambiance_       = ambiance;
    frame_.lighting = {
        .sun_direction        = ambiance.sun_direction,
        .sun                  = light_color(ambiance.sun),
        .sky_ambient          = light_color(ambiance.sky_ambient),
        .ground_ambient       = light_color(ambiance.ground_ambient),
        .exposure             = ambiance.exposure,
        .tone_shoulder        = ambiance.tone_shoulder,
        .rim                  = light_color(ambiance.rim),
        .rim_sharpness        = ambiance.rim_sharpness,
        .rim_scenery          = ambiance.rim_scenery,
        .emphasized_clearance = ambiance.fog_obstacles,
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
    // Metres down 1 km past its start → per square metre; the start follows
    // the plane (prepare()).
    frame_.bend.down = ambiance.curvature / (1000.0f * 1000.0f);
    // The height fog: per frame, it follows the eye.
    frame_.fog = {.start = ambiance.fog_start, .end = ambiance.fog_end, .height = {}};
}

void SceneView::update(const assets::Library& library) {
    models_.update(library);
}

void SceneView::add(ModelRef model, Vec3d position, Quat rotation, Vec3d eye, f32 stretch,
                    bool emphasized, f32 scale) noexcept {
    if (model.mesh < emphasized_.size()) {
        emphasized_.at(model.mesh) = emphasized;
    }
    const gfx::Transform transform{
        .position = relative_to(position, eye),
        .rotation = rotation,
        .scale    = scale,
        .stretch  = stretch,
    };
    list_.add(model.mesh, model.bounds, transform);
    if (renderer_.shadow_size() > 0) {
        casters_.add(model.mesh, model.bounds, transform);
    }
}

void SceneView::add_world(const world::World& world, f64 plane_z, Vec3d eye) noexcept {
    const f64 from = plane_z - kBehind;
    const f64 to   = plane_z + static_cast<f64>(frame_.fog.end);

    // The world's pieces: what the simulation collides with and rides on.
    world.for_each_piece(from, to, [&](const world::Piece& piece) {
        const bool obstacle = models_.category(piece.model) == assets::Category::Obstacle;
        add(models_.find(piece.model, piece.variant), piece.position, quarter_rotation(piece.turn),
            eye, piece.stretch, obstacle);
    });

    // The decor (decision 9): never collides, the same for a seed.
    decor_.decor_variants   = static_cast<u32>(models_.variant_count(world::models::kDecor));
    decor_.skyline_variants = static_cast<u32>(models_.variant_count(world::models::kSkyline));
    world::for_each_decor_tower(world, from, to, decor_, [&](const world::DecorTower& tower) {
        add(models_.find(tower.model, tower.variant), tower.position, quarter_rotation(tower.turn),
            eye);
    });
}

void SceneView::add_coins(const world::World& world, Vec3d plane, Seconds time,
                          Vec3d eye) noexcept {
    const ModelRef model = models_.find(kCoinModel);
    if (model.mesh == gfx::kNoMesh) {
        return;
    }
    const CoinLook& look = coin_look_;
    // All in phase: one turn and one bob for every coin.
    const f32 turn =
        static_cast<f32>(std::fmod(time * static_cast<f64>(look.turns_per_second), 1.0)) * kTau;
    const Quat rotation = Quat::from_axis_angle(kUp, turn);
    const f32  bob =
        look.bob * std::sin(static_cast<f32>(std::fmod(time / look.bob_period, 1.0)) * kTau);
    // The model stands on its base: its centre where the coin is.
    const auto place = [&](Vec3d centre, f32 scale) {
        add(model, centre - Vec3d{0.0, static_cast<f64>(model.bounds.center.y * scale), 0.0},
            rotation, eye, 1.0f, false, scale);
    };

    const world::TakenCoins* taken = context_.taken;
    world.for_each_coin(plane.z - kBehind, plane.z + static_cast<f64>(frame_.fog.end),
                        [&](world::CoinRef ref, const world::Coin& coin) {
                            if (taken == nullptr || !taken->contains(ref)) {
                                place(coin.centre + Vec3d{0.0, static_cast<f64>(bob), 0.0}, 1.0f);
                            }
                        });
    if (taken == nullptr) {
        return;
    }
    // The latest taken, on their way to the plane: shrinking, faster and
    // faster.
    taken->for_each_recent([&](const world::TakenCoins::Taking& taking) {
        const Seconds      since = time - taking.time;
        const world::Coin* coin  = world.coin(taking.coin);
        if (coin == nullptr || since < 0.0 || since >= look.pickup_time) {
            return;
        }
        const f32   t = anim::ease(anim::Ease::QuadIn, static_cast<f32>(since / look.pickup_time));
        const Vec3d from = coin->centre + Vec3d{0.0, static_cast<f64>(bob), 0.0};
        place(from + ((plane - from) * static_cast<f64>(t)), lerp(1.0f, look.pickup_scale, t));
    });
}

void SceneView::add_jets(const sim::Simulation& simulation, Seconds time, Vec3d plane, Vec3d eye,
                         const FrameContext& context, f32 dt) noexcept {
    // What stands in their way, where they were last frame (decision 16);
    // once the game has ended, the plane no longer flies on.
    std::array<JetWay, JetEscort::kJets> ways{};
    if (escort_.visible()) {
        const f32 speed = context.ended > 0.0 ? 0.0f : simulation.current().flight.speed;
        for (usize i = 0; i < JetEscort::kJets; ++i) {
            ways.at(i) = way_of(simulation.environment(), time, escort_.bases().at(i),
                                i == 0 ? 1.0f : -1.0f, speed, escort_.settings());
        }
    }
    escort_.avoid(ways);
    escort_.update(plane, eye.z, portrait_amount(context.aspect), context.escort, dt);
    const ModelRef model = models_.find(kChaserModel);
    if (!escort_.visible() || model.mesh == gfx::kNoMesh || model.is_silhouette) {
        return; // absent, or its model has not arrived yet (it streams in)
    }
    for (const JetPose& jet : escort_.jets()) {
        // Turned around its centre, like the plane.
        add(model, jet.position + (jet.rotation * Vec3{0.0f, -model.bounds.center.y, 0.0f}),
            jet.rotation, eye, 1.0f, true);
    }
}

void SceneView::prepare(const sim::Simulation& simulation, anim::StateBlend blend,
                        const world::World& world, const FrameContext& context) noexcept {
    context_                   = context;
    prepared_                  = true;
    const sim::State& previous = simulation.previous();
    const sim::State& current  = simulation.current();

    // Where the simulation says the plane is (C05, decision 1).
    const sim::Flight& flight = current.flight;
    Vec3d              plane{
        blend(previous.flight.x, flight.x),
        blend(previous.flight.y, flight.y),
        blend(previous.flight.distance, flight.distance),
    };
    const Vec2        velocity     = blend(previous.flight.velocity, flight.velocity);
    const f32         speed_factor = blend(previous.flight.speed_factor(simulation.settings()),
                                           flight.speed_factor(simulation.settings()));
    const sim::Lanes& lanes        = simulation.settings().lanes;

    // The animations follow the time played, then the time since the game
    // ended (the simulation stops): they freeze during a pause.
    const Seconds play_time = blend(previous.play_time, current.play_time) + context.ended;
    if (last_play_time_ && play_time < *last_play_time_) {
        // A new game: its plane starts afresh.
        attitude_ = PlaneAttitude{attitude_.settings()};
        camera_   = RunnerCamera{camera_.settings()};
        escort_   = JetEscort{escort_.settings()};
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

    // Caught by the jets (C10, decision 3): the plane glides on, slowing
    // down, and sinks; the camera and the jets follow it.
    const f32  floor_y  = blend(previous.flight.floor_y, flight.floor_y);
    const bool captured = context.escort && context.escort->stage == EscortStage::Capture;
    Surrender  taken;
    if (captured) {
        // Its glide stops short of what stands ahead in its way.
        const JetEscortSettings& escort       = escort_.settings();
        const f32                above_riding = static_cast<f32>(plane.y) - floor_y;
        const f32                glide        = 0.5f * flight.speed * escort.surrender_glide;
        const f32 room = room_ahead(simulation.environment(), current.time, plane,
                                    simulation.collision().plane_box,
                                    std::fmax(above_riding + escort.surrender_sink, 0.0f),
                                    glide + escort.surrender_margin) -
                         escort.surrender_margin;
        taken =
            surrender(static_cast<f32>(context.ended), flight.speed, above_riding, room, escort);
        plane.z += static_cast<f64>(taken.forward);
        plane.y -= static_cast<f64>(taken.sink);
    }

    // The camera does not follow the impact with the wall: the plane is
    // seen leaving its lane.
    const f32   impact = blend(previous.flight.impact.value(), flight.impact.value());
    const Vec3d followed{plane.x - impact, plane.y, plane.z};
    rig_ = camera_.update(followed, floor_y, speed_factor, dt, context.aspect, context.safe,
                          frame_.fog.end, lanes);
    const CameraRig& rig       = rig_;
    frame_.camera              = rig.camera;
    const Mat4 view_projection = rig.camera.view_projection(clip_depth_);
    // The curvature starts `curvature_start` metres ahead of the plane,
    // along the run (C16 T7): the same whatever the lane, the camera's lag.
    frame_.bend.start = ambiance_.curvature_start + static_cast<f32>(followed.z - rig.eye.z);
    list_.begin(Frustum::from(view_projection, clip_depth_), frame_.bend);

    // The sun's shadows (C16 T4): the box around the plane seen from the
    // sun, and everything in that view casts.
    const f32 strength =
        shadow_quality_.map_size > 0 || shadow_quality_.blob ? ambiance_.shadow_strength : 0.0f;
    const SunShadow sun = sun_shadow(plane, rig.eye, frame_.lighting.sun_direction,
                                     shadow_settings_, renderer_.shadow_size(), clip_depth_);
    frame_.shadow       = {
        .view_projection = sun.view_projection,
        .strength        = strength,
        .depth_range     = sun.depth_range,
    };
    if (renderer_.shadow_size() > 0) {
        casters_.begin(Frustum::from(sun.view_projection, clip_depth_));
    }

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
        if (captured) {
            // It surrenders: wings levelled, the nose a little down.
            const f32 keep = 1.0f - taken.level;
            rotation = flight_rotation(attitude_.bank() * keep, attitude_.pitch() + taken.pitch,
                                       attitude_.yaw() * keep);
        } else if (context.crash) {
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
            rig.eye, 1.0f, true);
        if (shadow_quality_.blob && renderer_.shadow_size() == 0) {
            // The fallback: a round shadow the plane's size, around its
            // centre (its wings are most of its spread).
            frame_.shadow.blob_centre = relative_to(centre, rig.eye);
            frame_.shadow.blob_radius = 0.5f * model.bounds.radius;
        }
    }

    add_jets(simulation, blend(previous.time, current.time), plane, rig.eye, context, dt);
    add_world(world, plane.z, rig.eye);
    add_coins(world, plane, play_time, rig.eye);

    list_.finish();
    if (renderer_.shadow_size() > 0) {
        casters_.finish();
        renderer_.draw_shadows(frame_, casters_, meshes_);
    }
}

void SceneView::render() noexcept {
    if (!prepared_) {
        return;
    }
    prepared_ = false;
    renderer_.draw(frame_, list_, meshes_, emphasized_);
    gfx::RenderCounters        counters = renderer_.counters();
    const gfx::RenderCounters& shadow   = renderer_.shadow_counters();
    counters.draw_calls += shadow.draw_calls;
    counters.triangles += shadow.triangles;
    stats_.record(list_.stats(), counters, context_.frame_time, context_.now);
}

} // namespace g2t::view
