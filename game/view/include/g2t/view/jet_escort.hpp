#pragma once

#include <g2t/anim/spring.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/sim/simulation.hpp>

#include <array>
#include <optional>

namespace g2t::view {

// Where the fighter jets' chase is (C10), as the app reads it from the
// rules (rules::Chase; the view does not depend on the rules). Absent:
// no EscortFrame at all.
enum class EscortStage : u8 {
    Arriving, // from behind the camera into their places
    Present,  // beside the plane, following it
    Leaving,  // falling back, out of the picture
    Capture,  // the second bump: they close in on the plane, which surrenders
};

struct EscortFrame {
    EscortStage stage = EscortStage::Present;
    // How far Arriving, Leaving or Capture has played out, 0 to 1 (blended).
    f32 progress = 0.0f;
};

// Everything that shapes the escort (C10; the table of the settings is in
// docs/chantiers/C10-jet-de-chasse.md, Interfaces). Offsets are from the plane's centre to a
// jet's, in metres; `side` is mirrored for the jet on the right.
struct JetEscortSettings {
    // Their places beside the plane: to the side, behind, above.
    f32 side  = 24.0f;
    f32 back  = 15.0f;
    f32 above = 6.0f;
    // To the side on a phone held upright (portrait_amount 1, between the
    // two in between): closer, or their outer wings leave the narrow
    // picture (the camera keeps 28 m either side of the plane in view).
    f32 portrait_side = 17.0f;

    // Where they come from: this far behind the camera, out to the side and
    // up, so that they enter the picture by its edges.
    f32 arrival_behind_eye = 40.0f;
    f32 arrival_side       = 70.0f;
    f32 arrival_above      = 16.0f;
    // Where they fall back to: well behind the camera, a little out and up.
    f32 leave_back  = 240.0f;
    f32 leave_side  = 40.0f;
    f32 leave_above = 18.0f;

    // The lag: a spring pulling their places after the plane (x, y), and
    // how far behind it they may fall (the plane never flies into them,
    // decision 5: they do not collide, so they must not need to).
    f32  follow_frequency = 1.6f; // Hz
    f32  follow_damping   = 0.85f;
    Vec2 max_lag          = {7.0f, 2.0f};

    // Leaning into their moves: full bank at bank_speed m/s sideways.
    f32 max_bank       = radians(40.0f);
    f32 max_yaw        = radians(6.0f);
    f32 max_pitch      = radians(10.0f);
    f32 bank_speed     = 120.0f;
    f32 pitch_speed    = 60.0f;
    f32 lean_frequency = 2.5f; // Hz
    f32 lean_damping   = 0.6f;

    // The maneuvers (decision 7), discreet: a slow sway up and down with a
    // little roll, and now and then one jet shifts its place (shift_every
    // seconds, in turns) on a soft spring.
    f32 sway_height     = 0.8f;
    f32 sway_roll       = radians(4.0f);
    f32 sway_period     = 2.8f; // s
    f32 shift_every     = 2.5f; // s
    f32 shift_frequency = 0.5f; // Hz

    // The capture (decision 3): the jets come forward level with the plane
    // and close in on either side, `capture_squeeze` metres nearer than
    // their place, a little above its wings, in the first `capture_reach`
    // of the capture, then hold it there.
    f32 capture_squeeze = 1.5f;
    f32 capture_above   = 5.0f;
    f32 capture_back    = 4.0f;
    f32 capture_reach   = 0.6f;
    // The plane surrenders: it slows down from its speed to a stop in
    // `surrender_glide` seconds (gliding speed × glide / 2 metres), and over
    // `surrender_time` (≈ the rules' crash_time) sinks `surrender_sink`
    // metres under its riding height, its nose a little down, its wings
    // levelled.
    f32 surrender_glide = 0.8f; // s
    f32 surrender_time  = 1.5f; // s
    f32 surrender_sink  = 7.0f;
    f32 surrender_pitch = radians(-6.0f);
    // The glide never runs into what stands ahead in the plane's way: it
    // stops this far short of it.
    f32 surrender_margin = 10.0f;

    // Over the obstacles (decision 16): what stands in a jet's way (the
    // collision boxes under its wings, from its tail to what it will reach
    // in `climb_ahead` seconds). Up to `climb_max` metres above the jet, it
    // climbs over it, its belly `climb_clearance` metres above its top;
    // higher (a tower of the next lane), it cannot: it moves sideways until
    // its wing is clear, in towards the plane (never nearer than
    // `tuck_side` to the plane's axis) from what stands outside it, out
    // (at most `spread_max`) from what stands inside (the plane's own lane,
    // which the plane will leave). Then back to its place; all on soft
    // springs. The jet's size, from its centre: `half_span` across (plus
    // `climb_margin`), `half_length` along, `belly` down.
    f32 climb_ahead     = 0.8f; // s
    f32 climb_clearance = 6.0f;
    f32 climb_max       = 30.0f;
    f32 climb_margin    = 2.0f;
    f32 climb_frequency = 1.2f; // Hz
    f32 tuck_side       = 14.0f;
    f32 spread_max      = 10.0f;
    f32 half_span       = 8.1f;
    f32 half_length     = 13.0f;
    f32 belly           = 3.5f;
};

// What stands in a jet's way (decision 16).
struct JetWay {
    std::optional<f64> top;         // the highest low top (world y) to climb over
    f32                tuck = 0.0f; // metres in towards the plane (< 0: out), for the tall ones
};

// What stands in the way of a jet centred on `jet`, on the plane's left
// (`side` +1, +x) or right (-1), flying at `speed`.
[[nodiscard]] JetWay way_of(const sim::Environment& environment, Seconds time, Vec3d jet, f32 side,
                            f32 speed, const JetEscortSettings& settings = {}) noexcept;

// How far the plane centred on `plane` (its collision box `plane_box`) can
// glide on before its nose meets an obstacle in its way (its x range, its
// height down to `sink` metres lower), within `reach` metres.
[[nodiscard]] f32 room_ahead(const sim::Environment& environment, Seconds time, Vec3d plane,
                             const Box& plane_box, f32 sink, f32 reach) noexcept;

// Where the plane is taken by its surrender, `time` seconds into it.
struct Surrender {
    f32 forward = 0.0f; // metres glided on along the run
    f32 sink    = 0.0f; // metres down
    f32 pitch   = 0.0f; // added to the plane's (nose down < 0)
    f32 level   = 0.0f; // 0 to 1: how far its wings are levelled
};

// `speed`: the plane's when it was caught (m/s); `above_riding`: how high
// it is over its riding height (sim::Flight's y - floor_y; > 0 in a jump);
// `room`: how far it may glide at most (room_ahead() less a margin).
[[nodiscard]] Surrender surrender(f32 time, f32 speed, f32 above_riding, f32 room,
                                  const JetEscortSettings& settings = {}) noexcept;

// A jet's centre in the world and its rotation (models face +z).
struct JetPose {
    Vec3d position;
    Quat  rotation;
};

// The two fighter jets of the chase (C10, decisions 2 and 7): placed from
// the plane, the camera and the rules' stage. Pure CPU, tested without a
// GPU.
//
//     escort.update(plane, eye.z, portrait_amount(aspect), context.escort, dt);
//     if (escort.visible()) for (const JetPose& jet : escort.jets()) draw(jet);
class JetEscort {
public:
    static constexpr usize kJets = 2; // 0 on the plane's left (+x), 1 on its right

    explicit JetEscort(const JetEscortSettings& settings = {}) noexcept : settings_(settings) {}

    // `plane`: the plane's centre. `eye_z`: the camera's distance along the
    // run (the jets arrive from behind it). `portrait`: portrait_amount()
    // of the screen. `frame`: the rules' stage,
    // nullopt while absent. `dt`: the animation's time step (zero during a
    // pause: it freezes).
    void update(Vec3d plane, f64 eye_z, f32 portrait, const std::optional<EscortFrame>& frame,
                f32 dt) noexcept;

    // Before update(): what stands in each jet's way (way_of() at its last
    // place, bases()), for it to climb over or tuck in from.
    void avoid(const std::array<JetWay, kJets>& ways) noexcept { ways_ = ways; }

    [[nodiscard]] bool                              visible() const noexcept { return visible_; }
    [[nodiscard]] const std::array<JetPose, kJets>& jets() const noexcept { return jets_; }
    // Where they were last frame before climbing or tucking in: where to
    // look for what stands in their way.
    [[nodiscard]] const std::array<Vec3d, kJets>& bases() const noexcept { return bases_; }
    [[nodiscard]] const JetEscortSettings&        settings() const noexcept { return settings_; }

private:
    struct Jet {
        Vec3               from;  // where the stage's move started (offset)
        Vec3               place; // this frame's offset, before the maneuvers
        anim::Spring<Vec3> shift;
        anim::Spring<f32>  bank;
        anim::Spring<f32>  pitch;
        anim::Spring<f32>  yaw;
        anim::Spring<f32>  climb; // over the obstacles (decision 16)
        anim::Spring<f32>  tuck;  // in from the tall ones
        Vec3d              last;  // last frame's position: the velocity
    };

    [[nodiscard]] Vec3 formation(usize jet) const noexcept;
    [[nodiscard]] Vec3 capture(usize jet) const noexcept;
    void               start(Vec3d plane, f64 eye_z) noexcept;
    void               begin_stage(EscortStage stage) noexcept;
    void               maneuver(f32 dt) noexcept;

    JetEscortSettings          settings_;
    std::array<Jet, kJets>     state_{};
    std::array<JetPose, kJets> jets_{};
    std::array<JetWay, kJets>  ways_{};
    std::array<Vec3d, kJets>   bases_{};
    anim::Spring<Vec2>         follow_; // the plane's x, y, lagging
    EscortStage                stage_   = EscortStage::Present;
    bool                       visible_ = false;
    f32                        time_    = 0.0f; // visible, for the maneuvers
    f32                        side_    = 0.0f; // this frame's, landscape to portrait
    u32                        shifts_  = 0;
};

} // namespace g2t::view
