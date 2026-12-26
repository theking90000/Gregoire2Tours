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
          view::CraftMotion{.crouch = 0.32f}}) {
        const auto poses = view::craft_parts(look, 0.15, 0.0, motion);
        for (usize side = 0; side < 2; ++side) {
            const auto& thigh = look.parts.at(side);
            const auto& shin  = look.parts.at(side + 2);
            const auto& top   = poses.at(side);
            const auto& lower = poses.at(side + 2);
            const Vec3  knee  = thigh.pivot + (shin.at - thigh.at);
            CHECK(
                near(top.offset + top.rotation * knee, lower.offset + lower.rotation * shin.pivot));
        }
    }
    const auto jump = view::craft_parts(look, 0.15, 0.0, {.jump = 1.0f});
    CHECK((jump[0].rotation * -kUp).z > 0.8f);  // one thigh raised in front
    CHECK((jump[3].rotation * -kUp).z < -0.8f); // opposite foot trailing
}

TEST_CASE("carpet: feet stay planted on the deck while propellers and evasions keep moving") {
    for (const auto* id : {"tung", "tralalero", "chimpanzini", "bombardino", "lirili"}) {
        CAPTURE(id);
        const auto* craft = testing::game_crafts().find(id);
        REQUIRE(craft != nullptr);
        const auto look = app::look_of(*craft, craft->liveries.front());
        // At zero run time the feet are level. Keep the same propeller clock.
        const auto level  = view::craft_parts(look, 0, 0.3, {});
        const auto riding = view::craft_parts(look, 0.15, 0.3, {.riding = 1});
        const auto jump   = view::craft_parts(look, 0.15, 0.3, {.jump = 1, .riding = 1});
        const auto duck   = view::craft_parts(look, 0.15, 0.3, {.crouch = 1, .riding = 1});
        bool       jumps  = false;
        bool       ducks  = false;
        for (usize i = 0; i < look.part_count; ++i) {
            CHECK(near(level.at(i).offset, riding.at(i).offset));
            CHECK(near(level.at(i).rotation, riding.at(i).rotation));
            jumps |= !near(jump.at(i).rotation, riding.at(i).rotation);
            ducks |= !near(duck.at(i).rotation, riding.at(i).rotation);
        }
        CHECK(jumps);
        CHECK(ducks);
    }
}

TEST_CASE("craft parts: every crouched brainrot clears the floor and the helicopter skids") {
    const auto models = assets::Catalog::parse(testing::game_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    for (const auto* id : {"tung", "tralalero", "chimpanzini", "bombardino", "lirili"}) {
        CAPTURE(id);
        const auto* craft = testing::game_crafts().find(id);
        REQUIRE(craft != nullptr);
        const auto look = app::look_of(*craft, craft->liveries.front());
        REQUIRE(look.articulated());
        Quat rotation = Quat::from_euler({.pitch = 0.1f, .roll = -0.5f});
        Vec3 shift{0, 0.6f, 0};
        view::pose_body(look, {.crouch = 1.0f}, rotation, shift);
        CHECK(near(rotation, Quat::from_axis_angle(kRight, radians(look.duck_pitch))));
        CHECK(near(shift, look.duck_shift));

        const f32  height     = sim::kLanes.ground_height - sim::kLanes.duck_depth + shift.y;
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
            const f32  base   = height + (rotation * (pose.offset - look.centre)).y;
            const Vec3 up     = conjugate(rotation * pose.rotation) * kUp;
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
                const f32 y = base + dot(up, point);
                bottom      = std::min(bottom, y - sweep);
                top         = std::max(top, y + sweep);
            }
            CHECK(bottom > 0.0f);
            CHECK(top < world::Heights{}.duck_bottom);
        };
        check_mesh(look.model, {.rotation = {}, .offset = look.body_at});
        const auto poses = view::craft_parts(look, 0.15, 0.0, {.crouch = 1.0f});
        for (usize i = 0; i < look.part_count; ++i) {
            const auto& part  = look.parts.at(i);
            const bool  spins = part.speed != 0.0f && part.swing == 0.0f;
            check_mesh(part.model, poses.at(i), spins ? &part : nullptr);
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
