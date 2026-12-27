#include <g2t/anim/ease.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math.hpp>
#include <g2t/core/random.hpp>
#include <g2t/view/scene_view.hpp>

#include "particle_meshes.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <numbers>
#include <span>
#include <utility>

namespace g2t::view {

namespace {

[[nodiscard]] bool follows_race(const FrameContext& context, bool captured) noexcept {
    return context.shot == CameraShot::Race && !context.crash && !captured;
}

// A light of the ambiance file: its sRGB hue, decoded, times its intensity.
[[nodiscard]] gfx::Color light_color(world::AmbianceLight light) noexcept {
    const gfx::Color hue = gfx::srgb(light.color);
    return {hue.r * light.intensity, hue.g * light.intensity, hue.b * light.intensity, 1.0f};
}

// What is drawn behind the plane (the camera is behind it).
constexpr f64 kBehind = 150.0;

// Under the afterburner, or on its way up or down (C25 T5), either frame.
[[nodiscard]] bool soars(const sim::Flight& previous, const sim::Flight& current) noexcept {
    return previous.soar != sim::Soar::None || current.soar != sim::Soar::None;
}

// The floor the camera frames the plane on (C25 T5): under the afterburner
// (`soaring`) and on the way, as if it rode where it flies.
[[nodiscard]] f32 soaring_floor(bool soaring, f32 floor_y, f64 plane_y,
                                const sim::Lanes& lanes) noexcept {
    return soaring ? std::max(floor_y, static_cast<f32>(plane_y) - lanes.ground_height) : floor_y;
}

[[nodiscard]] Quat quarter_rotation(sim::QuarterTurn turn) noexcept {
    return Quat::from_axis_angle(kUp, static_cast<f32>(turn) * (0.5f * std::numbers::pi_v<f32>));
}

// The take-off (C13 T3) from where the simulation's flight starts
// (`plane`, at the riding height `floor_y`): the plane's pose, the race
// camera's height.
struct TakeoffFrame {
    TakeoffPose pose;
    f32         camera_height = 0.0f;
    f32         speed_factor  = 0.0f; // as sim::Flight::speed_factor: the camera widens
};

[[nodiscard]] TakeoffFrame takeoff_frame(Seconds time, Seconds duration,
                                         const world::Runway& runway, Vec3d plane, f32 floor_y,
                                         const CraftLook& craft, f32 aspect,
                                         const sim::FlightSettings& flight,
                                         const TakeoffLook&         look) noexcept {
    // The model's origin is at its wheels, the flight's centre over them
    // (C33: the craft's).
    const f32         wheels = craft.centre.y;
    const auto        run    = static_cast<f32>(plane.z - runway.wait);
    const f32         drop   = static_cast<f32>(plane.y) - (runway.top + wheels);
    const TakeoffPose pose   = takeoff_pose(time, duration, run, drop, look);
    return {
        .pose          = pose,
        .camera_height = floor_y - takeoff_camera_below(time, duration, run, drop, aspect, look),
        .speed_factor  = saturate((pose.speed - 1.0f) * flight.start_speed /
                                  (flight.top_speed - flight.start_speed)),
    };
}

// How far the title's camera has glided to the race camera (C13 T4): 0
// under the title, along the take-off of a game started from it; none for
// the race camera.
[[nodiscard]] std::optional<f32> title_glide_of(const FrameContext&        context,
                                                const TitleCameraSettings& settings) noexcept {
    switch (context.shot) {
    case CameraShot::Title:
    case CameraShot::Hangar: return 0.0f; // the shop's glides from it (C15)
    case CameraShot::Departure:
        if (context.takeoff) {
            return title_glide(*context.takeoff, settings);
        }
        return std::nullopt;
    case CameraShot::Race: return std::nullopt;
    }
    return std::nullopt;
}

// The plane's centre parked in the shop's hangar (C15): tail first,
// `inside` metres under the roof, heading -x, its wheels on the deck.
[[nodiscard]] Vec3d parked_centre(const world::Hangar& hangar, const CraftLook& plane,
                                  const HangarCameraSettings& settings) noexcept {
    return {
        hangar.door + static_cast<f64>(settings.inside - (0.5f * settings.plane_length)),
        static_cast<f64>(hangar.floor + plane.centre.y),
        hangar.position.z,
    };
}

// Show the face in the shop only. On the course every model faces +Z.
[[nodiscard]] f32 preview_angle(const world::Hangar& hangar, const CraftLook& look,
                                const HangarCameraSettings& camera) noexcept {
    if (look.preview_yaw == 0.0f) {
        return hangar.yaw;
    }
    return hangar.yaw + (radians(camera.angle + look.preview_yaw) - kPi);
}

// Measured across the assembled silhouettes, including the hangar's
// four-degree sway. A sphere around a wing or a long leg would also add
// its length to the framing in the two other directions.
struct CharacterView {
    f32     portrait_half_width = 0;   // padded, in metres at the preview angle
    f32     portrait_offset     = 0;   // optical centre along the camera's right
    f32     shadow_radius       = 0;   // footprint on the hangar floor
    f32     flight_half_width   = 0;   // room for the bank and the moving limbs
    f32     slow_bank           = 0;   // radians, zero keeps the plane's bank
    Seconds recovery            = 0.2; // landing to next stride
};

[[nodiscard]] constexpr CharacterView character_view(AssetId model) noexcept {
    if (model == asset_id("plane.tung")) {
        return {6.2f, 0, 4.4f, 8};
    }
    if (model == asset_id("plane.tralalero")) {
        return {14, -0.5f, 10.5f, 12};
    }
    if (model == asset_id("plane.chimpanzini")) {
        return {9.3f, 0.3f, 6.5f, 11};
    }
    if (model == asset_id("plane.bombardino")) {
        return {23.8f, 3, 10, 23, radians(24)};
    }
    if (model == asset_id("plane.lirili")) {
        return {8.3f, 0.7f, 6.5f, 10};
    }
    if (model == asset_id("plane.patapim")) {
        return {7.3f, 0, 6, 9, 0.31f, 0.29};
    }
    if (model == asset_id("plane.cappuccina")) {
        return {7, 0, 4, 10, 0.15f, 0.29};
    }
    return {12, 0, 7, 12};
}

[[nodiscard]] f32 shadow_radius(const CraftLook& look, ModelRef model) noexcept {
    // The wings dominate an aircraft's sphere. An upright character's
    // height says little about the area covered by its feet.
    return look.articulated() ? character_view(look.model).shadow_radius
                              : 0.5f * model.bounds.radius;
}

// Keep the camera spring in the middle of the view. When it lags so far
// behind a lane change that a wing would leave the frame, ease the eye
// towards the craft. The simulation and the shake keep their own clocks.
void frame_turn(CameraRig& rig, Vec3d plane, const FrameContext& context,
                const CraftLook& look) noexcept {
    if (context.shot != CameraShot::Race || !look.articulated()) {
        return;
    }
    const f32 depth = dot(relative_to(plane, rig.eye), rig.camera.forward);
    const f32 span =
        depth * std::tan(0.5f * rig.camera.fov_y) * rig.camera.aspect * context.safe.size().x;
    const f64 room   = std::max(1.0f, span - character_view(look.model).flight_half_width);
    const f64 drift  = rig.eye.x - plane.x;
    const f64 excess = std::abs(drift) - room * 0.6;
    if (excess > 0) {
        const f64 margin = room * 0.4;
        rig.eye.x -= std::copysign(excess * excess / (margin + excess), drift);
    }
}

// The simulation supplies the jump height and the dip. Keep the landing
// on its play clock, so a pause freezes every part of the animation.
[[nodiscard]] CraftMotion craft_motion(const CraftLook& look, const sim::Simulation& sim,
                                       anim::StateBlend blend, Vec3d plane,
                                       std::optional<Seconds> jump, std::optional<Seconds> landing,
                                       Seconds time) noexcept {
    if (!look.articulated()) {
        return {};
    }
    const auto& current  = sim.current();
    const auto& previous = sim.previous();
    const auto& lanes    = sim.settings().lanes;
    const auto& flight   = current.flight;
    if (flight.hop == sim::Hop::Air) {
        const f32 height =
            static_cast<f32>(plane.y) - blend(previous.flight.floor_y, flight.floor_y);
        // The same altitude occurs twice in a jump. A turn in the air needs
        // the elapsed time, including the longer arc of the jump bonus.
        const f32 phase = jump ? static_cast<f32>((time - *jump) / sim.flying().jump_time()) : 0;
        return {.jump = smoothstep(0.0f, lanes.jump_height, height), .jump_phase = saturate(phase)};
    }
    const f32 depth = -blend(previous.flight.duck.value(), flight.duck.value());
    if (depth > 0) {
        // A late duck may clear a gate before the dip is complete.
        const sim::Overhead ceiling(sim.environment(), sim.collision(),
                                    blend(previous.time, current.time));
        if (depth < lanes.duck_depth && ceiling.over(plane, 0.0f)) {
            return {.crouch = 1.0f, .remaining_dip = lanes.duck_depth - depth};
        }
        return {.crouch        = smoothstep(0.0f, lanes.duck_depth, depth),
                .remaining_dip = lanes.duck_depth - depth};
    }
    // Taking the jetpack can also interrupt a jump before touchdown.
    const Seconds recovery = character_view(look.model).recovery;
    if (landing && time < *landing + recovery && flight.soar == sim::Soar::None) {
        const f32 phase = static_cast<f32>((time - *landing) / recovery);
        return {.landing = std::sin(kPi * saturate(phase))};
    }
    return {};
}

} // namespace

ModelRef craft_model(const ModelCache& models, const CraftLook& wanted, CraftLook& shown) noexcept {
    const ModelRef model = models.find(wanted.model);
    if (model.mesh == gfx::kNoMesh || model.is_silhouette) {
        return models.find(shown.model);
    }
    // A leg is part of the silhouette. Wait for the complete character
    // before replacing the current craft, even when streaming is slow.
    for (const auto& part : wanted.spinning()) {
        if (wanted.articulated() && models.find(part.model).mesh == gfx::kNoMesh) {
            return models.find(shown.model);
        }
    }
    shown = wanted;
    return model;
}

Vec3d SceneView::craft_point(const CraftLook& look, Vec3 point, Vec3d centre,
                             Quat rotation) noexcept {
    return centre + (rotation * (point - look.centre));
}

// The deck and its rider share an origin. Only the body and its
// attachments are free to twist relative to the cloth.
void SceneView::ride_carpet(const sim::Lanes& lanes, Seconds time, Vec2 velocity, f32 boost, f32 dt,
                            CraftMotion& motion, Vec3d& centre, Quat& rotation) noexcept {
    auto        ride = carpet_motion_.update(context_.carpet, rotation, velocity, boost, dt);
    const f32   lift = attitude_.life().lift + ride.lift;
    const auto& look = plane_shown_;
    if (look.articulated()) {
        const f32 bank = attitude_.bank() / attitude_.settings().max_bank;
        runner_        = runner_motion(runner_, motion, ride, boost, bank, dt);
        motion         = runner_;
    }
    if (const f32 bank = character_view(look.model).slow_bank; bank > 0) {
        // Preserve the cloth's swivel, but carry the whole deck on a slower
        // roll. Keep the cup level enough to read the coffee from behind.
        const auto& life = attitude_.life();
        const Quat heavy = flight_rotation(bank * motion.trailing_turn + life.bank,
                                           0.72f * attitude_.pitch() + life.pitch, attitude_.yaw());
        ride.cloth       = heavy * conjugate(ride.craft) * ride.cloth;
        ride.craft       = heavy;
    }
    ride.cloth = slerp(ride.cloth, {}, motion.crouch);
    Vec3d base = craft_point(look, {}, centre, ride.craft);
    base.y = lerp(base.y + lift,
                  centre.y - motion.remaining_dip - lanes.ground_height + lanes.duck_depth + 0.7,
                  motion.crouch);
    if (look.articulated()) {
        // Match even the extra swivel of the cloth in a lane change.
        rotation = slerp(slerp(ride.craft, {}, motion.crouch), ride.cloth, motion.riding);
        centre   = base + rotation * look.centre;
    } else {
        rotation = ride.craft;
        centre.y += lift;
    }
    add_carpet(ride, base, time, rig_.eye);
}

void SceneView::add_craft(ModelRef body, const CraftLook& look, Vec3d centre, Quat rotation,
                          Vec3d eye, const CraftPose& poses) noexcept {
    // The model's origin is at its base: placed so that the craft turns
    // around its centre, where the simulation puts it.
    const Vec3d origin = centre + (rotation * -look.centre);
    add(body, origin + rotation * poses.body.offset, rotation * poses.body.rotation, eye, 1.0f,
        true);
    for (usize i = 0; i < look.part_count; ++i) {
        const ModelRef model = models_.find(look.parts.at(i).model);
        if (model.mesh == gfx::kNoMesh || model.is_silhouette) {
            continue;
        }
        const PartPose& pose = poses.parts.at(i);
        add(model, origin + (rotation * pose.offset), rotation * pose.rotation, eye, 1.0f, true,
            pose.scale);
    }
}

std::optional<HangarFrame> SceneView::hangar_frame(const FrameContext& context, ModelRef model,
                                                   const CraftLook& look, f32 yaw) noexcept {
    if (!context.plane_room || model.mesh == gfx::kNoMesh || model.bounds.radius <= 0.0f) {
        return std::nullopt;
    }
    // Frame the silhouette between the arrows, including the muzzle on
    // one side and the fin or wing on the other.
    Vec3 middle = Quat::from_axis_angle(kUp, yaw) * (model.bounds.center - look.centre);
    if (look.articulated()) {
        const auto size     = character_view(look.model);
        const f32  angle    = radians(hangar_camera_.angle);
        middle              = Vec3{std::sin(angle), 0, std::cos(angle)} * size.portrait_offset;
        model.bounds.radius = size.portrait_half_width / hangar_camera_.frame_width;
    }
    // From one craft to the next the camera glides (a quarter second or so).
    if (framed_radius_ <= 0.0f) {
        framed_radius_ = model.bounds.radius;
        framed_middle_ = middle;
    } else {
        const f32 real =
            last_now_ ? clamp(static_cast<f32>(context.now - *last_now_), 0.0f, 0.1f) : 0.0f;
        const f32 k = 1.0f - std::exp(-hangar_camera_.frame_rate * real);
        framed_radius_ += (model.bounds.radius - framed_radius_) * k;
        framed_middle_ = framed_middle_ + ((middle - framed_middle_) * k);
    }
    return HangarFrame{
        .room   = *context.plane_room,
        .radius = framed_radius_,
        .middle = framed_middle_,
        // Models rest on y=0. The sphere centre is the box centre.
        .half_height = framed_middle_.y + look.centre.y + (look.articulated() ? 1.4f : 0.0f),
    };
}

f64 SceneView::present(const FrameContext& context, std::optional<f32> glide, Vec3d plane,
                       Vec3d parked, const std::optional<HangarFrame>& framed) noexcept {
    // The glide to the shop's hangar and back (C15), on the real time.
    const f32 real =
        last_now_ ? clamp(static_cast<f32>(context.now - *last_now_), 0.0f, 0.1f) : 0.0f;
    last_now_ = context.now;
    if (context.shot == CameraShot::Title || context.shot == CameraShot::Hangar) {
        hangar_glide_.update(context.shot == CameraShot::Hangar, real, hangar_camera_);
    } else {
        hangar_glide_.reset();
    }
    shop_share_ = hangar_glide_.share(hangar_camera_);
    if (!glide) {
        return kBehind;
    }
    // The title's camera (C13 T4, decision 16): in front of the plane, it
    // sees what lies behind it, up to the fog.
    const CameraRig race = rig_;
    rig_ = title_camera(plane, context.now, *glide, race, context.safe, title_camera_);
    if (shop_share_ > 0.0f) {
        // On the way to the shop's camera (C15): the plane parked in the
        // hangar, swaying a little; it looks back past the plane too.
        const Orbit orbit =
            hangar_orbit(context.now, context.aspect, context.safe, framed, hangar_camera_);
        const CameraRig hangar = orbit_camera(parked, orbit, race);
        rig_ = glide_camera(rig_, plane + title_camera_.look, hangar, parked + orbit.look,
                            shop_share_, hangar_camera_);
    }
    return *glide < 1.0f ? static_cast<f64>(frame_.fog.end) : kBehind;
}

void SceneView::add_parked(ModelRef model, const CraftLook& look, Vec3d centre, f32 yaw,
                           Vec3d eye) noexcept {
    if (model.mesh == gfx::kNoMesh) {
        return;
    }
    if (look.articulated() && frame_.shadow.strength > 0.0f) {
        frame_.shadow.contact_centre = relative_to(centre + Vec3{0, -look.centre.y, 0}, eye);
        frame_.shadow.contact_radius = shadow_radius(look, model);
    }
    // Legs rest in the hangar, propellers keep spinning.
    add_craft(model, look, centre, Quat::from_axis_angle(kUp, yaw), eye,
              craft_pose(look, 0, spin_time_, {}));
}

void SceneView::set_quality(ShadowQuality shadows, u32 particles) {
    shadow_quality_ = shadows;
    renderer_.resize_shadows(shadows.map_size);
    particles_.set_budget(particles);
}

SceneView::SceneView(const gfx::Device& device, ShadowQuality shadows)
    : clip_depth_(device.clip_depth()), meshes_(kMaxMeshes), uploader_(meshes_), models_(uploader_),
      list_(kMaxInstances, kMaxMeshes), casters_(kMaxInstances, kMaxMeshes),
      shadow_quality_(shadows), renderer_(device, kMaxInstances, shadows.map_size) {
    // The coins' gold, #FFE06E: (255, 190, 40) linear, as in C11.
    spark_.mesh          = upload_spark(meshes_, 0xFFE06E, "spark");
    spark_.bounds        = {.center = {}, .radius = 0.5f};
    spark_.is_silhouette = false;
    // The wind's streaks (C18): a spark's diamond, stretched.
    streak_ = {
        .mesh          = upload_spark(meshes_, wind_.color, "wind"),
        .bounds        = {.center = {}, .radius = 0.5f},
        .is_silhouette = false,
    };
    glow_.at(streak_.mesh) = wind_.glow;
    // The power-ups' sparks (C25): white, and the shield's ice blue.
    bright_spark_ = {
        .mesh          = upload_spark(meshes_, 0xFFFBEA, "power-up spark"),
        .bounds        = {.center = {}, .radius = 0.5f},
        .is_silhouette = false,
    };
    shield_shard_ = {
        .mesh          = upload_shard(meshes_, 0x8FD3FF, "shield shard"),
        .bounds        = {.center = {}, .radius = 0.6f},
        .is_silhouette = false,
    };
    glow_.at(bright_spark_.mesh) = power_up_look_.halo_glow;
    glow_.at(shield_shard_.mesh) = power_up_look_.halo_glow;
    make_explosion();
    make_actions();
    make_afterburner();
    make_carpet();
    G2T_ASSERT(meshes_.size() == kEffectMeshes, "the scene budget includes every effect mesh");
}

// The explosion's effects (C18): their settings, and a mesh per look.
void SceneView::make_explosion() {
    const ExplosionLook& look = explosion_look_;
    const auto           mesh = [](gfx::MeshId id, f32 radius) {
        return ModelRef{
            .mesh          = id,
            .bounds        = {.center = {}, .radius = radius},
            .is_silhouette = false,
        };
    };
    // Balls are 1 m across, shards about 1.2 m.
    constexpr f32 kBall  = 0.5f;
    constexpr f32 kShard = 0.6f;

    ParticleEffect& flare  = explosion_.at(0);
    ParticleEffect& fire   = explosion_.at(1);
    ParticleEffect& smoke  = explosion_.at(2);
    ParticleEffect& shards = explosion_.at(3);
    ParticleEffect& sparks = explosion_.at(4);
    flare.burst            = look.flare;
    fire.burst             = look.fireball;
    smoke.burst            = look.smoke_column;
    shards.burst           = look.debris_burst;
    sparks.burst           = look.sparks;

    for (usize i = 0; i < look.fire.size(); ++i) {
        const ModelRef ball     = mesh(upload_ball(meshes_, look.fire.at(i), "fire"), kBall);
        fire.meshes.looks.at(i) = ball;
        fire.meshes.glow.at(i)  = look.fire_glow.at(i);
        glow_.at(ball.mesh)     = look.fire_glow.at(i);
    }
    fire.meshes.count = static_cast<u32>(look.fire.size());
    // The flare: the hottest of the fire.
    flare.meshes.looks.at(0) = fire.meshes.looks.at(0);
    flare.meshes.count       = 1;
    for (usize i = 0; i < look.smoke.size(); ++i) {
        smoke.meshes.looks.at(i) = mesh(upload_ball(meshes_, look.smoke.at(i), "smoke"), kBall);
    }
    smoke.meshes.count = static_cast<u32>(look.smoke.size());
    for (usize i = 0; i < look.debris.size(); ++i) {
        shards.meshes.looks.at(i) =
            mesh(upload_shard(meshes_, look.debris.at(i), "debris"), kShard);
    }
    shards.meshes.count       = static_cast<u32>(look.debris.size());
    sparks.meshes.looks.at(0) = spark_;
    sparks.meshes.count       = 1;
}

// The actions' bursts (C18, T5): the puffs share a mesh of air, the
// sparks are the coins'.
void SceneView::make_actions() {
    const ActionLook& look = action_look_;
    const ModelRef    puff{
        .mesh          = upload_ball(meshes_, look.puff_color, "puff"),
        .bounds        = {.center = {}, .radius = 0.5f},
        .is_silhouette = false,
    };
    glow_.at(puff.mesh) = look.puff_glow;
    const auto at       = [&](ActionBurst burst) -> ParticleEffect& {
        return actions_.at(static_cast<usize>(burst));
    };
    at(ActionBurst::JumpPuff).burst = look.jump_puff;
    at(ActionBurst::LandPuff).burst = look.land_puff;
    at(ActionBurst::DuckPuff).burst = look.duck_puff;
    at(ActionBurst::Sparks).burst   = look.sparks;
    for (const ActionBurst burst :
         {ActionBurst::JumpPuff, ActionBurst::LandPuff, ActionBurst::DuckPuff}) {
        at(burst).meshes.looks.at(0) = puff;
        at(burst).meshes.count       = 1;
    }
    at(ActionBurst::Sparks).meshes.looks.at(0) = spark_;
    at(ActionBurst::Sparks).meshes.count       = 1;
}

void SceneView::set_ambiance(const world::Ambiance& from, const world::Ambiance& to,
                             f32 t) noexcept {
    // Blend decoded light energy, not the sRGB bytes or the biome names.
    const auto color = [t](gfx::Color a, gfx::Color b) {
        return gfx::Color{lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t), 1.0f};
    };
    const auto sun            = lerp(from.sun_direction, to.sun_direction, t);
    const auto direction      = length_squared(sun) > 1e-8f ? normalize(sun) : from.sun_direction;
    ambiance_.curvature_start = lerp(from.curvature_start, to.curvature_start, t);
    ambiance_.shadow_strength = lerp(from.shadow_strength, to.shadow_strength, t);
    ambiance_.height_fog_top  = lerp(from.height_fog_top, to.height_fog_top, t);
    ambiance_.height_fog_above_cut = lerp(from.height_fog_above_cut, to.height_fog_above_cut, t);
    ambiance_.height_fog_amount    = lerp(from.height_fog_amount, to.height_fog_amount, t);
    mist_                          = color(gfx::srgb(from.mist), gfx::srgb(to.mist));
    frame_.lighting                = {
        .sun_direction  = direction,
        .sun            = color(light_color(from.sun), light_color(to.sun)),
        .sky_ambient    = color(light_color(from.sky_ambient), light_color(to.sky_ambient)),
        .ground_ambient = color(light_color(from.ground_ambient), light_color(to.ground_ambient)),
        .exposure       = lerp(from.exposure, to.exposure, t),
        .tone_shoulder  = lerp(from.tone_shoulder, to.tone_shoulder, t),
        .rim            = color(light_color(from.rim), light_color(to.rim)),
        .rim_sharpness  = lerp(from.rim_sharpness, to.rim_sharpness, t),
        .rim_scenery    = lerp(from.rim_scenery, to.rim_scenery, t),
        .emphasized_clearance = lerp(from.fog_obstacles, to.fog_obstacles, t),
    };
    frame_.sky = {
        .horizon     = color(gfx::srgb(from.horizon), gfx::srgb(to.horizon)),
        .zenith      = color(gfx::srgb(from.zenith), gfx::srgb(to.zenith)),
        .gradient    = lerp(from.gradient, to.gradient, t),
        .sun_disc    = color(light_color(from.sun_disc), light_color(to.sun_disc)),
        .sun_radius  = radians(lerp(from.sun_size, to.sun_size, t)),
        .halo        = color(light_color(from.halo), light_color(to.halo)),
        .halo_spread = radians(lerp(from.halo_spread, to.halo_spread, t)),
    };
    // Metres down 1 km past its start → per square metre; the start follows
    // the plane (prepare()).
    frame_.bend.down = lerp(from.curvature, to.curvature, t) / (1000.0f * 1000.0f);
    // The height fog: per frame, it follows the eye.
    frame_.fog = {.start  = lerp(from.fog_start, to.fog_start, t),
                  .end    = lerp(from.fog_end, to.fog_end, t),
                  .height = {}};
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

void SceneView::add_unshadowed(ModelRef model, Vec3 position, Quat rotation, f32 scale,
                               f32 stretch) noexcept {
    list_.add(model.mesh, model.bounds,
              {.position = position, .rotation = rotation, .scale = scale, .stretch = stretch});
}

void SceneView::add_particle(ModelRef model, Vec3d position, Quat rotation, Vec3d eye,
                             f32 size) noexcept {
    if (model.mesh < emphasized_.size()) {
        emphasized_.at(model.mesh) = true;
    }
    add_unshadowed(model, relative_to(position, eye), rotation, size);
}

void SceneView::add_streak(ModelRef model, Vec3d from, Vec3d to, f32 thickness,
                           Vec3d eye) noexcept {
    const Vec3 start = relative_to(from, eye);
    const Vec3 way   = relative_to(to, eye) - start;
    const f32  along = length(way);
    if (along < 1e-3f || thickness <= 0.0f) {
        return;
    }
    add_unshadowed(model, start + (way * 0.5f), rotation_between({0.0f, 0.0f, 1.0f}, way / along),
                   thickness, along / thickness);
}

// Use the wind mesh for two thin crests beneath the wings. Fade on
// ascent and keep the entire wake on water at a scenery crossing.
void SceneView::add_wake(const world::World& world, Vec3d plane, f32 ground_height,
                         Vec3d eye) noexcept {
    constexpr f64 kReach = 28.0;
    const f32     fade   = saturate(1.0f - (static_cast<f32>(plane.y) - ground_height) / 5.0f);
    if (fade <= 0.0f) {
        return;
    }
    const auto water = world::water_level_at(world, plane.z);
    if (!water || water != world::water_level_at(world, plane.z - kReach)) {
        return;
    }
    const f64 y = *water + 0.35;
    for (const f64 side : {-1.0, 1.0}) {
        const Vec3d crest{plane.x + side * 13.0, y, plane.z - 12.0};
        add_streak(streak_, {plane.x + side * 9.0, y, plane.z}, crest, fade, eye);
        add_streak(streak_, crest, {plane.x + side * 18.0, y, plane.z - kReach}, 0.55f * fade, eye);
    }
}

void SceneView::add_trails(const CraftLook& look, std::optional<Quat> rotation, Vec3d centre,
                           Vec2 velocity, bool in_air, Seconds time, Vec3d eye) noexcept {
    // From the craft's points (C33 decision 6): none, no trails.
    const std::span<const Vec3> tips = look.trail_points();
    if (!rotation || tips.size() < 2) {
        trails_.clear();
        return;
    }
    const Vec3d left  = craft_point(look, tips[0], centre, *rotation);
    const Vec3d right = craft_point(look, tips[1], centre, *rotation);
    trails_.update(time, left, right, trail_strength(velocity, in_air, trails_.settings()));
    trails_.draw(time, left, right, [&](Vec3d from, Vec3d to, f32 thickness) {
        add_streak(streak_, from, to, thickness, eye);
    });
}

PartPose rotor_pose(const world::Rotor& rotor, Vec3d support, Seconds time) noexcept {
    Random          draw(mix64(std::bit_cast<u64>(support.x), std::bit_cast<u64>(support.z)));
    const CraftPart part{.model = rotor.model,
                         .at    = rotor.at,
                         .pivot = rotor.pivot,
                         .axis  = -kForward,
                         .speed = rotor.speed};
    return part_pose(part, time, draw.unit() * kTau);
}

void SceneView::add_rotor(const world::Rotor& rotor, Vec3d position, Quat turn,
                          Vec3d eye) noexcept {
    const ModelRef model = models_.find(rotor.model);
    if (model.mesh == gfx::kNoMesh || model.is_silhouette) {
        return;
    }
    const auto pose = rotor_pose(rotor, position, spin_time_);
    add(model, position + (turn * pose.offset), turn * pose.rotation, eye);
}

void SceneView::add_scenery(const world::DecorPiece& piece, const world::BiomeScene& scene,
                            const CourseFrame& frame, Vec3d eye) noexcept {
    const ModelRef model = models_.find(piece.model, piece.variant);
    if (model.mesh == gfx::kNoMesh) {
        return;
    }
    Vec3d point = piece.position;
    if (path_.passage() != nullptr && !scene.layers.empty()) {
        const auto top = meshes_.info(model.mesh).bounds.max.y * piece.scale;
        if (piece.model == asset_id("city.block")) {
            point.y -= top;
        }
        if (piece.model == scene.layers.front().model || std::abs(point.y + top) < 1.0) {
            ground_.at(model.mesh) = true;
        }
    }
    // A small freighter leaves the quay with its wake.
    if (piece.model == asset_id("port.cargo") && piece.scale < 1.0f &&
        piece.turn == sim::QuarterTurn::Quarter && point.x > 0) {
        point.x += 58.0f *
                   (1.0f - smoothstep(85.0f, 975.0f, static_cast<f32>(point.z - path_.distance())));
    }
    const Quat turn = frame.turn() * quarter_rotation(piece.turn);
    point           = frame.place(point);
    add(model, point, turn, eye, 1.0f, false, piece.scale);
    if (const auto* rotor = scene.rotor(piece.model, piece.variant)) {
        add_rotor(*rotor, point, turn, eye);
    }
}

void SceneView::add_world(const world::World& world, f64 plane_z, f64 behind, Vec3d eye) noexcept {
    const f64 from = plane_z - behind;
    const f64 to   = plane_z + static_cast<f64>(frame_.fog.end);

    // The world's pieces: what the simulation collides with and rides on.
    world.for_each_scene_piece(
        from, to, [&](const world::Piece& piece, const world::BiomeScene& scene) {
            const bool obstacle = models_.category(piece.model) == assets::Category::Obstacle;
            Vec3d      position = piece.position;
            position.x += piece.approach.shift(plane_z);
            const Quat turn        = quarter_rotation(piece.turn);
            const auto frame       = path_.at(position.z);
            position               = frame.place(position);
            const Quat course_turn = frame.turn() * turn;
            add(models_.find(piece.model, piece.variant), position, course_turn, eye, piece.stretch,
                obstacle);
            if (const auto* rotor = scene.rotor(piece.model, piece.variant)) {
                add_rotor(*rotor, position, course_turn, eye);
            }
            // A light on the leading side pulses twice a second while changing lanes.
            const f32 elapsed = piece.approach.elapsed(plane_z);
            if (elapsed > 0.0f && elapsed < piece.approach.duration) {
                const Vec3d light{std::copysign(11.0, -piece.approach.offset), 12.0, -15.0};
                add_particle(bright_spark_, position + light, Quat{}, eye,
                             4.0f + 2.0f * std::sin(2.0f * kTau * elapsed));
            }
        });

    // The runway each game takes off from (C13 T3): decor, never an
    // obstacle.
    if (const world::Runway& runway = world.runway(); runway.end >= from && runway.start <= to) {
        add(models_.find(runway.model), runway.position, Quat{}, eye);
        // The shop's hangar beside it (C15): out of the title camera's sight.
        const world::Hangar& hangar = runway.hangar;
        add(models_.find(hangar.model, hangar.variant), hangar.position,
            Quat::from_axis_angle(kUp, hangar.yaw), eye);
    }

    // The decor (decision 9): never collides, the same for a seed.
    frame_.surface = {};
    ground_.fill(false);
    decor_.decor_variants   = static_cast<u32>(models_.variant_count(world::models::kDecor));
    decor_.skyline_variants = static_cast<u32>(models_.variant_count(world::models::kSkyline));
    if (path_.passage() != nullptr) {
        add_banks(world, from, to, eye);
        return;
    }
    world::for_each_scene_decor(
        world, from, to, decor_,
        [&](const world::DecorPiece& piece, const world::BiomeScene& scene) {
            add_scenery(piece, scene, {}, eye);
        });
}

void SceneView::add_coins(const world::World& world, Vec3d plane, f32 speed, Seconds time,
                          Vec3d eye) noexcept {
    const ModelRef model = models_.find(kCoinModel);
    if (model.mesh == gfx::kNoMesh) {
        return;
    }
    const CoinLook& look = coin_look_;
    glow_.at(model.mesh) = look.glow;
    if (spark_.mesh != gfx::kNoMesh) {
        glow_.at(spark_.mesh) = look.glow;
    }
    // One turn for every coin, each a little further on than the one before
    // it along z (a golden wave down a line, never all edge-on); one bob.
    const f64  turns       = time * static_cast<f64>(look.turns_per_second);
    const f64  spacing     = static_cast<f64>(world.settings().coins.spacing);
    const auto rotation_at = [&](f64 z) {
        const f64 phase = turns + (static_cast<f64>(look.wave_per_coin) * z / spacing);
        return Quat::from_axis_angle(kUp, static_cast<f32>(phase - std::floor(phase)) * kTau);
    };
    const f32 bob =
        look.bob * std::sin(static_cast<f32>(std::fmod(time / look.bob_period, 1.0)) * kTau);
    // The model stands on its base: its centre where the coin is.
    const auto place = [&](Vec3d centre, f32 scale, f64 z) {
        add(model, centre - Vec3d{0.0, static_cast<f64>(model.bounds.center.y * scale), 0.0},
            rotation_at(z), eye, 1.0f, true, scale);
    };

    const world::TakenCoins* taken = context_.taken;
    world.for_each_coin(plane.z - kBehind, plane.z + static_cast<f64>(frame_.fog.end),
                        [&](world::CoinRef ref, const world::Coin& coin) {
                            if (taken == nullptr || !taken->contains(ref)) {
                                place(path_.place(coin.centre) +
                                          Vec3d{0.0, static_cast<f64>(bob), 0.0},
                                      1.0f, coin.centre.z);
                            }
                        });

    // A coin taken at `taken_at` pops, riding along with the plane while it
    // flies: once the game is over, the plane stops, and so do they, where
    // it stopped. A coin is taken at the end of a step, a little ahead of
    // the blended time drawn: its pop starts at once, never a frame without
    // the coin.
    const Seconds pop   = look.pop_swell + look.pop_vanish;
    const Seconds flown = time - context_.ended;
    const auto    burst = [&](Vec3d centre, Seconds taken_at, u64 seed) {
        const Seconds since  = std::max(time - taken_at, 0.0);
        const Seconds ridden = std::max(flown - taken_at, 0.0);
        if (since >= static_cast<Seconds>(look.sparks.lifetime)) {
            return;
        }
        const Vec3d at =
            path_.place(centre) + Vec3d{
                                      0.0,
                                      static_cast<f64>(bob),
                                      static_cast<f64>(speed * look.ride_along) * ridden,
                                  };
        if (since < look.pop_swell) {
            const f32 t = anim::ease(anim::Ease::QuadOut, static_cast<f32>(since / look.pop_swell));
            place(at, lerp(1.0f, look.pop_scale, t), centre.z);
        } else if (since < pop) {
            const f32 t = anim::ease(anim::Ease::QuadIn,
                                     static_cast<f32>((since - look.pop_swell) / look.pop_vanish));
            place(at, lerp(look.pop_scale, 0.0f, t), centre.z);
        }
        if (spark_.mesh == gfx::kNoMesh) {
            return;
        }
        // A flat star facing the camera, the same one for a coin each frame.
        ParticleEffect sparks{.burst = look.sparks, .meshes = {.looks = {spark_}, .count = 1}};
        sparks.burst.normal = to_vec3(eye - at);
        particles_.burst(sparks, seed, static_cast<f32>(since),
                         [&](ModelRef mesh, const anim::Spark& spark) {
                             add_particle(mesh, at + to_vec3d(spark.offset), rotation_at(centre.z),
                                          eye, spark.size);
                         });
    };

    // A coin taken by the magnet at `taken_at` (C25): it flies into the
    // plane, shrinking.
    const auto fly_in = [&](Vec3d centre, Seconds taken_at) {
        const PowerUpLook& magnet = power_up_look_;
        const Seconds      since  = std::max(time - taken_at, 0.0);
        if (since < magnet.attract_time) {
            const f32 t =
                anim::ease(anim::Ease::QuadIn, static_cast<f32>(since / magnet.attract_time));
            centre = path_.place(centre);
            place(centre + ((plane - centre) * static_cast<f64>(t)),
                  lerp(1.0f, magnet.attract_scale, t), centre.z);
        }
    };

    // The afterburner's coins up there (C25 T5): lines along the lanes.
    if (const world::SkyCoins* sky = context_.sky_coins; sky != nullptr) {
        sky->for_each_between(
            plane.z - kBehind, plane.z + static_cast<f64>(frame_.fog.end),
            [&](u32 /*index*/, Vec3d centre) {
                place(path_.place(centre) + Vec3d{0.0, static_cast<f64>(bob), 0.0}, 1.0f, centre.z);
            });
        sky->for_each_recent([&](const world::SkyCoins::Taking& taking) {
            if (taking.attracted) {
                fly_in(sky->centre(taking.index), taking.time);
            } else {
                burst(sky->centre(taking.index), taking.time, mix64(0x5C1Cu, taking.index));
            }
        });
    }

    if (taken == nullptr) {
        return;
    }
    taken->for_each_recent([&](const world::TakenCoins::Taking& taking) {
        const world::Coin* coin = world.coin(taking.coin);
        if (coin == nullptr) {
            return;
        }
        if (taking.attracted) {
            fly_in(coin->centre, taking.time);
            return;
        }
        burst(coin->centre, taking.time,
              (taking.coin.block << 16u) ^ static_cast<u64>(taking.coin.index));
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

void SceneView::follow_bumps(const sim::Flight& flight, const FrameContext& context, Vec3d plane,
                             Seconds time, const CraftLook& look, const Box& plane_box) noexcept {
    const BumpCounts counts{
        .edge    = flight.edge_bumps,
        .side    = flight.side_bumps,
        .counted = context.bumps + context.forgiven,
    };
    const std::optional<BumpCounts> before = bump_counts_;
    bump_counts_                           = counts;
    if (!before) {
        return;
    }
    // A wall kick carries the character farther sideways than the box's
    // width. Keep the sparks on the struck side throughout the recoil.
    const auto sparks = [&](f32 side) {
        Vec3d origin = plane;
        if (look.articulated()) {
            origin   = plane + plane_box.center();
            origin.x = side > 0 ? plane_box.max.x : plane_box.min.x;
        } else if (const auto tips = look.trail_points(); tips.size() >= 2) {
            origin = craft_point(look, tips[side > 0 ? 0 : 1], plane, attitude_.rotation());
        }
        // A character strikes near the edge of a portrait screen. Scatter
        // up and back into view from that flank, even at peak recoil.
        Vec3 way = action_look_.sparks.normal;
        way.x *= side;
        if (look.articulated()) {
            way = normalize(Vec3{-0.25f * side, 0.85f, -0.5f});
        }
        particles_.emit(
            {
                .effect     = static_cast<u32>(ActionBurst::Sparks),
                .origin     = origin,
                .normal     = way,
                .relative_x = look.articulated(),
            },
            time, mix64(std::bit_cast<u64>(flight.distance), counts.edge + counts.side));
    };
    if (counts.edge != before->edge) {
        const f32 side = flight.last_bump == sim::Command::Left ? 1.0f : -1.0f;
        camera_.shake(side);
        sparks(side);
    }
    if (counts.side != before->side) {
        // Thrown away from what it hit: jolted towards it.
        attitude_.jolt(-flight.last_side_bump);
        camera_.shake(-flight.last_side_bump);
        sparks(-flight.last_side_bump);
    }
    // A bump the rules counted without hitting the wall or a side (a
    // debug bump, a forgiven front contact): a smaller shake (C18).
    if (counted_only(before, counts)) {
        camera_.shake((counts.counted & 1u) != 0 ? 1.0f : -1.0f, camera_.settings().bump_shake);
    }
}

void SceneView::follow_hops(const sim::Flight& flight, Vec3d plane, Seconds time) noexcept {
    const std::optional<sim::Hop> before = last_hop_;
    last_hop_                            = flight.hop;
    if (!before) {
        return;
    }
    if (flight.hop == sim::Hop::Air) {
        if (*before != sim::Hop::Air && flight.air_phase == sim::AirPhase::Rise) {
            jump_ = time;
        }
        landing_.reset();
    } else if (*before == sim::Hop::Air) {
        jump_.reset();
        if (flight.hop == sim::Hop::None) {
            landing_ = time;
        }
    }
    const std::optional<ActionBurst> burst = hop_burst(*before, flight.hop, flight.air_phase);
    if (!burst) {
        return;
    }
    const ParticleEffect& effect = actions_.at(static_cast<usize>(*burst));
    const f32 offset = *burst == ActionBurst::DuckPuff ? action_look_.over : -action_look_.under;
    particles_.emit(
        {
            .effect = static_cast<u32>(*burst),
            .origin = plane + Vec3d{0.0, static_cast<f64>(offset), 0.0},
            .normal = effect.burst.normal,
        },
        time, mix64(std::bit_cast<u64>(flight.distance), static_cast<u64>(*burst)));
}

std::optional<u64> SceneView::follow_explosion(const FrameContext& context, bool captured,
                                               f64 distance) noexcept {
    const bool exploding = context.crash.has_value() && !captured;
    const bool started   = exploding && !exploded_;
    exploded_            = exploding;
    flash_               = 0.0f;
    if (!exploding) {
        return std::nullopt;
    }
    // The same explosion for the same crash: seeded by where it happened.
    const u64 seed = mix64(std::bit_cast<u64>(distance));
    if (started) {
        camera_.crash((seed & 1u) != 0 ? 1.0f : -1.0f, explosion_look_.shake,
                      explosion_look_.recoil);
    }
    flash_ = flash_opacity(static_cast<f32>(context.ended), explosion_look_);
    return seed;
}

void SceneView::add_wind(f64 distance, f32 speed, f32 speed_factor, f32 boost) noexcept {
    const f32 density = std::max(wind_density(speed_factor, wind_), boost);
    if (density <= 0.0f) {
        return;
    }
    // Under the boost, more streaks: those past `count` join in (never
    // fewer, whatever the settings say).
    WindLinesSettings wind = wind_;
    const u32         more = std::max(wind_.boosted_count, wind_.count) - wind_.count;
    wind.count = wind_.count + static_cast<u32>(std::lround(static_cast<f32>(more) * boost));
    for (u32 i = 0; i < wind.count; ++i) {
        const std::optional<WindLine> line =
            wind_line(i, distance, speed, density, rig_.camera, wind);
        if (!line || line->length <= 0.0f) {
            continue;
        }
        add_unshadowed(streak_, line->centre, line->rotation, line->thickness,
                       line->length / line->thickness);
    }
}

void SceneView::add_explosion(Vec3d centre, Seconds since, u64 seed, Vec3d eye) noexcept {
    const ExplosionLook& look = explosion_look_;
    // Slowed down at first (decision 5): the explosion's time only.
    const f32 time =
        slowed_time(static_cast<f32>(since), look.slow_rate, static_cast<f32>(look.slow_ramp));
    for (usize i = 0; i < explosion_.size(); ++i) {
        particles_.burst(
            explosion_.at(i), mix64(seed, i), time, [&](ModelRef mesh, const anim::Spark& spark) {
                add_particle(mesh, centre + to_vec3d(spark.offset), spark.spin, eye, spark.size);
            });
    }
}

void SceneView::spin(const FrameContext& context, f32 played) noexcept {
    // The game waits under the title and in the shop: the real time there.
    const f64 real  = spin_now_ ? std::clamp(context.now - *spin_now_, 0.0, 0.1) : 0.0;
    spin_now_       = context.now;
    const bool menu = context.shot == CameraShot::Title || context.shot == CameraShot::Hangar;
    spin_time_ += menu ? real : static_cast<f64>(played);
}

// The animations' step: the time played since the last frame, and the
// take-off's (C13 T3: the simulation waits meanwhile). A new game (its play
// time goes back) starts them afresh.
f32 SceneView::animation_step(Seconds play_time, std::optional<Seconds> takeoff) noexcept {
    if (last_play_time_ && play_time < *last_play_time_) {
        // A new game: its plane starts afresh.
        attitude_ = PlaneAttitude{attitude_.settings()};
        camera_   = RunnerCamera{camera_.settings()};
        escort_   = JetEscort{escort_.settings()};
        bump_counts_.reset();
        last_hop_.reset();
        jump_.reset();
        landing_.reset();
        particles_.clear();
        trails_.clear();
        tassels_.clear();
        carpet_motion_ = {};
        runner_        = {};
        exploded_      = false;
        last_play_time_.reset();
        last_takeoff_.reset();
    }
    const Seconds played = last_play_time_ ? std::fmax(play_time - *last_play_time_, 0.0) : 0.0;
    const Seconds rolled =
        takeoff && last_takeoff_ ? std::fmax(*takeoff - *last_takeoff_, 0.0) : 0.0;
    last_play_time_ = play_time;
    last_takeoff_   = takeoff;
    return static_cast<f32>(played + rolled);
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
    const f32     dt        = animation_step(play_time, context.takeoff);

    spin(context, dt);

    // The craft (C33), its livery (C15): the one drawn before until it is
    // on the GPU, its points with it.
    const ModelRef   plane_model = craft_model(models_, context.plane_craft, plane_shown_);
    const CraftLook& plane_look  = plane_shown_;

    attitude_.update(velocity, flight.edge_bumps, flight.last_bump, dt);
    // Alive in flight (C18, decision 7): on the time played, frozen by a
    // pause; none during the take-off (no time played yet).
    attitude_.live(static_cast<f32>(play_time), speed_factor);
    follow_bumps(flight, context, plane, play_time, plane_look, simulation.collision().plane_box);
    follow_hops(flight, plane, play_time);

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

    // The take-off (C13 T3, decisions 15 and 16): from the runway up to
    // where the simulation's flight starts; the camera follows the climb
    // a little late, and not all of it; it widens with the speed peak.
    std::optional<TakeoffPose> takeoff;
    std::optional<f32>         camera_height;
    // The afterburner's boost (C25), 0 to 1: the camera widens a little
    // more, the wind thickens, the flames stretch.
    const f32 boost        = blend(previous.flight.soar_share(simulation.settings()),
                                   flight.soar_share(simulation.settings()));
    f32       camera_speed = speed_factor + boost;
    if (context.takeoff) {
        const TakeoffFrame frame =
            takeoff_frame(*context.takeoff, context.takeoff_time, world.runway(), plane, floor_y,
                          plane_look, context.aspect, simulation.settings(), takeoff_look_);
        takeoff       = frame.pose;
        camera_height = frame.camera_height;
        camera_speed  = frame.speed_factor;
        plane.z -= static_cast<f64>(frame.pose.behind);
        plane.y -= static_cast<f64>(frame.pose.below);
    }

    // A crash into something (not the jets' capture) blows the plane up
    // (C18): the camera is kicked once, the flash fades out.
    const std::optional<u64> explosion = follow_explosion(context, captured, flight.distance);

    // The camera does not follow the impact with the wall: the plane is
    // seen leaving its lane.
    const f32   impact = blend(previous.flight.impact.value(), flight.impact.value());
    const Vec3d followed{plane.x - impact, plane.y, plane.z};
    // The afterburner (C25 T5): up there and on the way, the camera frames
    // the plane as if it rode there, its spring easing the climb and the
    // descent (C04).
    const bool soaring = soars(previous.flight, flight);
    rig_ =
        camera_.update(followed, soaring_floor(soaring, floor_y, plane.y, lanes), camera_speed, dt,
                       context.aspect, context.safe, frame_.fog.end, lanes, camera_height, soaring);
    frame_turn(rig_, followed, context, plane_look);
    // The shop (C15): the plane parked in the hangar, tail first, its nose
    // out towards the runway (heading -x), its wheels on the deck; drawn
    // there as the camera glides to it, and on the runway until it is there.
    // It wears the livery looked at, the runway's the one worn: back from
    // the shop, each keeps its own all along the glide.
    const ModelRef       parked_model = craft_model(models_, context.parked_craft, parked_shown_);
    const world::Hangar& hangar       = world.runway().hangar;
    const Vec3d          parked       = parked_centre(hangar, parked_shown_, hangar_camera_);
    const f32            parked_yaw   = preview_angle(hangar, parked_shown_, hangar_camera_);
    const std::optional<f32> glide    = title_glide_of(context, title_camera_);
    const f64 behind = present(context, glide, plane, parked,
                               hangar_frame(context, parked_model, parked_shown_, parked_yaw));
    path_.follow(world, plane.z, frame_.fog.end);
    const Vec3d      course    = plane;
    const Quat       turn      = follows_race(context, captured)
                                     ? crossing_.apply(path_, flight, play_time, plane, rig_)
                                     : Quat{};
    const CameraRig& rig       = rig_;
    frame_.camera              = rig.camera;
    const Mat4 view_projection = rig.camera.view_projection(clip_depth_);
    // The curvature starts `curvature_start` metres ahead of the plane,
    // along the run (C16 T7): the same whatever the lane, the camera's lag.
    frame_.bend.start = ambiance_.curvature_start + static_cast<f32>(followed.z - rig.eye.z);
    list_.begin(Frustum::from(view_projection, clip_depth_), frame_.bend);
    // A recycled placeholder id must not carry a pickup's glow into the
    // scenery. Only the effect meshes keep their ids for the entire scene.
    std::ranges::fill(std::span(glow_).subspan(kEffectMeshes), 0.0f);
    particles_.begin();

    // The sun's shadows (C16 T4): the box around the plane seen from the
    // sun, and everything in that view casts.
    const f32 strength =
        shadow_quality_.map_size > 0 || shadow_quality_.blob ? ambiance_.shadow_strength : 0.0f;
    const Vec3d     lit = plane + ((parked - plane) * static_cast<f64>(shop_share_));
    const SunShadow sun = sun_shadow(lit, rig.eye, frame_.lighting.sun_direction, shadow_settings_,
                                     renderer_.shadow_size(), clip_depth_);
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
        .color  = mist_,
    };

    // Blown up, the plane is gone (C18, decision 4).
    std::optional<Quat> flying; // its turn, while it flies on (C18: its trails)
    Vec3d               flying_centre = plane;
    CraftPose           flying_pose;
    if (const ModelRef model = plane_model;
        model.mesh != gfx::kNoMesh && !explosion && shop_share_ < 1.0f) {
        Quat        rotation = turn * attitude_.rotation();
        Vec3d       centre   = plane;
        CraftMotion motion;
        if (takeoff) {
            // Nose up about its wheels, as in the gallery: level at the end.
            rotation = flight_rotation(0.0f, takeoff->pitch, 0.0f);
            const Vec3 base{0.0f, plane_look.centre.y, 0.0f};
            centre = centre + (base - (rotation * base));
        } else if (captured) {
            // It surrenders: wings levelled, the nose a little down.
            const f32 keep = 1.0f - taken.level;
            rotation = flight_rotation(attitude_.bank() * keep, attitude_.pitch() + taken.pitch,
                                       attitude_.yaw() * keep);
        } else {
            motion = craft_motion(plane_look, simulation, blend, plane, jump_, landing_, play_time);
            ride_carpet(lanes, play_time, velocity, boost, dt, motion, centre, rotation);
            flying        = rotation;
            flying_centre = centre;
        }
        flying_pose = craft_pose(plane_look, play_time, spin_time_, motion);
        add_craft(model, plane_look, centre, rotation, rig.eye, flying_pose);
        if (shadow_quality_.blob && renderer_.shadow_size() == 0) {
            frame_.shadow.blob_centre = relative_to(centre, rig.eye);
            frame_.shadow.blob_radius = shadow_radius(plane_look, model);
        }
    }

    if (shop_share_ > 0.0f) {
        add_parked(parked_model, parked_shown_, parked, parked_yaw, rig.eye);
    }
    if (explosion) {
        // From the craft's own centre of it (C33 decision 6).
        add_explosion(craft_point(plane_look, plane_look.explosion, plane, attitude_.rotation()),
                      context.ended, *explosion, rig.eye);
    }
    // The actions' feedback (C18, T5): trails off the wingtips in a move,
    // puffs and sparks riding along with the plane.
    add_trails(plane_look, flying, flying_centre, velocity,
               flight.hop == sim::Hop::Air || flight.soar != sim::Soar::None, play_time, rig.eye);
    if (flying) {
        add_wake(world, plane, lanes.ground_height, rig.eye);
    }
    add_afterburner(plane_look, flying_pose, flying, flying_centre, play_time, boost, rig.eye);
    particles_.draw_emitted(
        play_time, actions_, plane.x, [&](ModelRef mesh, Vec3d origin, const anim::Spark& spark) {
            add_unshadowed(
                mesh,
                relative_to(riding(origin, plane.z, action_look_.ride) + to_vec3d(spark.offset),
                            rig.eye),
                spark.spin, spark.size);
        });
    add_jets(simulation, blend(previous.time, current.time), plane, rig.eye, context, dt);
    add_world(world, plane.z, behind, rig.eye);
    add_crossing_motion(world, plane, rig.eye, play_time);
    add_coins(world, course, flight.speed, play_time, rig.eye);
    add_power_ups(world, course, flight.speed, play_time, rig.eye);
    frame_.bubble = {};
    if (!explosion && !captured) {
        add_shield(flying_centre, play_time, rig.eye);
    }
    // The wind (C18, decision 8): in flight only, on the race camera.
    if (!context.takeoff && !context.crash && context.ended <= 0.0 && !glide) {
        add_wind(blend(previous.flight.distance, flight.distance),
                 blend(previous.flight.speed, flight.speed), speed_factor, boost);
    }

    particles_.finish();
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
    renderer_.draw(frame_, list_, meshes_, emphasized_, glow_);
    gfx::RenderCounters        counters = renderer_.counters();
    const gfx::RenderCounters& shadow   = renderer_.shadow_counters();
    counters.draw_calls += shadow.draw_calls;
    counters.triangles += shadow.triangles;
    stats_.record(list_.stats(), counters, context_.frame_time, context_.now);
}

} // namespace g2t::view
