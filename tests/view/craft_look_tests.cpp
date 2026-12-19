#include <g2t/core/math.hpp>
#include <g2t/view/craft_look.hpp>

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
