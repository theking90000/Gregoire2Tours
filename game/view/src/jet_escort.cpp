#include <g2t/anim/ease.hpp>
#include <g2t/anim/interpolate.hpp>
#include <g2t/view/jet_escort.hpp>
#include <g2t/view/plane_attitude.hpp>

#include <cmath>
#include <numbers>

namespace g2t::view {

namespace {

// The places a jet shifts to now and then (decision 7), from its own place,
// for the jet on the left (+x is outwards; the right one's is mirrored).
// Never lower (the plane's wings are under them), at most 2 m inwards.
constexpr std::array kShifts{
    Vec3{0.0f, 0.0f, 0.0f}, Vec3{-2.0f, 1.0f, 5.0f},  Vec3{3.0f, 0.5f, -3.0f},
    Vec3{0.0f, 1.5f, 2.0f}, Vec3{-1.5f, 0.0f, -4.0f}, Vec3{2.0f, 1.0f, 3.0f},
};

// +1 for the jet on the plane's left (+x), -1 on its right.
[[nodiscard]] constexpr f32 side_of(usize jet) noexcept {
    return jet == 0 ? 1.0f : -1.0f;
}

[[nodiscard]] constexpr Vec3 mirrored(Vec3 offset, usize jet) noexcept {
    return {offset.x * side_of(jet), offset.y, offset.z};
}

} // namespace

Vec3 JetEscort::formation(usize jet) const noexcept {
    return mirrored({side_, settings_.above, -settings_.back}, jet);
}

Vec3 JetEscort::capture(usize jet) const noexcept {
    return mirrored(
        {side_ - settings_.capture_squeeze, settings_.capture_above, -settings_.capture_back}, jet);
}

Surrender surrender(f32 time, f32 speed, f32 above_riding,
                    const JetEscortSettings& settings) noexcept {
    // Quad-out leaves at twice its mean rate: at `speed`, the plane's own.
    const f32 glide = settings.surrender_glide;
    const f32 slowed =
        glide > 0.0f ? anim::ease(anim::Ease::QuadOut, saturate(time / glide)) : 1.0f;
    const f32 down = anim::ease(
        anim::Ease::SineInOut,
        settings.surrender_time > 0.0f ? saturate(time / settings.surrender_time) : 1.0f);
    return {
        .forward = 0.5f * speed * glide * slowed,
        .sink    = std::fmax(above_riding + settings.surrender_sink, 0.0f) * down,
        .pitch   = settings.surrender_pitch * down,
        .level   = down,
    };
}

void JetEscort::start(Vec3d plane, f64 eye_z) noexcept {
    follow_ = {
        .value         = {static_cast<f32>(plane.x), static_cast<f32>(plane.y)},
        .velocity      = {},
        .target        = {static_cast<f32>(plane.x), static_cast<f32>(plane.y)},
        .frequency     = settings_.follow_frequency,
        .damping_ratio = settings_.follow_damping,
    };
    const auto behind = static_cast<f32>(eye_z - plane.z) - settings_.arrival_behind_eye;
    for (usize i = 0; i < kJets; ++i) {
        Jet& jet  = state_.at(i);
        jet       = {};
        jet.place = mirrored({settings_.arrival_side, settings_.arrival_above, behind}, i);
        jet.from  = jet.place;
        jet.shift = {.frequency = settings_.shift_frequency, .damping_ratio = 1.0f};
        for (anim::Spring<f32>* lean : {&jet.bank, &jet.pitch, &jet.yaw}) {
            lean->frequency     = settings_.lean_frequency;
            lean->damping_ratio = settings_.lean_damping;
        }
        jet.last = {
            plane.x + static_cast<f64>(jet.place.x),
            plane.y + static_cast<f64>(jet.place.y),
            plane.z + static_cast<f64>(jet.place.z),
        };
    }
    time_    = 0.0f;
    shifts_  = 0;
    visible_ = true;
}

void JetEscort::begin_stage(EscortStage stage) noexcept {
    stage_ = stage;
    for (Jet& jet : state_) {
        jet.from = jet.place; // the move starts wherever the jet is
    }
}

void JetEscort::maneuver(f32 dt) noexcept {
    time_ += dt;
    if (stage_ == EscortStage::Capture) {
        // Holding the plane: no more shifting about.
        for (Jet& jet : state_) {
            jet.shift.target = {};
            jet.shift.update(dt);
        }
        return;
    }
    // In turns, one jet shifts its place.
    while (settings_.shift_every > 0.0f &&
           time_ >= settings_.shift_every * static_cast<f32>(shifts_ + 1)) {
        const usize jet             = shifts_ % kJets;
        const usize shift           = (shifts_ / kJets + jet * 3) % kShifts.size();
        state_.at(jet).shift.target = mirrored(kShifts.at(shift), jet);
        ++shifts_;
    }
    for (Jet& jet : state_) {
        jet.shift.update(dt);
    }
}

void JetEscort::update(Vec3d plane, f64 eye_z, f32 portrait,
                       const std::optional<EscortFrame>& frame, f32 dt) noexcept {
    if (!frame) {
        visible_ = false;
        return;
    }
    side_              = lerp(settings_.side, settings_.portrait_side, saturate(portrait));
    const bool started = !visible_;
    if (started) {
        start(plane, eye_z);
    }
    if (started || frame->stage != stage_) {
        begin_stage(frame->stage);
    }

    // Their places follow the plane with a lag, never too far behind.
    follow_.target = {static_cast<f32>(plane.x), static_cast<f32>(plane.y)};
    follow_.update(dt);
    const Vec2 anchor{
        clamp(follow_.value.x, follow_.target.x - settings_.max_lag.x,
              follow_.target.x + settings_.max_lag.x),
        clamp(follow_.value.y, follow_.target.y - settings_.max_lag.y,
              follow_.target.y + settings_.max_lag.y),
    };

    maneuver(dt);
    const f32     progress = saturate(frame->progress);
    constexpr f32 kTau     = 2.0f * std::numbers::pi_v<f32>;
    for (usize i = 0; i < kJets; ++i) {
        Jet& jet = state_.at(i);
        switch (stage_) {
        case EscortStage::Arriving:
            jet.place = lerp(jet.from, formation(i), anim::ease(anim::Ease::CubicOut, progress));
            break;
        case EscortStage::Present: jet.place = formation(i); break;
        case EscortStage::Capture: {
            const f32 reach = settings_.capture_reach > 0.0f
                                  ? saturate(progress / settings_.capture_reach)
                                  : 1.0f;
            jet.place       = lerp(jet.from, capture(i), anim::ease(anim::Ease::SineInOut, reach));
            break;
        }
        case EscortStage::Leaving: {
            const Vec3 away = mirrored(
                {
                    side_ + settings_.leave_side,
                    settings_.above + settings_.leave_above,
                    -settings_.leave_back,
                },
                i);
            jet.place = lerp(jet.from, away, anim::ease(anim::Ease::QuadIn, progress));
            break;
        }
        }

        // The sway: up and down, a little roll, the two jets out of step.
        const f32  phase = kTau * (time_ / settings_.sway_period + 0.4f * static_cast<f32>(i));
        const Vec3 offset =
            jet.place + jet.shift.value + Vec3{0.0f, settings_.sway_height * std::sin(phase), 0.0f};
        const Vec3d position{
            static_cast<f64>(anchor.x + offset.x),
            static_cast<f64>(anchor.y + offset.y),
            plane.z + static_cast<f64>(offset.z),
        };

        // Leaning into their own moves: sideways, the bank and a little
        // yaw; up or down, the pitch.
        if (dt > 0.0f && !started) {
            const auto sideways = clamp(
                static_cast<f32>(position.x - jet.last.x) / dt / settings_.bank_speed, -1.0f, 1.0f);
            const auto vertical =
                clamp(static_cast<f32>(position.y - jet.last.y) / dt / settings_.pitch_speed, -1.0f,
                      1.0f);
            jet.bank.target  = sideways * settings_.max_bank;
            jet.yaw.target   = sideways * settings_.max_yaw;
            jet.pitch.target = vertical * settings_.max_pitch;
        }
        for (anim::Spring<f32>* lean : {&jet.bank, &jet.pitch, &jet.yaw}) {
            lean->update(dt);
        }
        jet.last = position;

        jets_.at(i) = {
            .position = position,
            .rotation = flight_rotation(jet.bank.value + settings_.sway_roll * std::cos(phase),
                                        jet.pitch.value, jet.yaw.value),
        };
    }
}

} // namespace g2t::view
