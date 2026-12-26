#include <g2t/core/math.hpp>
#include <g2t/view/craft_look.hpp>
#include <g2t/view/scene_view.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <numbers>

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
