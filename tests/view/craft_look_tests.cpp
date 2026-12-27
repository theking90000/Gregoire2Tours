#include <g2t/assets/catalog.hpp>
#include <g2t/assets/gltf.hpp>
#include <g2t/core/math.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/craft_look.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/world/segment.hpp>

#include "game_shop.hpp"
#include <doctest/doctest.h>
#include <support/approx.hpp>
#include <support/shop_data.hpp>

#include <algorithm>
#include <limits>
#include <numbers>
#include <span>

// A craft's spinning parts (C33 T3, decision 5): craft × translation(at) ×
// rotation(axis, speed·t) × translation(−pivot).

using namespace g2t;
using testing::near;
using view::CraftPart;
using view::part_pose;

namespace {

// Where a point of the part's own model goes on the craft at `time`.
[[nodiscard]] Vec3 placed(const CraftPart& part, Vec3 point, f64 time) {
    const view::PartPose pose = part_pose(part, time);
    return pose.offset + (pose.rotation * point);
}

} // namespace

TEST_CASE("craft parts: the pivot stays on the axis, the rest turns about it") {
    // The helicopter's rotor (crafts.json): +9 rad/s about +y.
    const CraftPart rotor{
        .model = asset_id("plane.helicopter.azur.rotor"),
        .at    = {0.0f, 12.553f, 6.075f},
        .pivot = {-4.029f, 0.4f, 0.0f},
        .axis  = {0.0f, 1.0f, 0.0f},
        .speed = 9.0f,
    };
    for (const f64 time : {0.0, 0.1, 1.7, 3600.0}) {
        CAPTURE(time);
        CHECK(near(placed(rotor, rotor.pivot, time), rotor.at, 1e-3f));
    }
    // At rest: only moved, the pivot onto `at`.
    const Vec3 tip = rotor.pivot + Vec3{10.0f, 0.0f, 0.0f};
    CHECK(near(placed(rotor, tip, 0.0), rotor.at + Vec3{10.0f, 0.0f, 0.0f}, 1e-3f));
    // A quarter turn later (right-hand rule about +y): +x goes to −z.
    const f64 quarter = (0.5 * std::numbers::pi) / 9.0;
    CHECK(near(placed(rotor, tip, quarter), rotor.at + Vec3{0.0f, 0.0f, -10.0f}, 1e-3f));
    // The angle wraps: as precise an hour into the game.
    const f64 turns = 2.0 * std::numbers::pi / 9.0;
    CHECK(near(placed(rotor, tip, 1000.0 * turns), placed(rotor, tip, 0.0), 1e-2f));
}

TEST_CASE("craft parts: alternating steps reverse around fixed hips and rest at time zero") {
    const Vec3      hip{0, 6, 0};
    const Vec3      foot{0, 0, 0};
    const CraftPart left{.model = asset_id("plane.tung.left"),
                         .at    = hip,
                         .pivot = hip,
                         .axis  = kRight,
                         .speed = 10,
                         .swing = 0.39f};
    CraftPart       right = left;
    right.swing           = -left.swing;
    CHECK(near(placed(left, foot, 0), foot, 1e-4f));
    const f64 quarter = std::numbers::pi / (2 * left.speed);
    CHECK(near(placed(left, hip, quarter), hip, 1e-4f));
    CHECK(placed(left, foot, quarter).z < -2.0f);
    CHECK(placed(right, foot, quarter).z > 2.0f);
    CHECK(near(placed(left, foot, quarter * 3), placed(right, foot, quarter), 1e-4f));
}

TEST_CASE("craft parts: Tung's shins follow the knees through a jump and a landing") {
    const auto* tung = testing::game_crafts().find("tung");
    REQUIRE(tung != nullptr);
    const auto look = app::look_of(*tung, tung->liveries.front());
    REQUIRE(look.part_count == 4);
    for (const auto motion :
         {view::CraftMotion{}, view::CraftMotion{.jump = 0.4f}, view::CraftMotion{.jump = 1.0f},
          view::CraftMotion{.landing = 1}, view::CraftMotion{.riding = 0.5f, .turn = 1},
          view::CraftMotion{.crouch = 1, .riding = 1}}) {
        const auto poses = view::craft_pose(look, 0.15, 0.0, motion);
        for (usize side = 0; side < 2; ++side) {
            const auto& thigh = look.parts.at(side);
            const auto& shin  = look.parts.at(side + 2);
            const auto& top   = poses.parts.at(side);
            const auto& lower = poses.parts.at(side + 2);
            const Vec3  knee  = thigh.pivot + (shin.at - thigh.at);
            CHECK(near(top.offset + top.rotation * (knee * top.scale),
                       lower.offset + lower.rotation * shin.pivot));
        }
    }
    const auto jump = view::craft_pose(look, 0.15, 0.0, {.jump = 1.0f});
    CHECK((jump.parts[0].rotation * -kUp).z > 0.8f);  // one thigh raised in front
    CHECK((jump.parts[3].rotation * -kUp).z < -0.8f); // opposite foot trailing
}

TEST_CASE("carpet: the runners keep every sole in the flat strip through turns and evasions") {
    const auto models = assets::Catalog::parse(testing::game_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    struct Supports {
        const char* id;
        usize       first_foot;
        usize       first_leg;
        usize       count;
        f32         joint_height;
    };
    for (const auto& rig : {Supports{"tung", 2, 0, 2, 0}, Supports{"tralalero", 0, 4, 3, 0},
                            Supports{"lirili", 2, 0, 2, 0}, Supports{"patapim", 5, 3, 2, 2.71f},
                            Supports{"cappuccina", 5, 3, 2, 3.18f * 1.00206f}}) {
        CAPTURE(rig.id);
        const auto* craft = testing::game_crafts().find(rig.id);
        REQUIRE(craft != nullptr);
        const auto look  = app::look_of(*craft, craft->liveries.front());
        const auto level = view::craft_pose(look, 0.5, 0.0, {.riding = 1});
        for (usize side = 0; side < rig.count; ++side) {
            const usize i = rig.first_foot + side;
            CAPTURE(i);
            const auto& foot  = level.parts.at(i);
            const auto* entry = models->find(look.parts.at(i).model);
            REQUIRE(entry != nullptr);
            const auto& file = entry->variants.front().file;
            const auto  data = testing::game_asset(file);
            const auto  mesh = assets::load_glb(std::as_bytes(std::span{data}), file);
            REQUIRE(mesh.has_value());
            Box bounds = kEmptyBox;
            for (const auto& v : mesh->vertices) {
                bounds = enclose(bounds, foot.offset + foot.rotation * (v.position * foot.scale));
            }
            CHECK(near(bounds.min.y, 0, 0.001f));
            CHECK(bounds.min.x > -5.9f);
            CHECK(bounds.max.x < 5.9f);
            CHECK(bounds.min.z > -6.0f);
            CHECK(bounds.max.z < 13.0f);
            for (const auto motion :
                 {view::CraftMotion{.riding = 1, .turn = 1},
                  view::CraftMotion{.jump = 1, .jump_phase = 0.5f, .riding = 1, .turn = -1},
                  view::CraftMotion{.riding = 1, .landing = 1},
                  view::CraftMotion{.crouch = 1, .riding = 1}}) {
                const auto pose = view::craft_pose(look, 1.3, 0, motion);
                CHECK(near(pose.parts.at(i).rotation, foot.rotation));
                CHECK(near(pose.parts.at(i).offset, foot.offset));
                CHECK(near(pose.parts.at(i).scale, foot.scale));
                CHECK_FALSE(near(pose.body.rotation, level.body.rotation));
                const usize limb_index = rig.first_leg + side;
                const auto& limb       = pose.parts.at(limb_index);
                const auto& hinge      = look.parts.at(limb_index);
                const auto& shoe       = look.parts.at(i);
                const Vec3  tip        = hinge.pivot + shoe.at - hinge.at + kUp * rig.joint_height;
                const Vec3  joint      = shoe.pivot + kUp * rig.joint_height;
                CHECK(near(limb.offset + limb.rotation * (tip * limb.scale),
                           foot.offset + foot.rotation * joint));
            }
        }
    }
}

TEST_CASE(
    "craft parts: Cappuccina turns once during a jump and stays facing forward on the board") {
    const auto* craft = testing::game_crafts().find("cappuccina");
    REQUIRE(craft != nullptr);
    const auto look = app::look_of(*craft, craft->liveries.front());
    for (const f32 board : {0.0f, 1.0f}) {
        f32 turn     = 0;
        f32 previous = 0;
        for (u32 i = 0; i <= 8; ++i) {
            const auto pose = view::craft_pose(
                look, 1.0, 0, {.jump = 1, .jump_phase = static_cast<f32>(i) / 8, .riding = board});
            const Vec3 front = pose.body.rotation * -kForward;
            const f32  yaw   = std::atan2(front.x, front.z);
            turn += angle_delta(previous, yaw);
            previous = yaw;
        }
        CHECK(near(turn, (1 - board) * kTau));
    }
}

TEST_CASE("carpet: the stride fades with the roll and stays off between board and jetpack") {
    view::CarpetMotion          carpet;
    constexpr view::CarpetFrame kOpen{.left = 10, .duration = 15};
    const auto ride = [&](view::CraftMotion before, view::CarpetFrame frame, f32 boost) {
        const auto cloth = carpet.update(frame, {}, {}, boost, 1.0f / 60);
        return view::runner_motion(before, {}, cloth, boost, 0, 1.0f / 60);
    };
    auto motion = ride({}, {.left = 14.88, .duration = 15}, 0);
    CHECK(motion.stride() > 0.5f);
    motion = ride(motion, kOpen, 0);
    for (const f32 boost : {0.1f, 0.3f, 0.6f, 1.0f, 0.6f, 0.3f, 0.1f, 0.0f}) {
        motion = ride(motion, kOpen, boost);
        CHECK(near(motion.stride(), 0));
        CHECK(near(motion.riding + motion.boost, 1));
    }
    CHECK(near(motion.riding, 1));
    // A rescue tears the carpet away immediately, but the stance releases over time.
    motion = ride(motion, {}, 0);
    CHECK(motion.riding > 0.5f);
    CHECK(motion.riding < 1);
    const auto interrupted = ride({.jump = 1}, {}, 0.05f);
    CHECK(interrupted.jump > 0.5f);
    CHECK(interrupted.jump < 1);
}

TEST_CASE("carpet: the banana stays planted as the peels follow a landing") {
    const auto* craft = testing::game_crafts().find("chimpanzini");
    REQUIRE(craft != nullptr);
    const auto             look = app::look_of(*craft, craft->liveries.front());
    const view::CarpetRide board{.craft = {}, .cloth = {}, .size = 1, .unfurled = 1};
    const auto             landing = view::runner_motion({}, {.landing = 1}, board, 0, 0, 0.1f);
    const auto             follow  = view::runner_motion(landing, {}, board, 0, 0, 1.0f / 60);
    const auto             level   = view::craft_pose(look, 0.5, 0, {.riding = 1});
    CHECK(near(level.body.offset.y, 0));
    for (const auto motion :
         {view::CraftMotion{.riding = 1, .turn = 1}, view::CraftMotion{.jump = 1, .riding = 1},
          view::CraftMotion{.crouch = 1, .riding = 1}, landing, follow}) {
        const auto pose = view::craft_pose(look, 0.7, 0, motion);
        CHECK(near(pose.body.offset, level.body.offset));
        CHECK(near(pose.body.rotation, level.body.rotation));
    }
    const auto recovery = view::craft_pose(look, 0.7, 0, follow);
    CHECK_FALSE(near(recovery.parts[0].rotation, level.parts[0].rotation));
    CHECK_FALSE(near(recovery.parts[1].rotation, level.parts[1].rotation));
}

TEST_CASE("carpet: Bombardino carries the propellers and swinging load through a bank") {
    const auto* craft = testing::game_crafts().find("bombardino");
    REQUIRE(craft != nullptr);
    const auto look   = app::look_of(*craft, craft->liveries.front());
    const auto models = assets::Catalog::parse(testing::game_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    const auto* entry = models->find(look.parts[3].model);
    REQUIRE(entry != nullptr);
    const auto& file = entry->variants.front().file;
    const auto  data = testing::game_asset(file);
    const auto  load = assets::load_glb(std::as_bytes(std::span{data}), file);
    REQUIRE(load.has_value());
    const view::CarpetRide board{.craft = {}, .cloth = {}, .size = 1, .unfurled = 1};
    const auto             bank     = view::runner_motion({}, {}, board, 0, 1, 0.1f);
    const auto             recovery = view::runner_motion(bank, {}, board, 0, 0, 0.05f);
    CHECK(bank.trailing_turn < 1);
    CHECK(recovery.trailing_turn > 0);
    CHECK(recovery.trailing_turn < bank.trailing_turn);
    for (const auto motion : {bank, recovery, view::CraftMotion{.jump = 1, .riding = 1},
                              view::CraftMotion{.riding = 1, .landing = 1},
                              view::CraftMotion{.crouch = 1, .riding = 1}}) {
        const auto pose  = view::craft_pose(look, 0.7, 0.4, motion);
        const auto later = view::craft_pose(look, 0.7, 0.5, motion);
        for (usize i = 0; i < 2; ++i) {
            const auto& prop = look.parts.at(i);
            const auto& now  = pose.parts.at(i);
            CHECK(near(now.offset + now.rotation * prop.pivot,
                       pose.body.offset + pose.body.rotation * (prop.at - look.body_at)));
            CHECK_FALSE(near(now.rotation, later.parts.at(i).rotation));
        }
        const auto& payload = pose.parts[3];
        f32         lowest  = std::numeric_limits<f32>::max();
        for (const auto& v : load->vertices) {
            lowest = std::min(lowest, (payload.offset + payload.rotation * v.position).y);
        }
        CHECK(lowest > 0);
    }
}

TEST_CASE("craft parts: every crouched brainrot clears the floor and the helicopter skids") {
    const auto models = assets::Catalog::parse(testing::game_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    for (const auto* id :
         {"tung", "tralalero", "chimpanzini", "bombardino", "lirili", "patapim", "cappuccina"}) {
        CAPTURE(id);
        const auto* craft = testing::game_crafts().find(id);
        REQUIRE(craft != nullptr);
        const auto look = app::look_of(*craft, craft->liveries.front());
        REQUIRE(look.articulated());
        const auto check_mesh = [&](AssetId model, view::PartPose pose,
                                    const CraftPart* rotor = nullptr) {
            const auto* entry = models->find(model);
            REQUIRE(entry != nullptr);
            const auto& file = entry->variants.front().file;
            CAPTURE(file);
            const auto data = testing::game_asset(file);
            const auto mesh = assets::load_glb(std::as_bytes(std::span{data}), file);
            REQUIRE(mesh.has_value());
            REQUIRE_FALSE(mesh->vertices.empty());
            const f32  base   = 0.7f + pose.offset.y; // underpass clearance above the ground
            const Vec3 up     = conjugate(pose.rotation) * kUp;
            f32        bottom = std::numeric_limits<f32>::max();
            f32        top    = std::numeric_limits<f32>::lowest();
            for (const auto& vertex : mesh->vertices) {
                Vec3 point = vertex.position;
                f32  sweep = 0;
                if (rotor) {
                    // Project the whole circle swept by each blade vertex onto world Y.
                    const Vec3 axis = rotor->axis;
                    point           = rotor->pivot + axis * dot(axis, point - rotor->pivot);
                    sweep           = length(vertex.position - point) * length(cross(axis, up));
                }
                const f32 y = base + dot(up, point) * pose.scale;
                bottom      = std::min(bottom, y - sweep);
                top         = std::max(top, y + sweep);
            }
            CHECK(bottom > 0.0f);
            CHECK(top < world::Heights{}.duck_bottom);
        };
        const auto check_pose = [&](f32 riding) {
            const auto pose = view::craft_pose(look, 0.15, 0.0, {.crouch = 1.0f, .riding = riding});
            check_mesh(look.model, pose.body);
            for (usize i = 0; i < look.part_count; ++i) {
                const auto& part  = look.parts.at(i);
                const bool  spins = part.speed != 0.0f && part.swing == 0.0f;
                check_mesh(part.model, pose.parts.at(i), spins ? &part : nullptr);
            }
        };
        check_pose(0);
        check_pose(0.5f);
        check_pose(1);
    }
}

TEST_CASE("jetpack: the two jets stay on the same heel or hull points as the board recedes") {
    const auto models = assets::Catalog::parse(testing::game_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    struct Mounts {
        const char*          id;
        std::array<usize, 2> parts;
    };
    constexpr usize kBody = view::CraftLook::kMaxParts;
    for (const auto& [id, parts] :
         {Mounts{"tung", {2, 3}}, Mounts{"tralalero", {0, 1}}, Mounts{"lirili", {3, 2}},
          Mounts{"chimpanzini", {kBody, kBody}}, Mounts{"bombardino", {kBody, kBody}},
          Mounts{"patapim", {5, 6}}, Mounts{"cappuccina", {5, 6}}}) {
        CAPTURE(id);
        const auto* craft = testing::game_crafts().find(id);
        REQUIRE(craft != nullptr);
        const auto look = app::look_of(*craft, craft->liveries.front());
        REQUIRE(look.nozzle_count == parts.size());
        for (usize i = 0; i < parts.size(); ++i) {
            CAPTURE(i);
            const usize part = parts.at(i);
            const auto* entry =
                models->find(part == kBody ? look.model : look.parts.at(part).model);
            REQUIRE(entry != nullptr);
            const auto& file = entry->variants.front().file;
            const auto  data = testing::game_asset(file);
            const auto  mesh = assets::load_glb(std::as_bytes(std::span{data}), file);
            REQUIRE(mesh.has_value());
            const auto local_nozzle = [&](view::CraftMotion motion) {
                const auto  pose  = view::craft_pose(look, 1.3, 0, motion);
                const auto& mount = part == kBody ? pose.body : pose.parts.at(part);
                const Vec3  point = view::craft_nozzles(look, pose).at(i);
                return conjugate(mount.rotation) * (point - mount.offset) / mount.scale;
            };
            const Vec3 anchor = local_nozzle({.riding = 1});
            CHECK(std::ranges::any_of(mesh->vertices, [&](const auto& vertex) {
                return distance(vertex.position, anchor) < 0.5f;
            }));
            CHECK(near(local_nozzle({.riding = 0.5f, .boost = 0.5f}), anchor));
            CHECK(near(local_nozzle({.boost = 1}), anchor));
            CHECK(near(local_nozzle({.jump = 0.8f, .jump_phase = 0.35f, .turn = 1}), anchor));
        }
    }
}

TEST_CASE("craft parts: the airliner's look has none, its points C18's and C25's") {
    const view::CraftLook& look = view::kAirlinerLook;
    CHECK(look.spinning().empty());
    REQUIRE(look.trail_points().size() == 2);
    // The wingtip 22.5 m out, 1.6 m under, 6 m behind the centre (C18).
    CHECK(near(look.trails[0] - look.centre, Vec3{22.5f, -1.6f, -6.0f}, 1e-3f));
    CHECK(near(look.trails[1] - look.centre, Vec3{-22.5f, -1.6f, -6.0f}, 1e-3f));
    // The nozzle 6.8 m out, 3.6 m under, 1.2 m ahead (C25).
    CHECK(near(look.nozzles[0] - look.centre, Vec3{6.8f, -3.6f, 1.2f}, 1e-3f));
    CHECK(view::craft_nozzles(look, {}) == look.nozzles);
}

TEST_CASE("wind rotors: phase is stable per placement, turn and time keep the hub fixed") {
    const world::Rotor rotor{.parent = asset_id("mast"),
                             .model  = asset_id("blades"),
                             .at     = {0, 111, -11},
                             .pivot  = {0, 24, 0},
                             .speed  = 0.96f};
    const Vec3d        support{150, 0, 1'000'000.5};
    const auto         pose = view::rotor_pose(rotor, support, 3.0);
    CHECK(near(pose.rotation, view::rotor_pose(rotor, support, 3.0).rotation));
    CHECK_FALSE(near(pose.rotation, view::rotor_pose(rotor, support, 4.0).rotation));
    CHECK_FALSE(near(pose.rotation, view::rotor_pose(rotor, {-150, 0, support.z}, 3.0).rotation));
    for (int i = 0; i < 4; ++i) {
        const auto turn = Quat::from_axis_angle(kUp, static_cast<f32>(i) * kPi * 0.5f);
        const Vec3 hub  = turn * pose.offset + (turn * pose.rotation) * rotor.pivot;
        CHECK(near(hub, turn * rotor.at, 1e-4f));
    }
}

TEST_CASE("carpet: the aircraft leads the turn with both feet on the cloth, even in a climb") {
    view::CarpetMotion      motion;
    const view::CarpetFrame flying{.left = 12, .duration = 15};
    const Quat              attitude = view::flight_rotation(radians(16), radians(12), radians(3));
    const auto              turn     = motion.update(flying, attitude, {250, 100}, 0, 0.045f);
    CHECK(near(turn.craft * kUp, turn.cloth * kUp));
    CHECK((turn.craft * -kForward).x > (turn.cloth * -kForward).x);
    const auto held = motion.update(flying, attitude, {}, 0, 0);
    CHECK(near(held.craft, turn.craft));
    CHECK(near(held.cloth, turn.cloth));
    CHECK(near(held.bend, turn.bend));
    const auto soaring = motion.update(flying, attitude, {250, 100}, 1, 0.1f);
    CHECK(soaring.size == 0);
    CHECK(near(soaring.craft, attitude));
    const auto landed = motion.update(flying, attitude, {}, 0, 1);
    CHECK(landed.size == 1);
    CHECK(landed.unfurled == 1);
    CHECK(near(landed.craft, attitude));
}
