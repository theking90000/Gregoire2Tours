#pragma once

#include <g2t/anim/spring.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>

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
    Capture,  // the second bump (C10 T4 animates it; for now, Present)
};

struct EscortFrame {
    EscortStage stage = EscortStage::Present;
    // How far Arriving or Leaving has played out, 0 to 1 (blended).
    f32 progress = 0.0f;
};

// Everything that shapes the escort, starting values (C10, decision 12),
// to be tuned with the user (T5). Offsets are from the plane's centre to a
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
};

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

    [[nodiscard]] bool                              visible() const noexcept { return visible_; }
    [[nodiscard]] const std::array<JetPose, kJets>& jets() const noexcept { return jets_; }
    [[nodiscard]] const JetEscortSettings&          settings() const noexcept { return settings_; }

private:
    struct Jet {
        Vec3               from;  // where the stage's move started (offset)
        Vec3               place; // this frame's offset, before the maneuvers
        anim::Spring<Vec3> shift;
        anim::Spring<f32>  bank;
        anim::Spring<f32>  pitch;
        anim::Spring<f32>  yaw;
        Vec3d              last; // last frame's position: the velocity
    };

    [[nodiscard]] Vec3 formation(usize jet) const noexcept;
    void               start(Vec3d plane, f64 eye_z) noexcept;
    void               begin_stage(EscortStage stage) noexcept;
    void               maneuver(f32 dt) noexcept;

    JetEscortSettings          settings_;
    std::array<Jet, kJets>     state_{};
    std::array<JetPose, kJets> jets_{};
    anim::Spring<Vec2>         follow_; // the plane's x, y, lagging
    EscortStage                stage_   = EscortStage::Present;
    bool                       visible_ = false;
    f32                        time_    = 0.0f; // visible, for the maneuvers
    f32                        side_    = 0.0f; // this frame's, landscape to portrait
    u32                        shifts_  = 0;
};

} // namespace g2t::view
