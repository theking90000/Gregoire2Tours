#pragma once

#include <g2t/anim/burst.hpp>
#include <g2t/anim/interpolate.hpp>
#include <g2t/assets/library.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/gfx/device.hpp>
#include <g2t/gfx/draw_list.hpp>
#include <g2t/gfx/mesh.hpp>
#include <g2t/gfx/scene_renderer.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/action_effects.hpp>
#include <g2t/view/carpet.hpp>
#include <g2t/view/craft_look.hpp>
#include <g2t/view/crossing_flight.hpp>
#include <g2t/view/crossing_path.hpp>
#include <g2t/view/explosion.hpp>
#include <g2t/view/jet_escort.hpp>
#include <g2t/view/model_cache.hpp>
#include <g2t/view/particles.hpp>
#include <g2t/view/plane_attitude.hpp>
#include <g2t/view/render_stats.hpp>
#include <g2t/view/runner_camera.hpp>
#include <g2t/view/sun_shadow.hpp>
#include <g2t/view/takeoff.hpp>
#include <g2t/view/title_camera.hpp>
#include <g2t/view/wind_lines.hpp>
#include <g2t/view/wing_trails.hpp>
#include <g2t/world/ambiance.hpp>
#include <g2t/world/decor.hpp>
#include <g2t/world/world.hpp>

#include <array>
#include <optional>

namespace g2t::view {

// The plane's model: the standard livery (C15: Aerolis), essential; its
// collision box is every craft's (C33 decision 2).
inline constexpr AssetId kPlaneModel = kAirlinerLook.model;

// A wind rotor in the frame of its support. The world position seeds
// only its phase, never the route or the stream of model variants.
[[nodiscard]] PartPose rotor_pose(const world::Rotor& rotor, Vec3d support, Seconds time) noexcept;

// Keep the craft's previous body and attachment points together until the
// requested body is on the GPU. Shared by the runway and the hangar.
[[nodiscard]] ModelRef craft_model(const ModelCache& models, const CraftLook& wanted,
                                   CraftLook& shown) noexcept;

struct FrameContext {
    f32  aspect = 1.0f;      // width / height of the screen
    Rect safe   = kUnitRect; // platform::safe_rect()
    // Between the starts of the last two frames, unsmoothed: what the
    // player saw, hitches included. For the statistics only.
    Seconds frame_time = 0.0;
    Seconds now        = 0.0; // platform clock: smoothing, statistics
    // How far the crash has played out (C06), 0 to 1, blended; 1 once the
    // game is over. Nullopt while the plane flies. Unless the jets capture
    // the plane (`escort`), it blows up (C18), from `ended`.
    std::optional<f32> crash;
    // How long the game has been over (C10): crashing, then over, blended;
    // 0 while it flies. The animations go on on it once the simulation has
    // stopped (the jets' capture, their falling back), frozen by a pause.
    Seconds ended = 0.0;
    // Bumps counted by the rules, and front contacts they forgave (C18: a
    // new one shakes the camera a little, if the flight's own bumps did
    // not already).
    u32 bumps    = 0;
    u32 forgiven = 0;
    // The fighter jets' chase (C10), from the rules: nullopt while absent.
    std::optional<EscortFrame> escort;
    // The coins this game has taken (C11), from the rules: not drawn where
    // they were, the latest popping. Null: none taken.
    const world::TakenCoins* taken = nullptr;
    // The power-ups (C25), from the rules: those taken (null: none), the
    // shield's seconds left (0: none) and when it broke, on the play time
    // (-1: it has not).
    const world::TakenPowerUps* taken_power_ups = nullptr;
    Seconds                     shield_left     = 0.0;
    Seconds                     shield_broke    = -1.0;
    CarpetFrame                 carpet{};
    // The afterburner (C25 T5): its seconds left (0: none), its coins up
    // there (null: none).
    Seconds                afterburner_left = 0.0;
    const world::SkyCoins* sky_coins        = nullptr;
    // The take-off (C13 T3), from the rules: seconds into it, blended (0
    // while the plane waits on its runway, before it), and how long it
    // lasts. Nullopt once the plane flies (or for a game without one).
    std::optional<Seconds> takeoff;
    Seconds                takeoff_time = 1.2;
    // The camera (C13 T4): the title's presentation while the game waits
    // under the title screen, its glide to the race camera along the
    // take-off of a game started from it, or the race camera.
    CameraShot shot = CameraShot::Race;
    // The plane's craft and livery (C15, C33): its model, loaded on demand;
    // until it is on the GPU, the craft drawn before (its points with it).
    // `parked_craft`: the one parked in the shop's hangar (the craft and
    // livery looked at), drawn while the camera is there or on its way,
    // both ways.
    CraftLook plane_craft  = kAirlinerLook;
    CraftLook parked_craft = kAirlinerLook;
    // The shop (CameraShot::Hangar): the part of the screen the parked
    // craft fills, whole (normalized, y down; view::ShopLayout::plane_room,
    // C33 T5); none: C15's framing.
    std::optional<Rect> plane_room;
};

// The fighter jets' (C10): not essential, it streams in after the first
// screen; until it has arrived, the jets are not drawn.
inline constexpr AssetId kChaserModel = asset_id("plane.chaser");

// The coins' model (C11): essential, there from the first segments.
inline constexpr AssetId kCoinModel = asset_id("pickup.coin");

// How the coins move (C11, decision 7), computed from the time played and
// the instant each was taken: no animation state per coin. All turn at the
// same pace, each a little further on than the one before it (a golden
// wave down a line, never all edge-on: T5), bobbing together. A coin taken pops: it
// swells, then shrinks to nothing, while golden sparks burst out of it;
// the pop rides along with the plane (left where the coin was, it would be
// behind the camera within a tenth of a second at the top speed).
struct CoinLook {
    f32 turns_per_second = 1.0f;
    // Each coin a little further on in its turn than the one before it
    // along z (a wave down a line): of a turn, per spacing.
    f32 wave_per_coin = 0.125f;
    // Their gold (coins and sparks) gives off this share of its colour,
    // unlit, and takes the full rim light: bright even under a low sun.
    f32                 glow       = 0.45f;
    f32                 bob        = 0.6f; // m, up and down
    Seconds             bob_period = 1.6;
    f32                 pop_scale  = 1.4f; // at its biggest
    Seconds             pop_swell  = 0.1;  // to its biggest
    Seconds             pop_vanish = 0.12; // then to nothing
    f32                 ride_along = 1.0f; // of the plane's speed the pop keeps
    anim::BurstSettings sparks{
        .count    = 8,
        .speed    = 60.0f,
        .drag     = 8.0f,
        .lifetime = 0.35f,
        .size     = 2.2f, // m across, at the start
        .jitter   = 0.35f,
        .normal   = {0.0f, 0.0f, 1.0f}, // set towards the camera
    };
};

// How the power-ups look (C25, decisions 5, 8 and 12): each turns and bobs
// in its ring (pickup.halo), the ring always facing the camera; taken, both
// swell and vanish while sparks burst out (as a coin's, bigger). The coins
// the magnet takes fly to the plane. The shield is an energy bubble around
// the plane, blinking its last seconds, bursting into shards when it
// breaks. Computed from the time played and the instants of the rules: no
// state per power-up.
struct PowerUpLook {
    f32     turns_per_second = 0.6f;
    f32     bob              = 1.2f; // m, up and down
    Seconds bob_period       = 1.8;
    // Their colours given off, unlit (as the coins' gold): the ring's white
    // stays white in the shade (T1).
    f32                 glow       = 0.3f;
    f32                 halo_glow  = 0.6f;
    f32                 pop_scale  = 1.5f;
    Seconds             pop_swell  = 0.12;
    Seconds             pop_vanish = 0.16;
    anim::BurstSettings sparks{
        .count    = 14,
        .speed    = 90.0f,
        .drag     = 7.0f,
        .lifetime = 0.5f,
        .size     = 3.2f,
        .jitter   = 0.35f,
        .normal   = {0.0f, 0.0f, 1.0f}, // set towards the camera
    };
    // A coin the magnet takes flies to the plane, shrinking.
    Seconds attract_time  = 0.25;
    f32     attract_scale = 0.4f;
    // The shield (decision 21): an energy bubble around the plane's centre
    // (gfx::Bubble: its edge glows, its centre stays clear, it ripples),
    // swelling in when taken; it blinks its last seconds, and breaking, it
    // swells away while blue shards burst from it.
    f32 shield_radius = 28.0f; // m: the plane's wingspan is 46 m
    // Its centre below the plane's (whose bounds hold the high tail fin):
    // around the fuselage and the wings.
    f32                 shield_lift = -3.0f;
    gfx::Color          shield_color{0.12f, 0.5f, 1.0f}; // linear: a light blue
    f32                 shield_sharpness      = 2.6f;
    f32                 shield_ripple         = 0.55f;
    f32                 shield_core           = 0.10f;
    f32                 shield_breathe        = 0.025f; // of its radius, in and out
    Seconds             shield_breathe_period = 1.1;
    Seconds             blink_last            = 2.0;
    Seconds             blink_period          = 0.25;
    f32                 blink_low             = 0.25f; // its opacity when blinked off
    Seconds             shield_burst          = 0.25;
    f32                 shield_burst_scale    = 1.6f;
    anim::BurstSettings shield_shards{
        // Flung out across the view from its outline, tumbling.
        .count     = 28,
        .speed     = 70.0f,
        .drag      = 3.5f,
        .lifetime  = 0.6f,
        .size      = 2.6f,
        .jitter    = 0.5f,
        .normal    = {0.0f, 0.0f, -1.0f}, // set towards the camera
        .shape     = anim::BurstShape::Ring,
        .start_out = 26.0f,
        .death     = 0.2f,
        .spin      = 2.0f,
    };
    // The afterburner (decision 9): a big flame out of each engine's nozzle
    // (the craft's, CraftLook::nozzles, C33) while it acts, a burst every
    // `flame_period` riding along with the plane, hot white to red over its
    // life; the wingtip trails (C18) as it climbs and comes down.
    Seconds             flame_period  = 0.03;
    f32                 flame_stretch = 1.5f; // its speed out of the nozzle, at the full boost
    anim::BurstSettings flame{
        .count        = 6,
        .speed        = 120.0f,
        .drag         = 1.0f,
        .lifetime     = 0.2f,
        .size         = 3.4f,
        .jitter       = 0.25f,
        .normal       = {0.0f, 0.0f, -1.0f}, // set behind the plane
        .shape        = anim::BurstShape::Cone,
        .spread       = 0.07f,
        .emit         = 0.03f,
        .life_jitter  = 0.35f,
        .swell        = 0.2f,
        .birth        = 0.7f,
        .death        = 0.05f,
        .spin         = 1.0f,
        .stages       = 3,
        .stage_jitter = 0.15f,
    };
    std::array<u32, 3> flame_colors{0xFFFBEA, 0xFFD25A, 0xFF8C2E};
    std::array<f32, 3> flame_glow{1.0f, 0.9f, 0.7f};
};

// The 3D world as the player sees it (C01). The plane flies where the
// simulation says, leaning into its moves (PlaneAttitude), jolted by its
// bumps, blowing up in a crash (C18, ExplosionLook), followed by the runner's camera (C05),
// escorted by the chase's fighter jets after a bump (C10), through the
// generated world (C07): its pieces (towers, long buildings,
// masts, helicopters, cranes) and the decor towers under the grid and
// beside it, lit, fogged into the sky with distance and into the height fog
// downwards. A simulation that starts again (a new game: its play time goes
// back) starts the animations again.
//
// The sun's shadows (C16 T4, decision 3), a quality chosen at startup
// (--shadows=, ?shadows=): a shadow map of `map_size` texels (0: none), or
// without one the fallback, a soft round shadow under the plane (`blob`).
struct ShadowQuality {
    u32  map_size = 2048;
    bool blob     = false;
};

// Owns everything the world needs on the GPU (meshes, draw lists, renderer).
// Per frame: update() and prepare() before the pass (prepare() draws the
// shadow map, a pass of its own), render() inside it.
class SceneView {
public:
    // Sparks, streak, shield shard and puff, two strips of carpet, plus
    // each explosion and flame color.
    static constexpr usize kEffectMeshes =
        5 + 2 + ExplosionLook{}.fire.size() + ExplosionLook{}.smoke.size() +
        ExplosionLook{}.debris.size() + PowerUpLook{}.flame_colors.size();
    static constexpr u32 kMaxMeshes    = gfx::Device::kMeshCapacity;
    static constexpr u32 kMaxInstances = 4096;

    explicit SceneView(const gfx::Device& device, ShadowQuality shadows = {});

    // Uploads the models that arrived.
    void update(const assets::Library& library);

    // The biome's light, sky and fogs (C16), read from its ambiance file;
    // until then, the renderer's defaults.
    void set_ambiance(const world::Ambiance& ambiance) noexcept {
        set_ambiance(ambiance, ambiance, 0.0f);
    }
    void set_ambiance(const world::Ambiance& from, const world::Ambiance& to, f32 t) noexcept;

    // A quality profile's part (C20 T3), between frames: the sun's shadows
    // (a new map) and the particles' budget.
    void set_quality(ShadowQuality shadows, u32 particles);

    // The sky at the top of the screen, for the web page around the canvas
    // (C16 T6): linear.
    [[nodiscard]] gfx::Color page_color() const noexcept {
        return gfx::sky_gradient(frame_.sky, 0.35f);
    }

    // The colour the frame is cleared to (the sky covers it).
    [[nodiscard]] gfx::Color clear_color() const noexcept { return frame_.sky.horizon; }

    // The frame: the plane, the camera, what is in view and what casts a
    // shadow, then the shadow map. Before the frame's pass. `blend` mixes
    // the simulation's previous and current states; `world` is the one the
    // simulation flies over.
    void prepare(const sim::Simulation& simulation, anim::StateBlend blend,
                 const world::World& world, const FrameContext& context) noexcept;

    // Draws what prepare() gathered, inside the frame's pass.
    void render() noexcept;

    // What the frames drew and how long they took (C19's counter reads it).
    [[nodiscard]] const RenderStatsLog& stats() const noexcept { return stats_; }

    // The white flash of a crash's explosion over the frame (C18): the
    // opacity of the interface's veil, 0 for none.
    [[nodiscard]] f32 flash() const noexcept { return flash_; }

    // The particles of the last frame, within their budget (C18).
    [[nodiscard]] const Particles::Stats& particle_stats() const noexcept {
        return particles_.stats();
    }

    // The camera of the last render() (C19's debug drawings use it).
    [[nodiscard]] const CameraRig& camera_rig() const noexcept { return rig_; }

private:
    // `emphasized`: the plane and the obstacles, which take the full rim
    // light (C16 T5).
    void add(ModelRef model, Vec3d position, Quat rotation, Vec3d eye, f32 stretch = 1.0f,
             bool emphasized = false, f32 scale = 1.0f) noexcept;
    // Into the frame's list only, casting no shadow (C18: wind, trails,
    // the actions' bursts); `position` relative to the eye.
    void add_unshadowed(ModelRef model, Vec3 position, Quat rotation, f32 scale,
                        f32 stretch = 1.0f) noexcept;
    // A particle of a coin's sparks or the explosion (C18): full rim light,
    // casting no shadow (T6: tiny, short-lived, they spared the shadow pass
    // a draw call per look in view).
    void add_particle(ModelRef model, Vec3d position, Quat rotation, Vec3d eye, f32 size) noexcept;
    // A streak from `from` to `to`, `thickness` across (C18: trails).
    void add_streak(ModelRef model, Vec3d from, Vec3d to, f32 thickness, Vec3d eye) noexcept;
    void make_carpet();
    void add_carpet_tear(Vec3d base, Seconds time, Vec3d eye) noexcept;
    void ride_carpet(const sim::Lanes& lanes, Seconds time, Vec2 velocity, f32 boost, f32 dt,
                     CraftMotion& motion, Vec3d& centre, Quat& rotation) noexcept;
    void add_carpet(const CarpetRide& ride, Vec3d base, Seconds time, Vec3d eye) noexcept;
    void make_explosion();
    void make_actions();
    [[nodiscard]] f32 animation_step(Seconds play_time, std::optional<Seconds> takeoff) noexcept;
    // The spinning parts' clock (C33) on by `played` (the animations' step)
    // in a game, by the real time under the title and in the shop.
    void spin(const FrameContext& context, f32 played) noexcept;
    // A craft's `body` turned by `rotation` about the point the flight puts
    // at `centre` (CraftLook::centre), its moving parts with it.
    void add_craft(ModelRef body, const CraftLook& look, Vec3d centre, Quat rotation, Vec3d eye,
                   const CraftPose& poses) noexcept;
    void add_rotor(const world::Rotor& rotor, Vec3d position, Quat turn, Vec3d eye) noexcept;
    // A point of the craft (its own terms) where it flies, centred at
    // `centre`, turned by `rotation`.
    [[nodiscard]] static Vec3d craft_point(const CraftLook& look, Vec3 point, Vec3d centre,
                                           Quat rotation) noexcept;
    // The title's camera along its glide, and on the way to the shop's
    // (C15: the plane parked at `parked`), over the race camera's rig (the
    // plane at `plane`): the metres to draw behind it.
    // `framed`: how the parked craft fills the shop's room (C33 T5).
    [[nodiscard]] f64 present(const FrameContext& context, std::optional<f32> glide, Vec3d plane,
                              Vec3d parked, const std::optional<HangarFrame>& framed) noexcept;
    // How the parked craft `model` (its centre `look.centre`, turned `yaw`)
    // fills the shop's room; its sphere eased from the last craft's, on
    // the real time (before present() takes this frame's).
    [[nodiscard]] std::optional<HangarFrame> hangar_frame(const FrameContext& context,
                                                          ModelRef model, const CraftLook& look,
                                                          f32 yaw) noexcept;
    // The plane parked in the shop's hangar, its centre at `centre` (C15).
    void add_parked(ModelRef model, const CraftLook& look, Vec3d centre, f32 yaw,
                    Vec3d eye) noexcept;
    // `behind`: metres drawn behind the plane.
    void add_crossing_motion(const world::World& world, Vec3d plane, Vec3d eye,
                             Seconds time) noexcept;
    void add_scenery(const world::DecorPiece& piece, const world::BiomeScene& scene,
                     const CourseFrame& frame, Vec3d eye) noexcept;
    void add_banks(const world::World& world, f64 from, f64 to, Vec3d eye) noexcept;
    void add_interlude(std::string_view from, std::string_view to, f64 edge, Vec3d eye) noexcept;
    void add_world(const world::World& world, f64 plane_z, f64 behind, Vec3d eye) noexcept;
    void add_coins(const world::World& world, Vec3d plane, f32 speed, Seconds time,
                   Vec3d eye) noexcept;
    // The lit power-ups in their rings, the latest taken popping (C25).
    void add_power_ups(const world::World& world, Vec3d plane, f32 speed, Seconds time,
                       Vec3d eye) noexcept;
    // The shield's bubble around the plane at `centre`, and its burst (C25).
    void add_shield(Vec3d centre, Seconds time, Vec3d eye) noexcept;
    // The afterburner's flames out of the plane at `centre` turned by
    // `rotation` (none: not flying), at `time` played (C25 T5).
    void add_afterburner(const CraftLook& craft, const CraftPose& pose,
                         std::optional<Quat> rotation, Vec3d centre, Seconds time, f32 boost,
                         Vec3d eye) noexcept;
    void make_afterburner();
    void add_jets(const sim::Simulation& simulation, Seconds time, Vec3d plane, Vec3d eye,
                  const FrameContext& context, f32 dt) noexcept;
    // Shake the camera, jolt the plane and spark at the wingtip or the
    // character's collision flank when a new bump occurs.
    void follow_bumps(const sim::Flight& flight, const FrameContext& context, Vec3d plane,
                      Seconds time, const CraftLook& look, const Box& plane_box) noexcept;
    // A puff of air at a jump, a landing, a duck (C18).
    void follow_hops(const sim::Flight& flight, Vec3d plane, Seconds time) noexcept;
    // The plane's wingtip trails while it moves (C18, decision 9), from the
    // craft's trail points (C33), the plane at `centre` turned by
    // `rotation`; none if it is not flying.
    void add_wake(const world::World& world, Vec3d plane, f32 ground_height, Vec3d eye) noexcept;
    void add_trails(const CraftLook& look, std::optional<Quat> rotation, Vec3d centre,
                    Vec2 velocity, bool in_air, Seconds time, Vec3d eye) noexcept;
    // A crash blowing the plane up (C18): the camera kicked once as it
    // starts, its flash; the explosion's seed, none without one.
    [[nodiscard]] std::optional<u64> follow_explosion(const FrameContext& context, bool captured,
                                                      f64 distance) noexcept;
    // The wind rushing past at `speed` after `distance` metres (C18): never
    // casts a shadow.
    // `boost`: the afterburner's (C25, 0 to 1), more of them.
    void add_wind(f64 distance, f32 speed, f32 speed_factor, f32 boost) noexcept;
    // The crash's explosion `since` seconds after it (real time), around
    // `centre`, the plane's (C18).
    void add_explosion(Vec3d centre, Seconds since, u64 seed, Vec3d eye) noexcept;

    ClipDepth                    clip_depth_;
    gfx::MeshStore               meshes_;
    StoreUploader                uploader_;
    ModelCache                   models_;
    gfx::DrawList                list_;
    gfx::DrawList                casters_;      // what casts a shadow (C16 T4)
    std::array<bool, kMaxMeshes> ground_{};     // tiled surfaces only, never the playable pieces
    std::array<bool, kMaxMeshes> emphasized_{}; // by mesh: the full rim light (C16 T5)
    std::array<f32, kMaxMeshes>  glow_{};       // by mesh: the colour given off (C11 T5)
    ShadowQuality                shadow_quality_;
    ShadowSettings               shadow_settings_;
    bool                         prepared_ = false;
    FrameContext                 context_;
    gfx::SceneRenderer           renderer_;
    RenderStatsLog               stats_;
    gfx::FrameParams             frame_;
    world::Ambiance              ambiance_;
    gfx::Color                   mist_;
    world::DecorSettings         decor_;

    PlaneAttitude             attitude_;
    RunnerCamera              camera_;
    JetEscort                 escort_; // the chase's fighter jets (C10)
    CameraRig                 rig_;
    CrossingFlight            crossing_;
    CrossingPath              path_;
    std::optional<Seconds>    last_play_time_; // the animations' clock
    std::optional<Seconds>    last_takeoff_;   // and the take-off's, while the simulation waits
    std::optional<u32>        edge_bumps_;     // seen so far: a new one shakes the camera
    std::optional<u32>        side_bumps_;     // the same against obstacles (C06)
    std::optional<BumpCounts> bump_counts_;    // last frame's, all of them (C18)
    CraftMotion               runner_;         // previous pose weights through interrupted gestures
    std::optional<Seconds>    jump_;           // start of an upward jump, not a fall off a ledge
    std::optional<Seconds>    landing_;        // play time of the last touchdown
    std::optional<sim::Hop>   last_hop_;       // last frame's (C18)
    ExplosionLook             explosion_look_;
    // flare, fireball, smoke, debris, sparks: their meshes made here (C18)
    std::array<ParticleEffect, 5> explosion_{};
    bool                          exploded_ = false; // the camera has been kicked
    f32                           flash_    = 0.0f;
    TakeoffLook                   takeoff_look_;
    TitleCameraSettings           title_camera_;
    HangarCameraSettings          hangar_camera_;                // the shop's (C15)
    HangarGlide                   hangar_glide_;                 // the way to it and back
    f32                           shop_share_ = 0.0f;            // of that way, eased
    std::optional<Seconds>        last_now_;                     // the glide's clock
    CraftLook                     plane_shown_  = kAirlinerLook; // the craft last drawn (C15, C33)
    CraftLook                     parked_shown_ = kAirlinerLook; // in the hangar
    // The spinning parts' clock (C33): the time played in a game (frozen
    // by a pause), the real time under the title and in the shop.
    f64 spin_time_ = 0.0;
    // The parked craft's sphere as framed (C33 T5): eased to the craft's.
    f32                    framed_radius_ = 0.0f;
    Vec3                   framed_middle_{};
    std::optional<Seconds> spin_now_;
    CoinLook               coin_look_;
    ModelRef               spark_; // the sparks' mesh, made here (C11)
    PowerUpLook            power_up_look_;
    ModelRef               bright_spark_;       // the power-ups' sparks (C25)
    ModelRef               shield_shard_;       // the shield's
    ParticleEffect         flame_;              // the afterburner's (C25 T5)
    Seconds                flame_until_ = -1.0; // the last time it burnt, played
    WindLinesSettings      wind_;               // C18
    ActionLook             action_look_;
    // jump, landing, duck puffs, bump sparks (ActionBurst): C18
    std::array<ParticleEffect, 4> actions_{};
    CarpetMotion                  carpet_motion_;
    ModelRef                      cloth_;
    ModelRef                      embroidered_;
    WingTrails tassels_{{.lifetime = 0.13f, .thickness = 0.42f, .sample = 0.012f}};
    WingTrails trails_;    // C18, decision 9 (on trial)
    ModelRef   streak_;    // the wind's mesh, made here (C18)
    Particles  particles_; // every burst of the frame, within a budget (C18)
};

} // namespace g2t::view
