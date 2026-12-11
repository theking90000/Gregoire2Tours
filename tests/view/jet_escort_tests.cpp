#include <g2t/gfx/camera.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/jet_escort.hpp>
#include <g2t/view/runner_camera.hpp>

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <string_view>

using namespace g2t;
using view::EscortFrame;
using view::EscortStage;

namespace {

constexpr view::JetEscortSettings kSettings{};
constexpr f32                     kDt    = 1.0f / 60.0f;
constexpr f64                     kSpeed = 200.0; // m/s along the run
constexpr f64                     kBack  = 75.0;  // the camera behind the plane

// A plane flying along lane 1 (x = 0) at 18 m, `time` seconds in.
[[nodiscard]] Vec3d plane_at(f64 time, f64 x = 0.0) {
    return {x, 18.0, 1000.0 + kSpeed * time};
}

// Plays `seconds` of a stage whose progress goes from 0 to 1 over
// `duration` (0: no progress), the plane at `x`.
void play(view::JetEscort& escort, f64& time, EscortStage stage, f64 seconds, f64 duration = 0.0,
          f64 x = 0.0) {
    const auto steps = static_cast<int>(std::lround(seconds / kDt));
    for (int i = 0; i < steps; ++i) {
        time += kDt;
        const f32 progress =
            duration > 0.0 ? static_cast<f32>(static_cast<f64>(i + 1) * kDt / duration) : 0.0f;
        const Vec3d plane = plane_at(time, x);
        escort.update(plane, plane.z - kBack, 0.0f,
                      EscortFrame{.stage = stage, .progress = progress}, kDt);
    }
}

// A jet's offset from the plane.
[[nodiscard]] Vec3 offset(const view::JetEscort& escort, usize jet, f64 time, f64 x = 0.0) {
    const Vec3d plane = plane_at(time, x);
    const Vec3d p     = escort.jets().at(jet).position;
    return {
        static_cast<f32>(p.x - plane.x),
        static_cast<f32>(p.y - plane.y),
        static_cast<f32>(p.z - plane.z),
    };
}

} // namespace

TEST_CASE("jet escort: absent, nothing to draw") {
    view::JetEscort escort;
    escort.update(plane_at(0.0), plane_at(0.0).z - kBack, 0.0f, std::nullopt, kDt);
    CHECK_FALSE(escort.visible());
}

TEST_CASE("jet escort: arrives from behind the camera, out to the sides, into its places") {
    view::JetEscort escort;
    f64             time  = 0.0;
    const Vec3d     plane = plane_at(time);
    escort.update(plane, plane.z - kBack, 0.0f, EscortFrame{.stage = EscortStage::Arriving}, 0.0f);
    REQUIRE(escort.visible());
    for (usize jet = 0; jet < view::JetEscort::kJets; ++jet) {
        CAPTURE(jet);
        const Vec3 start = offset(escort, jet, time);
        CHECK(start.z < -static_cast<f32>(kBack)); // behind the camera
        CHECK(std::fabs(start.x) > kSettings.side * 2.0f);
    }
    CHECK(offset(escort, 0, time).x > 0.0f); // the first on the plane's left (+x)
    CHECK(offset(escort, 1, time).x < 0.0f);

    play(escort, time, EscortStage::Arriving, 1.2, 1.2);
    play(escort, time, EscortStage::Present, 0.5);
    for (usize jet = 0; jet < view::JetEscort::kJets; ++jet) {
        CAPTURE(jet);
        const Vec3 place = offset(escort, jet, time);
        // Their places (decision 12), give or take the maneuvers.
        CHECK(std::fabs(place.x) == doctest::Approx(kSettings.side).epsilon(0.15));
        CHECK(place.y == doctest::Approx(kSettings.above).epsilon(0.5));
        CHECK(place.z == doctest::Approx(-kSettings.back).epsilon(0.5));
    }
}

TEST_CASE("jet escort: maneuvers stay discreet, and never lower than their places") {
    view::JetEscort escort;
    f64             time = 0.0;
    play(escort, time, EscortStage::Arriving, 1.2, 1.2);
    bool moved = false;
    for (int i = 0; i < 20 * 60; ++i) {
        play(escort, time, EscortStage::Present, kDt);
        for (usize jet = 0; jet < view::JetEscort::kJets; ++jet) {
            const Vec3 place = offset(escort, jet, time);
            REQUIRE(std::fabs(place.x) > kSettings.side - 2.5f);
            REQUIRE(std::fabs(place.x) < kSettings.side + 4.0f);
            REQUIRE(place.y > kSettings.above - kSettings.sway_height - 0.1f);
            REQUIRE(place.y < kSettings.above + 3.0f);
            REQUIRE(place.z > -kSettings.back - 6.0f);
            REQUIRE(place.z < -kSettings.back + 6.0f);
            moved = moved || std::fabs(place.z + kSettings.back) > 2.0f;
        }
    }
    CHECK(moved); // they do shift now and then
}

TEST_CASE("jet escort: follows a lane change with a lag, never too far behind, banking") {
    view::JetEscort escort;
    f64             time = 0.0;
    play(escort, time, EscortStage::Arriving, 1.2, 1.2);
    play(escort, time, EscortStage::Present, 1.0);
    const f32 lane = sim::kLanes.lane_spacing;
    // The plane jumps a lane to the left (+x) at once: the worst case.
    f32 most_bank = 0.0f;
    f32 least_gap = 1e9f;
    for (int i = 0; i < 90; ++i) {
        play(escort, time, EscortStage::Present, kDt, 0.0, lane);
        const Vec3 left = offset(escort, 0, time, lane);
        least_gap       = std::fmin(least_gap, left.x);
        const Quat q    = escort.jets().at(0).rotation;
        // The left wing's height: the bank.
        most_bank = std::fmax(most_bank, -(q * Vec3{1.0f, 0.0f, 0.0f}).y);
        if (i == 5) {
            CHECK(left.x < kSettings.side - 3.0f); // lagging
        }
    }
    CHECK(least_gap >= kSettings.side - kSettings.max_lag.x - 2.6f);
    CHECK(most_bank > 0.2f); // leaning into it
    CHECK(offset(escort, 0, time, lane).x == doctest::Approx(kSettings.side).epsilon(0.15));
}

TEST_CASE("jet escort: leaves behind the camera, then is gone") {
    view::JetEscort escort;
    f64             time = 0.0;
    play(escort, time, EscortStage::Arriving, 1.2, 1.2);
    play(escort, time, EscortStage::Present, 2.0);
    play(escort, time, EscortStage::Leaving, 1.5, 1.5);
    for (usize jet = 0; jet < view::JetEscort::kJets; ++jet) {
        CHECK(offset(escort, jet, time).z < -static_cast<f32>(kBack) - 100.0f);
    }
    escort.update(plane_at(time), plane_at(time).z - kBack, 0.0f, std::nullopt, kDt);
    CHECK_FALSE(escort.visible());
    // A new bump: from behind the camera again.
    escort.update(plane_at(time), plane_at(time).z - kBack, 0.0f,
                  EscortFrame{.stage = EscortStage::Arriving}, kDt);
    CHECK(offset(escort, 0, time).z < -static_cast<f32>(kBack));
}

TEST_CASE("jet escort: a pause freezes them") {
    view::JetEscort escort;
    f64             time = 0.0;
    play(escort, time, EscortStage::Arriving, 1.2, 1.2);
    play(escort, time, EscortStage::Present, 1.3);
    const Vec3 before = offset(escort, 1, time);
    for (int i = 0; i < 60; ++i) {
        const Vec3d plane = plane_at(time);
        escort.update(plane, plane.z - kBack, 0.0f, EscortFrame{.stage = EscortStage::Present},
                      0.0f);
    }
    const Vec3 after = offset(escort, 1, time);
    CHECK(after.x == before.x);
    CHECK(after.y == before.y);
    CHECK(after.z == before.z);
}

TEST_CASE("jet escort: both jets in the picture, wide and upright, in every lane") {
    constexpr sim::FlightSettings kFlight{};
    struct Screen {
        const char* name   = "";
        f32         aspect = 1.0f;
        Rect        safe;
    };
    const Screen screens[] = {
        {"landscape", 16.0f / 9.0f, kUnitRect},
        {"portrait", 0.46f, {.min = {0.0f, 0.06f}, .max = {1.0f, 0.96f}}},
    };
    for (const Screen& screen : screens) {
        for (const i32 lane : {0, 1, 2}) {
            CAPTURE(std::string_view{screen.name});
            CAPTURE(lane);
            const f64 x = sim::lane_x(lane);
            // The camera and the jets settled on the plane in that lane.
            view::RunnerCamera camera;
            view::JetEscort    escort;
            f64                time = 0.0;
            view::CameraRig    rig;
            for (int i = 0; i < 4 * 60; ++i) {
                time += kDt;
                const Vec3d plane = plane_at(time, x);
                rig = camera.update(plane, kFlight.lanes.ground_height, 0.5f, kDt, screen.aspect,
                                    screen.safe, 1400.0f, kFlight.lanes);
                escort.update(plane, rig.eye.z, view::portrait_amount(screen.aspect),
                              EscortFrame{
                                  .stage    = i < 72 ? EscortStage::Arriving : EscortStage::Present,
                                  .progress = static_cast<f32>(i + 1) / 72.0f,
                              },
                              kDt);
            }
            const Mat4 vp = rig.camera.view_projection(ClipDepth::ZeroToOne);
            for (usize jet = 0; jet < view::JetEscort::kJets; ++jet) {
                CAPTURE(jet);
                const Vec3d centre = escort.jets().at(jet).position;
                // The jet's centre and its outer wing tip (8 m out).
                for (const f64 out : {0.0, 8.0}) {
                    CAPTURE(out);
                    const Vec3d point{centre.x + (jet == 0 ? out : -out), centre.y, centre.z};
                    const Vec2  seen = gfx::project(vp, relative_to(point, rig.eye))
                                           .value_or(Vec2{-1.0f, -1.0f}); // behind: a failure
                    CHECK(seen.x > 0.0f);
                    CHECK(seen.x < 1.0f);
                    CHECK(seen.y > 0.0f);
                    CHECK(seen.y < 1.0f);
                }
            }
        }
    }
}

TEST_CASE("jet escort: the capture, level with the plane and closer, both in the picture") {
    constexpr sim::FlightSettings kFlight{};
    struct Screen {
        const char* name   = "";
        f32         aspect = 1.0f;
        Rect        safe;
    };
    const Screen screens[] = {
        {"landscape", 16.0f / 9.0f, kUnitRect},
        {"portrait", 0.46f, {.min = {0.0f, 0.06f}, .max = {1.0f, 0.96f}}},
    };
    for (const Screen& screen : screens) {
        CAPTURE(std::string_view{screen.name});
        const f32          portrait = view::portrait_amount(screen.aspect);
        view::RunnerCamera camera;
        view::JetEscort    escort;
        f64                time = 0.0;
        view::CameraRig    rig;
        const auto         frame = [&](EscortStage stage, f32 progress, Vec3d plane) {
            rig = camera.update(plane, kFlight.lanes.ground_height, 0.5f, kDt, screen.aspect,
                                screen.safe, 1400.0f, kFlight.lanes);
            escort.update(plane, rig.eye.z, portrait,
                          EscortFrame{.stage = stage, .progress = progress}, kDt);
        };
        for (int i = 0; i < 3 * 60; ++i) {
            time += kDt;
            frame(i < 72 ? EscortStage::Arriving : EscortStage::Present,
                  static_cast<f32>(i + 1) / 72.0f, plane_at(time));
        }
        // The capture: the plane slows down and sinks (the view's surrender).
        const Vec3d caught = plane_at(time);
        Vec3d       plane  = caught;
        for (int i = 0; i < 90; ++i) {
            const f32  t     = static_cast<f32>(i + 1) * kDt;
            const auto taken = view::surrender(t, static_cast<f32>(kSpeed), 0.0f);
            plane            = {
                caught.x,
                caught.y - static_cast<f64>(taken.sink),
                caught.z + static_cast<f64>(taken.forward),
            };
            frame(EscortStage::Capture, t / 1.5f, plane);
        }
        const f32  side = lerp(kSettings.side, kSettings.portrait_side, portrait);
        const Mat4 vp   = rig.camera.view_projection(ClipDepth::ZeroToOne);
        for (usize jet = 0; jet < view::JetEscort::kJets; ++jet) {
            CAPTURE(jet);
            const Vec3d p = escort.jets().at(jet).position;
            const Vec3  at{
                static_cast<f32>(p.x - plane.x),
                static_cast<f32>(p.y - plane.y),
                static_cast<f32>(p.z - plane.z),
            };
            // Closer than their place, level with the plane, a little above.
            CHECK(std::fabs(at.x) ==
                  doctest::Approx(side - kSettings.capture_squeeze).epsilon(0.1));
            CHECK(at.y == doctest::Approx(kSettings.capture_above).epsilon(0.5));
            CHECK(at.z == doctest::Approx(-kSettings.capture_back).epsilon(0.5));
            for (const f64 out : {0.0, 8.0}) {
                CAPTURE(out);
                const Vec3d point{p.x + (jet == 0 ? out : -out), p.y, p.z};
                const Vec2  seen =
                    gfx::project(vp, relative_to(point, rig.eye)).value_or(Vec2{-1.0f, -1.0f});
                CHECK(seen.x > 0.0f);
                CHECK(seen.x < 1.0f);
                CHECK(seen.y > 0.0f);
                CHECK(seen.y < 1.0f);
            }
        }
    }
}

TEST_CASE("jet escort: the plane's surrender slows it to a stop and lets it sink") {
    constexpr f32 kAt   = 250.0f; // m/s
    const auto    start = view::surrender(0.0f, kAt, 0.0f);
    CHECK(start.forward == 0.0f);
    CHECK(start.sink == 0.0f);
    // It leaves at its own speed...
    const f32 dt = 0.001f;
    CHECK(view::surrender(dt, kAt, 0.0f).forward / dt == doctest::Approx(kAt).epsilon(0.01));
    // ...and stops after the glide.
    const f32 glide = kSettings.surrender_glide;
    CHECK(view::surrender(glide, kAt, 0.0f).forward == doctest::Approx(0.5f * kAt * glide));
    CHECK(view::surrender(glide + 1.0f, kAt, 0.0f).forward ==
          view::surrender(glide, kAt, 0.0f).forward);
    // Down under its riding height, the nose a little down, wings level.
    const auto end = view::surrender(kSettings.surrender_time, kAt, 0.0f);
    CHECK(end.sink == doctest::Approx(kSettings.surrender_sink));
    CHECK(end.pitch == doctest::Approx(kSettings.surrender_pitch));
    CHECK(end.level == doctest::Approx(1.0f));
    // Caught in a jump: down to the same height.
    CHECK(view::surrender(kSettings.surrender_time, kAt, 10.0f).sink ==
          doctest::Approx(kSettings.surrender_sink + 10.0f));
}
