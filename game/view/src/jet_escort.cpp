#include <g2t/anim/ease.hpp>
#include <g2t/anim/interpolate.hpp>
#include <g2t/view/jet_escort.hpp>
#include <g2t/view/obstacle_boxes.hpp>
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

JetWay way_of(const sim::Environment& environment, Seconds time, Vec3d jet, f32 side, f32 speed,
              const JetEscortSettings& settings) noexcept {
    const f32          across = settings.half_span + settings.climb_margin;
    const f32          behind = settings.half_length + settings.climb_margin;
    const f32          ahead = settings.half_length + std::fmax(speed, 0.0f) * settings.climb_ahead;
    std::optional<f32> top;
    f32                in  = 0.0f;
    f32                out = 0.0f;
    for_each_obstacle_box(environment, time, jet, jet.z - static_cast<f64>(behind),
                          jet.z + static_cast<f64>(ahead), [&](const Box& box) {
                              if (box.max.x <= -across || box.min.x >= across ||
                                  box.max.z <= -behind || box.min.z >= ahead ||
                                  box.max.y <= -settings.belly - settings.climb_clearance) {
                                  return; // not in its way, or under it
                              }
                              if (box.max.y <= settings.climb_max) {
                                  top = std::fmax(top.value_or(box.max.y), box.max.y);
                                  return;
                              }
                              // Too tall to climb: sideways until its wing is clear, away from
                              // the box's middle (outwards is `side` along x).
                              const f32 near_face = side > 0.0f ? box.min.x : -box.max.x;
                              const f32 far_face  = side > 0.0f ? box.max.x : -box.min.x;
                              if (near_face + far_face > 0.0f) {
                                  in = std::fmax(in, across - near_face);
                              } else {
                                  out = std::fmax(out, far_face + across);
                              }
                          });
    return {
        .top  = top ? std::optional<f64>{jet.y + static_cast<f64>(*top)} : std::nullopt,
        .tuck = in - out,
    };
}

f32 room_ahead(const sim::Environment& environment, Seconds time, Vec3d plane, const Box& plane_box,
               f32 sink, f32 reach) noexcept {
    f32 room = reach;
    for_each_obstacle_box(environment, time, plane, plane.z,
                          plane.z + static_cast<f64>(plane_box.max.z + reach), [&](const Box& box) {
                              if (box.max.x > plane_box.min.x && box.min.x < plane_box.max.x &&
                                  box.max.y > plane_box.min.y - sink &&
                                  box.min.y < plane_box.max.y && box.max.z > plane_box.max.z) {
                                  room =
                                      std::fmin(room, std::fmax(box.min.z - plane_box.max.z, 0.0f));
                              }
                          });
    return room;
}

Surrender surrender(f32 time, f32 speed, f32 above_riding, f32 room,
                    const JetEscortSettings& settings) noexcept {
    // Quad-out leaves at twice its mean rate: at `speed`, the plane's own
    // (less when there is no room for the whole glide: it brakes harder).
    const f32 glide = settings.surrender_glide;
    const f32 slowed =
        glide > 0.0f ? anim::ease(anim::Ease::QuadOut, saturate(time / glide)) : 1.0f;
    const f32 down = anim::ease(
        anim::Ease::SineInOut,
        settings.surrender_time > 0.0f ? saturate(time / settings.surrender_time) : 1.0f);
    return {
        .forward = std::fmin(0.5f * speed * glide, std::fmax(room, 0.0f)) * slowed,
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
        jet.climb = {.frequency = settings_.climb_frequency, .damping_ratio = 1.0f};
        jet.tuck  = {.frequency = settings_.climb_frequency, .damping_ratio = 1.0f};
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
        // Over what stands in its way, its belly clear of the top; in from
        // what is too tall, never nearer the plane than tuck_side.
        const JetWay& way    = ways_.at(i);
        const f32     base_y = anchor.y + offset.y;
        jet.climb.target = way.top
                               ? std::fmax(static_cast<f32>(*way.top) + settings_.climb_clearance +
                                               settings_.belly - base_y,
                                           0.0f)
                               : 0.0f;
        jet.tuck.target  = clamp(way.tuck, -settings_.spread_max,
                                 std::fmax(std::fabs(offset.x) - settings_.tuck_side, 0.0f));
        jet.climb.update(dt);
        jet.tuck.update(dt);
        bases_.at(i) = {
            static_cast<f64>(anchor.x + offset.x),
            static_cast<f64>(base_y),
            plane.z + static_cast<f64>(offset.z),
        };
        const Vec3d position{
            static_cast<f64>(anchor.x + offset.x - side_of(i) * jet.tuck.value),
            static_cast<f64>(base_y + std::fmax(jet.climb.value, 0.0f)),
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
