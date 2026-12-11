#include <g2t/gfx/camera.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/jet_escort.hpp>
#include <g2t/view/runner_camera.hpp>

#include <doctest/doctest.h>

#include <cmath>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

using namespace g2t;
using view::EscortFrame;
using view::EscortStage;

namespace {

constexpr view::JetEscortSettings kSettings{};
constexpr f32                     kDt    = 1.0f / 60.0f;
constexpr f64                     kSpeed = 200.0;  // m/s along the run
constexpr f64                     kBack  = 75.0;   // the camera behind the plane
constexpr f32                     kFree  = 1.0e6f; // room to glide: nothing ahead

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
            const auto taken = view::surrender(t, static_cast<f32>(kSpeed), 0.0f, kFree);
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
    const auto    start = view::surrender(0.0f, kAt, 0.0f, kFree);
    CHECK(start.forward == 0.0f);
    CHECK(start.sink == 0.0f);
    // It leaves at its own speed...
    const f32 dt = 0.001f;
    CHECK(view::surrender(dt, kAt, 0.0f, kFree).forward / dt == doctest::Approx(kAt).epsilon(0.01));
    // ...and stops after the glide.
    const f32 glide = kSettings.surrender_glide;
    CHECK(view::surrender(glide, kAt, 0.0f, kFree).forward == doctest::Approx(0.5f * kAt * glide));
    CHECK(view::surrender(glide + 1.0f, kAt, 0.0f, kFree).forward ==
          view::surrender(glide, kAt, 0.0f, kFree).forward);
    // Down under its riding height, the nose a little down, wings level.
    const auto end = view::surrender(kSettings.surrender_time, kAt, 0.0f, kFree);
    CHECK(end.sink == doctest::Approx(kSettings.surrender_sink));
    CHECK(end.pitch == doctest::Approx(kSettings.surrender_pitch));
    CHECK(end.level == doctest::Approx(1.0f));
    // Caught in a jump: down to the same height.
    CHECK(view::surrender(kSettings.surrender_time, kAt, 10.0f, kFree).sink ==
          doctest::Approx(kSettings.surrender_sink + 10.0f));
}

namespace {

// Obstacles placed by hand (decision 16's tests).
class Boxes final : public sim::Obstacles {
public:
    sim::ShapeTable            shapes;
    std::vector<sim::Obstacle> all;

    void place(const Box& box, Vec3d at) {
        const auto shape =
            shapes
                .add(asset_id("test"), static_cast<u32>(all.size()), std::span<const Box>{&box, 1})
                .value_or(0);
        all.push_back({
            .id       = sim::ObstacleId{static_cast<u32>(all.size() + 1)},
            .shape    = shape,
            .position = at,
        });
    }

    [[nodiscard]] usize gather(f64 from, f64 to, Seconds /*time*/,
                               std::span<sim::Obstacle> out) const noexcept override {
        usize count = 0;
        for (const sim::Obstacle& obstacle : all) {
            if (obstacle.position.z > from - 100.0 && obstacle.position.z < to + 100.0 &&
                count < out.size()) {
                out[count++] = obstacle;
            }
        }
        return count;
    }

    [[nodiscard]] sim::Environment environment() const noexcept {
        return {.obstacles = this, .shapes = &shapes};
    }
};

// A box `width` wide, `depth` long, from `bottom` to `top` (relative to its base).
[[nodiscard]] Box block(f32 width, f32 depth, f32 bottom, f32 top) {
    return {
        .min = {-0.5f * width, bottom, -0.5f * depth},
        .max = {0.5f * width, top, 0.5f * depth},
    };
}

} // namespace

TEST_CASE("jet escort: what stands in a jet's way") {
    const Vec3d jet{24.0, 24.0, 1000.0}; // the left jet of a plane at x = 0, y = 18
    SUBCASE("nothing") {
        const Boxes boxes;
        const auto  way = view::way_of(boxes.environment(), 0.0, jet, 1.0f, 200.0f);
        CHECK_FALSE(way.top.has_value());
        CHECK(way.tuck == 0.0f);
    }
    SUBCASE("a crane's jib ahead, under its wing: climb over it") {
        Boxes boxes;
        boxes.place(block(80.0f, 4.0f, 0.0f, 4.0f), {30.0, 18.0, 1100.0}); // top at 22
        const auto way = view::way_of(boxes.environment(), 0.0, jet, 1.0f, 200.0f);
        REQUIRE(way.top.has_value());
        CHECK(way.top.value_or(0.0) == doctest::Approx(22.0));
        CHECK(way.tuck == 0.0f);
        // Too far ahead for now.
        CHECK_FALSE(view::way_of(boxes.environment(), 0.0, jet, 1.0f, 50.0f).top.has_value());
        // Already well under it.
        Boxes low;
        low.place(block(80.0f, 4.0f, 0.0f, 4.0f), {30.0, 5.0, 1100.0});
        CHECK_FALSE(view::way_of(low.environment(), 0.0, jet, 1.0f, 200.0f).top.has_value());
    }
    SUBCASE("a tall tower of the next lane: in towards the plane") {
        Boxes boxes;
        boxes.place(block(36.0f, 36.0f, -400.0f, 200.0f), {46.0, 0.0, 1050.0}); // x 28..64
        const auto way = view::way_of(boxes.environment(), 0.0, jet, 1.0f, 200.0f);
        CHECK_FALSE(way.top.has_value());
        const f32 across = kSettings.half_span + kSettings.climb_margin;
        CHECK(way.tuck == doctest::Approx(24.0f + across - 28.0f));
        // The right jet, mirrored.
        Boxes mirrored;
        mirrored.place(block(36.0f, 36.0f, -400.0f, 200.0f), {-46.0, 0.0, 1050.0});
        CHECK(
            view::way_of(mirrored.environment(), 0.0, {-24.0, 24.0, 1000.0}, -1.0f, 200.0f).tuck ==
            doctest::Approx(24.0f + across - 28.0f));
    }
    SUBCASE("a tall tower of the plane's own lane: out") {
        Boxes boxes;
        boxes.place(block(36.0f, 36.0f, -400.0f, 200.0f), {0.0, 0.0, 1050.0}); // x -18..18
        const auto way    = view::way_of(boxes.environment(), 0.0, jet, 1.0f, 200.0f);
        const f32  across = kSettings.half_span + kSettings.climb_margin;
        CHECK(way.tuck == doctest::Approx(-(18.0f - 24.0f + across)));
    }
}

TEST_CASE("jet escort: climbs over, tucks in, then back to its place") {
    view::JetEscort escort;
    f64             time = 0.0;
    play(escort, time, EscortStage::Arriving, 1.2, 1.2);
    play(escort, time, EscortStage::Present, 1.0);
    const Vec3 before = offset(escort, 0, time);
    const auto with   = [&](view::JetWay way, f64 seconds) {
        escort.avoid({way, view::JetWay{}});
        play(escort, time, EscortStage::Present, seconds);
    };
    with({.top = 18.0 + 20.0, .tuck = 6.0f}, 3.0);
    const Vec3 avoiding = offset(escort, 0, time);
    CHECK(avoiding.y - kSettings.belly ==
          doctest::Approx(20.0f + kSettings.climb_clearance).epsilon(0.1));
    CHECK(avoiding.x == doctest::Approx(before.x - 6.0f).epsilon(0.15));
    // Never nearer the plane than tuck_side.
    with({.top = std::nullopt, .tuck = 40.0f}, 3.0);
    CHECK(offset(escort, 0, time).x == doctest::Approx(kSettings.tuck_side).epsilon(0.15));
    with({}, 4.0);
    const Vec3 after = offset(escort, 0, time);
    CHECK(after.x == doctest::Approx(kSettings.side).epsilon(0.15));
    CHECK(after.y == doctest::Approx(kSettings.above).epsilon(0.5));
}

TEST_CASE("jet escort: the plane's glide stops short of what stands ahead") {
    constexpr Box kPlaneBox{.min = {-20.0f, -5.0f, -24.0f}, .max = {20.0f, 5.0f, 24.0f}};
    const Vec3d   plane{0.0, 18.0, 1000.0};
    Boxes         boxes;
    CHECK(view::room_ahead(boxes.environment(), 0.0, plane, kPlaneBox, 7.0f, 120.0f) == 120.0f);
    boxes.place(block(22.0f, 18.0f, 0.0f, 30.0f), {0.0, 0.0, 1100.0}); // front at 1091
    CHECK(view::room_ahead(boxes.environment(), 0.0, plane, kPlaneBox, 7.0f, 120.0f) ==
          doctest::Approx(1091.0 - 1024.0));
    // Beside its way, or above it: no matter.
    Boxes beside;
    beside.place(block(22.0f, 18.0f, 0.0f, 30.0f), {40.0, 0.0, 1100.0});
    beside.place(block(80.0f, 4.0f, 0.0f, 4.0f), {0.0, 30.0, 1060.0});
    CHECK(view::room_ahead(beside.environment(), 0.0, plane, kPlaneBox, 7.0f, 120.0f) == 120.0f);
    // Short of room, the plane brakes harder and stops before it.
    const auto taken = view::surrender(10.0f, 250.0f, 0.0f, 40.0f);
    CHECK(taken.forward == doctest::Approx(40.0f));
}
