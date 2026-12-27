#include <g2t/anim/curve.hpp>
#include <g2t/anim/smooth.hpp>
#include <g2t/view/carpet.hpp>
#include <g2t/view/craft_look.hpp>

namespace g2t::view {

namespace {

[[nodiscard]] Quat turn(Vec3 degrees) noexcept {
    return Quat::from_euler({radians(degrees.x), radians(degrees.y), radians(degrees.z)});
}

// Pose the trunk around the hips or the shark's centre. The shoulders
// follow it, while the shoes can stay in the frame of the cloth.
[[nodiscard]] PartPose torso(const CraftLook& look, Vec3 pivot, Vec3 shift, Vec3 angles) noexcept {
    const Quat rotation = turn(angles);
    return {.rotation = rotation, .offset = pivot + shift + rotation * (look.body_at - pivot)};
}

// A joint attached to the torso follows its twist before moving locally.
[[nodiscard]] PartPose attached(const CraftLook& look, const PartPose& body, usize index,
                                Quat rotation, Vec3 slide = {}) noexcept {
    const auto& part   = look.parts.at(index);
    const Vec3  anchor = body.offset + body.rotation * (part.at + slide - look.body_at);
    const Quat  world  = body.rotation * rotation;
    return {.rotation = world, .offset = anchor - world * part.pivot};
}

// Aim a limb from one moving joint to the next. The existing uniform
// instance scale keeps both ends attached as the rider compresses.
[[nodiscard]] PartPose reach(const CraftPart& limb, Vec3 end, Vec3 from, Vec3 to) noexcept {
    const Vec3 rest     = end - limb.at;
    const Vec3 span     = to - from;
    const f32  original = length(rest);
    const f32  extent   = length(span);
    if (original < 1e-4f || extent < 1e-4f) {
        return {.rotation = {}, .offset = from - limb.pivot};
    }
    const f32  scale    = extent / original;
    const Quat rotation = rotation_between(rest / original, span / extent);
    return {.rotation = rotation, .offset = from - rotation * (limb.pivot * scale), .scale = scale};
}

[[nodiscard]] CraftPose tung(const CraftLook& look, f32 cycle, f32 run,
                             CraftMotion motion) noexcept {
    // At contact the leg reaches forward. Roll over the toes, kick up
    // the heel, lead with the knee, then straighten for the next contact.
    constexpr auto kThigh = anim::Curve::smooth(
        {{0, -38}, {0.19f, -17}, {0.43f, 17}, {0.54f, 20}, {0.71f, -25}, {0.87f, -55}, {1, -38}});
    constexpr auto kShin = anim::Curve::smooth(
        {{0, -10}, {0.18f, 9}, {0.40f, 30}, {0.56f, 82}, {0.72f, 60}, {0.88f, 14}, {1, -10}});
    const f32 swing  = std::cos(kTau * cycle) * run;
    const f32 load   = std::sin(kTau * cycle) * run;
    const f32 lean   = motion.turn * (1 - motion.crouch);
    const f32 board  = motion.riding;
    const f32 jump   = motion.jump;
    const f32 absorb = motion.landing;
    const f32 duck   = motion.crouch;
    // The shoulder carrying the bat swings against the leading leg.
    const Vec3 angles{8 * run + 14 * board * (1 - duck) + 24 * motion.boost + 20 * absorb +
                          look.duck_pitch * duck,
                      17 * swing + 12 * lean - 9 * board, -6 * load + 7 * lean};
    const Vec3 hips = (look.parts[0].at + look.parts[1].at) * 0.5f;
    const f32  bend = board * (0.25f * (1 - duck) + 0.42f * jump) + 0.75f * absorb;
    const Vec3 shift{0.33f * load + 0.5f * lean, 0.42f * swing * swing - bend, -1.6f * bend};
    CraftPose  pose;
    pose.body = torso(look, hips, shift + look.duck_shift * duck, angles + look.jump_turn * jump);
    for (usize i = 0; i < 2; ++i) {
        const auto& thigh = look.parts.at(i);
        const auto& shin  = look.parts.at(i + 2);
        const f32   side  = i == 0 ? 1.0f : -1.0f;
        const f32   t     = std::fmod(cycle + 0.5f * static_cast<f32>(i), 1.0f);
        const f32   push  = -side * lean; // positive on the outside leg
        const f32   drive = run * (1.0f - std::abs(push));
        const f32   outer = saturate(push) * run;
        const f32   inner = saturate(-push) * run;
        const Vec3  hip   = pose.body.offset + pose.body.rotation * (thigh.at - look.body_at);
        const Vec3  up{drive * kThigh(t) + 12 * outer - 54 * inner - 42 * absorb + 6 * motion.boost,
                       0, side * (13 * outer + 8 * inner + 6 * run)};
        const Vec3  down{drive * kShin(t) + 24 * outer + 35 * inner + 20 * absorb +
                             21 * motion.boost,
                         0, side * (16 * outer + 5 * run)};
        Quat        upper = turn(up + thigh.fold * duck + thigh.jump_fold * jump);
        const Quat  lower = turn((down + shin.fold * duck + shin.jump_fold * jump) * (1 - board));
        f32         scale = 1;
        if (board > 0) {
            // Fixed shins, staggered stance. Blend the upper leg's angle
            // rather than sliding its ends along different paths.
            const Vec3     planted = shin.at + Vec3{0.15f * side, 0, 0.3f * side};
            const PartPose locked  = reach(thigh, shin.at, hip, planted);
            upper                  = slerp(upper, locked.rotation, board);
            scale                  = lerp(scale, locked.scale, board);
        }
        const Vec3 knee  = hip + upper * ((shin.at - thigh.at) * scale);
        pose.parts.at(i) = {
            .rotation = upper, .offset = hip - upper * (thigh.pivot * scale), .scale = scale};
        pose.parts.at(i + 2) = {.rotation = lower, .offset = knee - lower * shin.pivot};
    }
    return pose;
}

[[nodiscard]] CraftPose tralalero(const CraftLook& look, f32 cycle, f32 run,
                                  CraftMotion motion) noexcept {
    // Three contacts on one clock: left, right, then the trailing shoe.
    constexpr auto kStep = anim::Curve::smooth(
        {{0, 1.65f}, {0.16f, 0}, {0.38f, -1.8f}, {0.53f, -1.35f}, {0.84f, 1.85f}, {1, 1.65f}});
    constexpr anim::Curve kLift{{0, 0}, {0.15f, 0}, {0.5f, 2.35f}, {0.65f, 2.15f}, {1, 0}};
    constexpr auto        kRoll =
        anim::Curve::smooth({{0, -7}, {0.19f, 0}, {0.48f, 24}, {0.65f, 15}, {0.93f, -9}, {1, -7}});
    // A centred tripod inside the flat part of the cloth.
    constexpr std::array<f32, 3>  kSides  = {1, -1, 0};
    constexpr std::array<Vec3, 3> kStance = {Vec3{3.85f, 0, 4.7f}, Vec3{-3.8f, 0, 5.6f},
                                             Vec3{0, 0, -3}};
    const f32                     board   = motion.riding;
    const f32                     duck    = motion.crouch;
    const f32                     jump    = motion.jump;
    const f32                     lean    = motion.turn * (1 - duck);
    const f32                     twist   = run * (1 - 0.75f * std::abs(lean));
    const f32                     sway    = std::cos(kTau * cycle + 0.45f) * twist;
    const f32                     tail    = std::sin(kTau * cycle + 0.45f) * twist;
    const f32                     absorb  = motion.landing;
    // Yaw sweeps the tail out opposite the lane change.
    const Vec3 shift{0.42f * sway + 0.48f * lean,
                     -0.3f * sway - 0.85f * absorb - 0.55f * board * jump, 0};
    const Vec3 angles{3 * tail + 5 * absorb + look.duck_pitch * duck, 11 * tail + 15 * lean,
                      -5 * sway + 6 * lean};
    CraftPose  pose;
    pose.body =
        torso(look, look.centre, shift + look.duck_shift * duck, angles + look.jump_turn * jump);
    const auto joint = [&](const CraftPart& part) {
        return pose.body.offset + pose.body.rotation * (part.at - look.body_at);
    };
    const auto& dorsal = look.parts[3];
    const Quat  fold   = pose.body.rotation * turn(dorsal.fold * duck);
    pose.parts[3]      = {.rotation = fold, .offset = joint(dorsal) - fold * dorsal.pivot};
    for (usize i = 0; i < 3; ++i) {
        const auto& shoe    = look.parts.at(i);
        const auto& fin     = look.parts.at(i + 4);
        const f32   t       = std::fmod(cycle + 1 - static_cast<f32>(i) / 3, 1.0f);
        const f32   side    = kSides.at(i);
        const f32   outside = saturate(-side * lean);
        const f32   inside  = saturate(side * lean);
        const Vec3  step{side * (0.60f * outside + 0.25f * kLift(t) * (1 - outside)),
                         kLift(t) * (1 - outside) + inside,
                         kStep(t) * (1 - outside) - 1.6f * outside};
        const Vec3  glide{0, 0.45f, -1.3f};
        const Vec3  angle =
            shoe.jump_fold * jump + Vec3{kRoll(t) * run * (1 - outside) + 12 * motion.boost, 0, 0};
        const Quat rotation = turn(angle * (1 - board));
        Vec3       ankle    = shoe.at + step * run + glide * motion.boost + shoe.jump_slide * jump +
                              shoe.slide * duck;
        ankle               = lerp(ankle, kStance.at(i) + shoe.pivot, board);
        pose.parts.at(i)    = {.rotation = rotation, .offset = ankle - rotation * shoe.pivot};
        pose.parts.at(i + 4) = reach(fin, shoe.at, joint(fin), ankle);
    }
    return pose;
}

[[nodiscard]] CraftPose chimpanzini(const CraftLook& look, f32 cycle, f32 run,
                                    CraftMotion motion) noexcept {
    // A quick push from the curved base, then a long float. The head
    // follows the push and the loose peels are the last parts to settle.
    constexpr auto kHop = anim::Curve::smooth(
        {{0, 0}, {0.12f, 0.1f}, {0.37f, 1}, {0.53f, 0.93f}, {0.85f, 0.06f}, {1, 0}});
    const f32  rise   = kHop(cycle) * run;
    const f32  head   = kHop(std::fmod(cycle + 0.91f, 1.0f)) * run;
    const f32  peel   = kHop(std::fmod(cycle + 0.79f, 1.0f)) * run;
    const f32  sway   = std::sin(kTau * cycle) * run;
    const f32  duck   = motion.crouch;
    const f32  jump   = motion.jump;
    const f32  lean   = motion.turn * (1 - duck);
    const f32  free   = 1 - motion.riding;
    const f32  follow = motion.trailing_lift * (1 - duck);
    const Vec3 angles{9 * sway + look.duck_pitch * duck + 9 * motion.landing, 12 * sway + 8 * lean,
                      7 * sway - 7 * lean};
    const Vec3 shift{0.5f * sway, 1.55f * rise + jump, 0};
    CraftPose  pose;
    // The bottom of the banana stays flush with the cloth.
    pose.body = torso(
        look, {}, (shift + look.duck_shift * duck) * free - kUp * (motion.riding * look.body_at.y),
        (angles + look.jump_turn * jump) * free);

    const auto& neck = look.parts[2];
    const Vec3  nod{14 * (rise - head) + 15 * motion.landing - 7 * follow, 22 * lean,
                    11 * sway + 12 * (lean - motion.trailing_turn) * (1 - duck)};
    pose.parts[2] =
        attached(look, pose.body, 2, turn(nod + neck.fold * duck + neck.jump_fold * jump),
                 neck.slide * duck + neck.jump_slide * jump +
                     kUp * (0.85f * (head - rise) - 0.65f * motion.landing));

    for (usize i = 0; i < 2; ++i) {
        const auto& skin = look.parts.at(i);
        const f32   side = i == 0 ? 1.0f : -1.0f;
        const f32   fan =
            28 * peel + 18 * motion.landing + 25 * saturate(-follow) + 14 * motion.boost;
        const Vec3 drag{side * 18 * sway, 0,
                        side * fan + 19 * (motion.trailing_turn - motion.turn) * (1 - duck)};
        pose.parts.at(i) =
            attached(look, pose.body, i,
                     turn(drag + skin.fold * duck +
                          skin.jump_fold * (0.45f * jump + 0.55f * saturate(follow))));
    }
    return pose;
}

[[nodiscard]] CraftPose lirili(const CraftLook& look, f32 cycle, f32 active,
                               CraftMotion motion) noexcept {
    const f32 run   = motion.stride() * active;
    const f32 duck  = motion.crouch;
    const f32 jump  = motion.jump;
    const f32 lean  = motion.turn * (1 - duck);
    const f32 step  = std::sin(kTau * cycle);
    const f32 swing = std::cos(kTau * cycle);
    // Transfer weight over the opposite sandal before lifting the heel.
    const f32  weight = step * run;
    const Vec3 shift{
        0.7f * weight + 0.55f * lean,
        0.43f * run * swing * swing - 1.05f * motion.landing - 0.65f * jump * motion.riding, 0};
    // Turn the shoulders towards the leading sandal so the trunk clears
    // the silhouette in the chase view. The feet keep their own heading.
    const f32  facing = -23 * active * (1 - duck);
    const Vec3 angles{6 * run * swing + look.duck_pitch * duck + 11 * motion.landing,
                      facing + 12 * swing * run + 14 * lean, -8 * weight + 7 * lean};
    CraftPose  pose;
    pose.body =
        torso(look, look.centre, shift + look.duck_shift * duck, angles + look.jump_turn * jump);
    // A wide, staggered stance keeps both heels visible from the chase camera.
    constexpr std::array<Vec3, 2> kStance = {Vec3{-2.45f, 0, 3.55f}, Vec3{2.45f, 0, -2.55f}};
    for (usize i = 0; i < 2; ++i) {
        const auto& leg  = look.parts.at(i);
        const auto& shoe = look.parts.at(i + 2);
        const f32   side = i == 0 ? -1.0f : 1.0f;
        const f32   lift = saturate(-side * step) * run;
        const f32   heel = -side * swing * run;
        const Vec3  stride{1.8f * side * active, 2.2f * lift, -1.45f * heel};
        const Vec3  glide{0, 0.65f, -1.2f};
        Vec3        ankle =
            shoe.at + stride + shoe.slide * duck + shoe.jump_slide * jump + glide * motion.boost;
        ankle = lerp(ankle, shoe.pivot + kStance.at(i), motion.riding);
        const Vec3 tilt{15 * heel + 5 * lift + 13 * motion.boost, 0, 4 * side * lift};
        const Quat rotation  = turn((tilt + shoe.jump_fold * jump) * (1 - motion.riding));
        pose.parts.at(i + 2) = {.rotation = rotation, .offset = ankle - rotation * shoe.pivot};
        const Vec3 hip       = pose.body.offset + pose.body.rotation * (leg.at - look.body_at);
        pose.parts.at(i)     = reach(leg, shoe.at, hip, ankle);
    }
    const auto& trunk = look.parts[4];
    const f32   drag  = (motion.trailing_turn - motion.turn) * (1 - duck);
    const Vec3  sweep{-16 * motion.landing - 8 * motion.boost, 0,
                      facing + 25 * swing * run + 62 * drag + 12 * lean};
    pose.parts[4] =
        attached(look, pose.body, 4, turn(sweep + trunk.fold * duck + trunk.jump_fold * jump));
    return pose;
}

[[nodiscard]] CraftPose bombardino(const CraftLook& look, Seconds spin_time,
                                   CraftMotion motion) noexcept {
    const f32  duck   = motion.crouch;
    const f32  jump   = motion.jump;
    const f32  settle = motion.landing;
    const f32  lean   = motion.turn * (1 - duck);
    const Vec3 angles{look.duck_pitch * duck + 3 * settle, 0, 0};
    CraftPose  pose;
    pose.body = torso(look, look.centre, look.duck_shift * duck - kUp * (0.3f * settle),
                      angles + look.jump_turn * jump);
    for (usize i = 0; i < 2; ++i) {
        pose.parts.at(i) =
            attached(look, pose.body, i, part_rotation(look.parts.at(i), spin_time, 0, 1));
    }
    const auto& head = look.parts[2];
    const Vec3  nod{9 * settle, 5 * lean, 0};
    pose.parts[2] =
        attached(look, pose.body, 2, turn(nod + head.fold * duck + head.jump_fold * jump));

    // The cable lags behind the wings, then swings through as they level
    // out. Reel it in over the deck so the tail of the load clears it.
    const auto& load  = look.parts[3];
    const f32   swing = (motion.trailing_turn - motion.turn) * (1 - duck);
    const Vec3  trailer{-7 * settle, 0, 38 * swing + 10 * lean};
    const Vec3  reel  = load.slide * duck + kUp * (0.75f * motion.riding + 0.55f * settle);
    const Vec3  pitch = load.jump_fold * (jump * (1 - 0.5f * motion.riding));
    pose.parts[3] = attached(look, pose.body, 3, turn(trailer + load.fold * duck + pitch), reel);
    return pose;
}

// The two seven-part rigs share the same chain. The lower leg is part of
// the shoe; the upper leg reaches from the moving hip to its tip.
void plant(const CraftLook& look, CraftPose& pose, usize side, Vec3 shift, Quat turn,
           f32 height) noexcept {
    const auto& leg         = look.parts.at(3 + side);
    const auto& foot        = look.parts.at(5 + side);
    const Vec3  origin      = foot.at + shift;
    pose.parts.at(5 + side) = {.rotation = turn, .offset = origin - turn * foot.pivot};
    const Vec3 hip          = pose.body.offset + pose.body.rotation * (leg.at - look.body_at);
    const Vec3 joint        = height * kUp;
    pose.parts.at(3 + side) = reach(leg, foot.at + joint, hip, origin + turn * joint);
}

// Spin the whole assembly, including both feet, about the root of the GLB.
void jump_turn(CraftPose& pose, Vec3 root, f32 angle) noexcept {
    if (angle == 0) {
        return;
    }
    const Quat yaw    = Quat::from_axis_angle(kUp, angle);
    const auto rotate = [&](PartPose& part) {
        part.offset   = root + yaw * (part.offset - root);
        part.rotation = yaw * part.rotation;
    };
    rotate(pose.body);
    for (auto& part : pose.parts) {
        rotate(part);
    }
}

// Patapim's heel and five toe pads. The lowest corner changes as the
// long foot rolls; the whole sole stays on or above its support plane.
[[nodiscard]] f32 sole_lift(Quat rotation, f32 side) noexcept {
    constexpr std::array<Vec3, 8> kPads{Vec3{0.42f, 0.02f, -2.32f}, Vec3{0.52f, 0, -1.90f},
                                        Vec3{1.96f, 0, 4.95f},      Vec3{2, 0.02f, 5.30f},
                                        Vec3{1.25f, 0.02f, 5.66f},  Vec3{0.39f, 0.02f, 6.02f},
                                        Vec3{-0.59f, 0.02f, 6.38f}, Vec3{-1.74f, 0.02f, 6.52f}};
    Vec3                          down = conjugate(rotation) * -kUp;
    down.x *= side;
    f32 lift = 0;
    for (const Vec3 pad : kPads) {
        lift = std::fmax(lift, dot(down, pad));
    }
    return lift;
}

void patapim_step(const CraftLook& look, CraftPose& pose, usize i, f32 t, f32 run,
                  CraftMotion motion) noexcept {
    // Wrap one extra key at each end for a continuous velocity at heel strike.
    constexpr auto kTrack = [](std::array<f32, 8> key) {
        return anim::Curve::smooth({{-0.09f, key[7]},
                                    {0, key[0]},
                                    {0.09f, key[1]},
                                    {0.26f, key[2]},
                                    {0.41f, key[3]},
                                    {0.53f, key[4]},
                                    {0.68f, key[5]},
                                    {0.80f, key[6]},
                                    {0.91f, key[7]},
                                    {1, key[0]},
                                    {1.09f, key[1]}});
    };
    constexpr auto kForwardStep =
        kTrack({3.32f, 2.48f, -0.34f, -2.96f, -3.72f, -1.86f, 1.26f, 3.25f});
    constexpr auto kLift  = kTrack({0, 0, 0, 0, 0.69f, 1.84f, 1.67f, 0.78f});
    constexpr auto kPitch = kTrack({-0.248f, 0, 0, 0.133f, 0.464f, 0.292f, -0.095f, -0.344f});
    constexpr auto kWide  = kTrack({0.08f, 0.02f, 0, 0.08f, 0.33f, 0.89f, 0.75f, 0.34f});

    const f32  side  = i == 0 ? 1.0f : -1.0f;
    const f32  outer = saturate(-side * motion.turn);
    const f32  inner = saturate(side * motion.turn);
    const f32  drive = run * (1 - 0.5f * std::abs(motion.turn));
    const f32  board = motion.riding;
    const f32  jump  = motion.jump * (1 - board);
    const f32  wide  = kWide(t);
    const f32  pitch = kPitch(t) * drive + (i == 0 ? -0.30f : 0.54f) * jump + 0.19f * inner * run +
                       0.18f * motion.boost;
    const f32  yaw   = side * (0.081f + (0.145f + 0.065f * wide) * run - 0.046f * board) +
                       0.085f * motion.turn * (1 - board);
    const Quat foot = Quat::from_euler({pitch, yaw, -side * (0.065f * wide * run + 0.086f * jump)});
    const Vec3 shift{side * (0.59f * wide * drive + 0.62f * outer * run + 0.45f * jump),
                     sole_lift(foot, side) + std::fmax(0.0f, kLift(t)) * drive +
                         (0.9f + 0.575f * side) * jump + 0.79f * inner * run,
                     kForwardStep(t) * drive + (0.62f + 1.32f * side) * board +
                         2.28f * side * jump - 0.87f * outer * run - motion.boost};
    // The exported foot already includes its initial toe-out.
    plant(look, pose, i, shift, foot * Quat::from_axis_angle(kUp, -side * 0.081f), 2.71f);
}

[[nodiscard]] CraftPose patapim(const CraftLook& look, f32 cycle, f32 active,
                                CraftMotion motion) noexcept {
    const f32  beat  = kTau * cycle;
    const f32  board = motion.riding;
    const f32  duck  = motion.crouch;
    const f32  jump  = motion.jump;
    const f32  land  = motion.landing;
    const f32  lean  = motion.turn * active * (1 - duck);
    const f32  run = active * saturate(1 - board - motion.boost) * (1 - duck - jump - 0.83f * land);
    const f32  gait  = std::sin(beat - 0.04f) * run;
    const f32  swing = std::cos(beat) * run;
    const f32  drop  = 0.95f * land + 0.55f * board * jump;
    const Vec3 shift{0.56f * gait + 0.58f * lean,
                     (0.36f - 0.49f * std::cos(2 * beat - 1.10f)) * run - drop,
                     -0.22f * gait - 0.52f * drop};
    const Quat body = Quat::from_euler(
        {0.093f * run + 0.17f * land + 0.09f * board - 0.116f * jump +
             radians(look.duck_pitch) * duck + 0.19f * motion.boost,
         0.148f * swing + 0.26f * lean - 0.089f * board, -0.107f * gait - 0.097f * lean});
    constexpr Vec3 kPivot{0, 8.52f, -2.039f};
    CraftPose      pose;
    pose.body = {.rotation = body,
                 .offset =
                     kPivot + shift + look.duck_shift * duck + body * (look.body_at - kPivot)};
    const Quat head = Quat::from_euler(
        {0.072f * std::sin(2 * beat - 0.82f) * run + 0.16f * land - 0.077f * jump + 0.12f * duck,
         -0.098f * swing + 0.116f * lean, 0.093f * std::sin(beat - 0.71f) * run + 0.046f * lean});
    pose.parts[0] =
        attached(look, pose.body, 0, head,
                 {0, -0.162f * std::sin(2 * beat - 0.76f) * run - 0.18f * land - 0.30f * duck, 0});
    for (usize i = 0; i < 2; ++i) {
        const f32 side  = i == 0 ? 1.0f : -1.0f;
        const f32 pitch = side * 0.63f * std::cos(beat - 0.36f) * run - 0.20f * land +
                          0.28f * jump + 0.36f * duck;
        const f32 roll =
            side * (0.092f + 0.125f * run + 0.55f * jump + 0.14f * land + 0.14f * board +
                    0.20f * std::abs(lean) + 0.38f * duck + 0.18f * motion.boost) -
            0.08f * lean;
        // The GLB swings the shoulders in ZXY order from a slight splay.
        const Quat arm       = Quat::from_axis_angle(-kForward, roll) *
                               Quat::from_axis_angle(kRight, pitch) *
                               Quat::from_axis_angle(kUp, -0.22f * lean) *
                               Quat::from_axis_angle(-kForward, -side * 0.092f);
        pose.parts.at(1 + i) = attached(look, pose.body, 1 + i, arm);
        patapim_step(look, pose, i, std::fmod(cycle + 0.5f * static_cast<f32>(i), 1.0f), run,
                     motion);
    }
    jump_turn(pose, {}, 0.53f * std::sin(kPi * motion.jump_phase) * (1 - board));
    return pose;
}

[[nodiscard]] CraftPose cappuccina(const CraftLook& look, f32 cycle, f32 active,
                                   CraftMotion motion) noexcept {
    // This GLB uses XYZ order throughout. The fitted model is centred on
    // the whole silhouette, slightly to one side of the axis of the cup.
    constexpr Vec3 kPivot{-0.13f, 6.543f, 0.145f};
    constexpr f32  kScale = 1.00206f;
    const auto     rotate = [](f32 x, f32 y, f32 z) {
        return Quat::from_axis_angle(kRight, x) * Quat::from_axis_angle(kUp, y) *
               Quat::from_axis_angle(-kForward, z);
    };
    const f32  beat    = kTau * cycle;
    const f32  weight  = std::sin(beat);
    const f32  opening = std::cos(beat);
    const f32  stride  = motion.stride() * active;
    const f32  board   = motion.riding;
    const f32  jump    = motion.jump;
    const f32  land    = motion.landing;
    const f32  duck    = motion.crouch;
    const f32  lean    = motion.turn * (1 - duck);
    const f32  bend    = 0.90f * land + 0.42f * jump * board + 0.16f * board;
    const Vec3 shift{0.45f * stride * weight + 0.53f * lean,
                     0.50f * stride * weight * weight - bend, -0.26f * bend};
    const Quat body =
        rotate(0.052f * stride * opening + 0.16f * land + radians(look.duck_pitch) * duck,
               0.22f * stride * opening + 0.31f * lean,
               -0.108f * weight * stride - 0.19f * lean + 0.13f * jump);
    CraftPose pose;
    pose.body = {.rotation = body,
                 .offset   = kPivot + shift * kScale + look.duck_shift * duck +
                             body * (look.body_at - kPivot)};
    const Quat head =
        rotate(-0.053f * stride * std::sin(2 * beat - 0.5f) - 0.12f * jump - 0.10f * land,
               0.19f * stride * opening - 0.12f * lean, 0.045f * stride * weight + 0.084f * lean);
    pose.parts[0]    = attached(look, pose.body, 0, head);
    const f32 flight = jump * (1 - board);
    for (usize i = 0; i < 2; ++i) {
        const f32  side   = i == 0 ? 1.0f : -1.0f;
        const f32  lift   = saturate(side * weight) * stride;
        const f32  raised = i == 0 ? flight : 0.0f;
        const f32  spread = board + 0.72f * motion.boost;
        const f32  roll   = i == 0 ? -0.42f * stride * (0.7f - 0.64f * opening) - 0.56f * spread +
                                         0.08f * jump - 0.89f * land - 0.30f * lean - 0.85f * duck
                                   : 0.49f * stride * (0.5f + 0.5f * opening) + 0.68f * spread -
                                         0.18f * jump + 0.83f * land - 0.23f * lean + 0.68f * duck;
        const Quat arm    = rotate(side * (0.16f * stride * opening + 0.37f * lean),
                                   0.24f * weight * stride + side * 0.13f * land, roll);
        pose.parts.at(1 + i) = attached(look, pose.body, 1 + i, arm);
        // Demi-pointe: the heel rises before the free leg folds behind.
        const f32  pitch = 0.36f * stride * (0.35f + 0.65f * weight * weight) + 0.38f * flight +
                           0.20f * motion.boost;
        const Vec3 shoe{side * (0.5f * active + 0.55f * board + 1.06f * lift + 0.54f * raised),
                        1.44f * lift + 1.82f * raised + 0.62f * lift * lift +
                            1.15f * std::sin(pitch) + 0.76f * flight,
                        side * (0.82f * board + 0.64f * opening * stride) - 2.65f * lift -
                            4.60f * raised + 1.12f * flight - 0.65f * motion.boost};
        const Quat foot =
            rotate(pitch + 0.73f * lift + 0.82f * raised,
                   side * (0.48f - 0.24f * board - 0.28f * raised), -side * 0.108f * lift);
        plant(look, pose, i, shoe * kScale, foot * Quat::from_axis_angle(kUp, -0.48f * side),
              3.18f * kScale);
    }
    const f32 spin = wrap_angle(kTau * smoothstep(0, 1, motion.jump_phase));
    jump_turn(pose, kPivot, spin * (1 - board));
    return pose;
}

} // namespace

CraftMotion runner_motion(CraftMotion previous, CraftMotion target, const CarpetRide& ride,
                          f32 boost, f32 turn, f32 dt) noexcept {
    // At 70% open the rolling edge has cleared the front toes. Release
    // the stance gently even when a rescue tears the board away at once.
    target.boost  = carpet_boost(boost);
    target.riding = ride.size * smoothstep(0.0f, 0.7f, ride.unfurled);
    if (ride.size == 0) {
        target.riding = std::fmin(1 - target.boost, anim::damp(previous.riding, 0.0f, 0.05f, dt));
    }
    target.turn = clamp(turn, -1.0f, 1.0f);
    // Finish an interrupted spin towards its nearest upright heading.
    if (target.jump_phase == 0 || target.riding > 0.001f || target.boost > 0) {
        const f32 end     = previous.jump_phase < 0.5f ? 0.0f : 1.0f;
        target.jump_phase = anim::damp(previous.jump_phase, end, 0.05f, dt);
        if (std::abs(target.jump_phase - end) < 0.001f) {
            target.jump_phase = 0;
        }
    }
    // Taking the jetpack cancels a jump or duck in a single simulation
    // step. Keep its silhouette through the first frames of take-off.
    if (target.crouch < previous.crouch) {
        target.crouch        = anim::damp(previous.crouch, target.crouch, 0.025f, dt);
        target.remaining_dip = anim::damp(previous.remaining_dip, target.remaining_dip, 0.025f, dt);
    }
    target.jump = std::fmin(1 - target.crouch, anim::damp(previous.jump, target.jump, 0.025f, dt));
    target.landing *= 1 - target.crouch - target.jump;
    target.trailing_turn = anim::damp(previous.trailing_turn, target.turn, 0.075f, dt);
    target.trailing_lift =
        anim::damp(previous.trailing_lift, target.jump - target.landing, 0.06f, dt);
    return target;
}

CraftPose craft_pose(const CraftLook& look, Seconds run_time, Seconds spin_time,
                     CraftMotion motion) noexcept {
    if (look.articulated()) {
        const f32  active = smoothstep(0, 0.2f, static_cast<f32>(run_time));
        const auto cycle  = [run_time](const CraftPart& part) {
            return static_cast<f32>(std::fmod(part.speed * run_time / (2 * std::numbers::pi), 1.0));
        };
        const f32 run = motion.stride() * active;
        if (look.model == asset_id("plane.tung") && look.part_count == 4) {
            return tung(look, cycle(look.parts[0]), run, motion);
        }
        if (look.model == asset_id("plane.tralalero") && look.part_count == 7) {
            return tralalero(look, cycle(look.parts[0]), run, motion);
        }
        if (look.model == asset_id("plane.chimpanzini") && look.part_count == 3) {
            return chimpanzini(look, cycle(look.parts[0]), run, motion);
        }
        if (look.model == asset_id("plane.lirili") && look.part_count == 5) {
            return lirili(look, cycle(look.parts[2]), active, motion);
        }
        if (look.model == asset_id("plane.bombardino") && look.part_count == 4) {
            return bombardino(look, spin_time, motion);
        }
        if (look.model == asset_id("plane.patapim") && look.part_count == 7) {
            return patapim(look, cycle(look.parts[5]), active, motion);
        }
        if (look.model == asset_id("plane.cappuccina") && look.part_count == 7) {
            return cappuccina(look, cycle(look.parts[5]), active, motion);
        }
    }

    CraftPose pose;
    pose.body.offset = look.body_at;
    for (usize i = 0; i < look.part_count; ++i) {
        const auto& part = look.parts.at(i);
        pose.parts.at(i) = part_pose(part, part.swing == 0.0f ? spin_time : 0.0);
    }
    return pose;
}

std::array<Vec3, 2> craft_nozzles(const CraftLook& look, const CraftPose& pose) noexcept {
    // Heel and hull points are local to the individual meshes. In particular
    // the front sneakers come together as the board opens under the shark.
    const auto at = [](const PartPose& part, Vec3 point) {
        return part.offset + part.rotation * (point * part.scale);
    };
    if (look.model == asset_id("plane.tung") && look.part_count == 4) {
        return {at(pose.parts[2], {-0.25f, 0.65f, -1.35f}),
                at(pose.parts[3], {0.5f, 0.65f, -1.30f})};
    }
    if (look.model == asset_id("plane.tralalero") && look.part_count == 7) {
        return {at(pose.parts[0], {-0.45f, 1.05f, -3.60f}),
                at(pose.parts[1], {0.75f, 1.05f, -3.55f})};
    }
    if (look.model == asset_id("plane.lirili") && look.part_count == 5) {
        return {at(pose.parts[3], {0, 0.8f, -3.15f}), at(pose.parts[2], {0, 0.8f, -3.85f})};
    }
    if (look.model == asset_id("plane.chimpanzini")) {
        return {at(pose.body, {1.30f, 2.30f, -0.70f}), at(pose.body, {-1.20f, 2.20f, -0.25f})};
    }
    if (look.model == asset_id("plane.bombardino")) {
        return {at(pose.body, {8.73f, 2.30f, -1.20f}), at(pose.body, {-8.73f, 2.30f, -1.20f})};
    }
    if (look.model == asset_id("plane.patapim") && look.part_count == 7) {
        return {at(pose.parts[5], {-0.45f, 0.92f, -4.65f}),
                at(pose.parts[6], {0.45f, 0.92f, -4.65f})};
    }
    if (look.model == asset_id("plane.cappuccina") && look.part_count == 7) {
        return {at(pose.parts[5], {-0.15f, 0.83f, -0.74f}),
                at(pose.parts[6], {0.15f, 0.83f, -0.74f})};
    }
    return look.nozzles;
}

} // namespace g2t::view
