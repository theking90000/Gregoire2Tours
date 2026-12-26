#include <g2t/view/craft_look.hpp>

namespace g2t::view {

namespace {

[[nodiscard]] Quat turn(Vec3 degrees) noexcept {
    return Quat::from_euler({radians(degrees.x), radians(degrees.y), radians(degrees.z)});
}

} // namespace

void pose_body(const CraftLook& look, CraftMotion motion, Quat& rotation, Vec3& shift) noexcept {
    if (motion.crouch > 0.0f) {
        const Quat tucked = Quat::from_axis_angle(kRight, radians(look.duck_pitch));
        rotation          = slerp(rotation, tucked, motion.crouch);
        shift             = lerp(shift, look.duck_shift, motion.crouch);
        shift.y -= motion.remaining_dip * motion.crouch;
    } else if (motion.jump > 0.0f) {
        rotation = rotation * turn(look.jump_turn * motion.jump);
        shift.y  = lerp(shift.y, 1.6f, motion.jump);
    }
}

PartPoses craft_parts(const CraftLook& look, Seconds run_time, Seconds spin_time,
                      CraftMotion motion) noexcept {
    PartPoses poses{};
    const f32 stride = 1.0f - motion.crouch - motion.jump;
    for (usize i = 0; i < look.part_count; ++i) {
        const auto& part = look.parts.at(i);
        // Keep rotating propellers, but settle the running cycle into the fold.
        const Seconds clock    = part.swing == 0.0f ? spin_time : run_time;
        Quat          rotation = part_rotation(part, clock, 0.0f, stride);
        Vec3          anchor   = part.at;
        if (stride < 1.0f) {
            rotation = turn(part.fold * motion.crouch + part.jump_fold * motion.jump) * rotation;
            anchor   = anchor + part.slide * motion.crouch + part.jump_slide * motion.jump;
        }
        if (part.parent != 0) {
            const auto& parent = look.parts.at(part.parent - 1);
            const auto& pose   = poses.at(part.parent - 1);
            anchor             = pose.offset + pose.rotation * (parent.pivot + anchor - parent.at);
            rotation           = pose.rotation * rotation;
        }
        poses.at(i) = {.rotation = rotation, .offset = anchor - rotation * part.pivot};
    }
    return poses;
}

} // namespace g2t::view
