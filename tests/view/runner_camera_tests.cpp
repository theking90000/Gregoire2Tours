#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/view/runner_camera.hpp>
#include <g2t/view/scene_view.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

using namespace g2t;

namespace {

// Where a world point lands on the screen, normalized like the safe area
// (origin top-left, y down).
Vec2 on_screen(const view::CameraRig& rig, Vec3d point) {
    const Mat4 vp   = rig.camera.view_projection(ClipDepth::ZeroToOne);
    const Vec3 p    = relative_to(point, rig.eye);
    const Vec4 clip = vp * Vec4{p.x, p.y, p.z, 1.0f};
    return {((clip.x / clip.w) + 1.0f) * 0.5f, (1.0f - (clip.y / clip.w)) * 0.5f};
}

// The same, in the safe area: (0, 0) at its top left, (1, 1) at its bottom right.
Vec2 in_safe(const Rect& safe, Vec2 point) {
    return {
        inverse_lerp(safe.min.x, safe.max.x, point.x),
        inverse_lerp(safe.min.y, safe.max.y, point.y),
    };
}

constexpr Rect kPhoneSafe{.min = {0.0f, 0.06f}, .max = {1.0f, 0.96f}}; // notch and home bar
constexpr f32  kFogEnd = 1400.0f;
constexpr sim::FlightSettings kFlight{};

struct Screen {
    f32  aspect;
    Rect safe;
};

constexpr Screen kLandscape{16.0f / 9.0f, kUnitRect};
constexpr Screen kPortrait{0.46f, kPhoneSafe}; // an iPhone held upright
constexpr Screen kScreens[] = {
    kLandscape,
    kPortrait,
    {2.16f, {.min = {0.05f, 0.0f}, .max = {0.95f, 1.0f}}},
};

// The floors the plane rides on: the floor, a roof.
constexpr i32 kGroundFloor = 0;
constexpr i32 kUpperFloor  = 1;

// The plane resting in `lane` on `floor`.
Vec3d plane_at(i32 lane, i32 floor, f64 distance, const sim::Lanes& lanes = kFlight.lanes) {
    const f32 height =
        floor == kUpperFloor ? kFlight.lanes.upper_height : kFlight.lanes.ground_height;
    return {sim::lane_x(lane, lanes), height, distance};
}

// The camera of a plane resting in `lane` on `floor`.
view::CameraRig settled(i32 lane, i32 floor, f64 distance, const Screen& screen,
                        const sim::Lanes& lanes = kFlight.lanes, f32 speed_factor = 0.0f) {
    const Vec3d plane  = plane_at(lane, floor, distance, lanes);
    const Vec2  anchor = view::runner_anchor({static_cast<f32>(plane.x), static_cast<f32>(plane.y)},
                                             static_cast<f32>(plane.y), screen.aspect);
    return view::runner_camera(distance, anchor, speed_factor, screen.aspect, screen.safe, kFogEnd,
                               lanes);
}

} // namespace

namespace {

// The plane resting in `lane` on `floor` is in the safe area, wings
// included; ahead, on the ground and at the plane's height, a wide screen
// shows the three lanes and a little of the streets, an upright one the
// plane's lane and its neighbours (the opposite one may be cut, decision 21).
void check_framing(const Screen& screen, const sim::Lanes& lanes, i32 lane, i32 floor) {
    const f32   wing  = view::RunnerCameraSettings{}.plane_half_width;
    const Vec3d plane = plane_at(lane, floor, 50'000.0, lanes);
    const auto  rig   = settled(lane, floor, plane.z, screen, lanes);
    CHECK(rig.eye.z < plane.z);
    CHECK(screen.safe.contains(on_screen(rig, plane)));
    CHECK(screen.safe.contains(on_screen(rig, plane + Vec3{wing, 0.0f, 0.0f})));
    CHECK(screen.safe.contains(on_screen(rig, plane + Vec3{-wing, 0.0f, 0.0f})));

    const bool upright = screen.aspect < 1.0f;
    const f64  ahead   = plane.z + 500.0;
    for (const i32 other : {0, 1, 2}) {
        if (upright && std::abs(other - lane) > 1) {
            continue;
        }
        const f64 x    = sim::lane_x(other, lanes);
        const f64 edge = upright ? x : x + std::copysign((0.5 * lanes.lane_spacing) + 16.0, x);
        for (const f64 y : {0.0, plane.y}) {
            CHECK(screen.safe.contains(on_screen(rig, {edge, y, ahead})));
        }
    }
}

} // namespace

TEST_CASE("runner camera: the plane in view, the lanes beside it visible ahead") {
    for (const f32 spacing : {46.0f, 56.0f, 40.0f}) {
        for (const Screen& screen : kScreens) {
            CAPTURE(spacing);
            CAPTURE(screen.aspect);
            for (const i32 lane : {0, 1, 2}) {
                for (const i32 floor : {kGroundFloor, kUpperFloor}) {
                    check_framing(screen, {.lane_spacing = spacing}, lane, floor);
                }
            }
        }
    }
}

TEST_CASE("runner camera: on a wide screen, low and close behind the plane, looking ahead") {
    const auto  rig      = settled(1, kGroundFloor, 0.0, kLandscape);
    const Vec3  offset   = relative_to(rig.eye, plane_at(1, kGroundFloor, 0.0));
    const auto& settings = view::RunnerCameraSettings{};
    CHECK(offset.z == doctest::Approx(-settings.back));
    CHECK(offset.y ==
          doctest::Approx(settings.back * std::tan(radians(settings.landscape_elevation))));
    CHECK(offset.x == doctest::Approx(0.0f));
    CHECK(rig.camera.forward.z > 0.99f); // straight ahead, slightly down
    CHECK(rig.camera.forward.y < 0.0f);
}

TEST_CASE("runner camera: upright, steeper, close and centred on the plane") {
    for (const i32 lane : {0, 1, 2}) {
        CAPTURE(lane);
        const Vec3d plane     = plane_at(lane, kGroundFloor, 0.0);
        const auto  landscape = settled(lane, kGroundFloor, 0.0, kLandscape);
        const auto  portrait  = settled(lane, kGroundFloor, 0.0, kPortrait);
        const Vec3  wide      = relative_to(landscape.eye, plane);
        const Vec3  upright   = relative_to(portrait.eye, plane);
        // Looking down more steeply (decision 31).
        CHECK(-upright.y / upright.z > 1.5f * (-wide.y / wide.z));
        CHECK(upright.z > -100.0f); // close (C05 T2: 126 m behind)
        CHECK(portrait.camera.fov_y > landscape.camera.fov_y);

        // Centred, low and big: the wings span most of the width.
        const Vec2 centre = in_safe(kPortrait.safe, on_screen(portrait, plane));
        CHECK(centre.x == doctest::Approx(0.5f));
        CHECK(centre.y ==
              doctest::Approx(view::RunnerCameraSettings{}.plane_screen_y).epsilon(0.01));
        const f32  wing  = 23.0f; // the airliner's half wingspan
        const Vec2 left  = in_safe(kPortrait.safe, on_screen(portrait, plane + Vec3{wing, 0, 0}));
        const Vec2 right = in_safe(kPortrait.safe, on_screen(portrait, plane + Vec3{-wing, 0, 0}));
        CHECK(right.x - left.x > 0.7f);
    }
}

TEST_CASE("runner camera: the plane sits low in the safe area, in the middle") {
    const view::RunnerCameraSettings settings;
    for (const Screen& screen : kScreens) {
        CAPTURE(screen.aspect);
        const Vec3d plane = plane_at(1, kGroundFloor, 1000.0);
        const Vec2  point = in_safe(screen.safe, on_screen(settled(1, 0, plane.z, screen), plane));
        CHECK(point.x == doctest::Approx(0.5f));
        CHECK(point.y == doctest::Approx(settings.plane_screen_y).epsilon(0.01));
    }

    const Rect right_half{.min = {0.5f, 0.0f}, .max = {1.0f, 1.0f}};
    const auto shifted = settled(1, 0, 0.0, {16.0f / 9.0f, right_half});
    const Vec3 ahead   = shifted.camera.forward * 100.0f;
    CHECK(on_screen(shifted, shifted.eye + ahead).x == doctest::Approx(0.75f));
}

TEST_CASE("runner camera: the field of view widens with the speed, the camera stays put") {
    const view::RunnerCameraSettings settings;
    const auto                       slow = settled(1, 0, 0.0, kLandscape, kFlight.lanes, 0.0f);
    const auto                       fast = settled(1, 0, 0.0, kLandscape, kFlight.lanes, 1.0f);
    CHECK(degrees(fast.camera.fov_y - slow.camera.fov_y) == doctest::Approx(settings.speed_fov));
    CHECK(fast.eye == slow.eye);
    // Beyond 1, the afterburner's boost (C25), up to 2: a little more.
    const auto boosted = settled(1, 0, 0.0, kLandscape, kFlight.lanes, 2.0f);
    CHECK(degrees(boosted.camera.fov_y - fast.camera.fov_y) == doctest::Approx(settings.boost_fov));
    CHECK(boosted.eye == fast.eye);
    const auto faster = settled(1, 0, 0.0, kLandscape, kFlight.lanes, 3.0f); // clamped
    CHECK(faster.camera.fov_y == doctest::Approx(boosted.camera.fov_y));
}

TEST_CASE("runner camera: follows the floor, part of a jump, part of a sideways move") {
    const f32  ground = kFlight.lanes.ground_height;
    const f32  upper  = kFlight.lanes.upper_height;
    const Vec2 rest   = view::runner_anchor({0.0f, ground}, ground, kLandscape.aspect);
    const Vec2 jump = view::runner_anchor({0.0f, ground + kFlight.lanes.jump_height}, ground, 1.7f);
    const Vec2 roof = view::runner_anchor({0.0f, upper}, upper, kLandscape.aspect);
    const Vec2 side = view::runner_anchor({46.0f, ground}, ground, kLandscape.aspect);
    const Vec2 upright = view::runner_anchor({46.0f, ground}, ground, kPortrait.aspect);
    CHECK(rest == Vec2{0.0f, ground});
    CHECK(jump.y > ground);
    CHECK(jump.y < ground + kFlight.lanes.jump_height);
    CHECK(roof.y == upper);
    CHECK(side.x > 0.0f);
    CHECK(side.x < 46.0f);
    CHECK(upright.x == 46.0f);
}

TEST_CASE("runner camera: follows with a lag, frozen during a pause") {
    view::RunnerCamera camera;
    const Screen       screen = kLandscape;
    const auto         update = [&](Vec3d plane, f32 dt) {
        return camera.update(plane, kFlight.lanes.ground_height, 0.0f, dt, screen.aspect,
                             screen.safe, kFogEnd, kFlight.lanes);
    };
    const Vec3d start = plane_at(1, kGroundFloor, 0.0);
    const auto  first = update(start, 0.0f);
    CHECK(first.eye == settled(1, 0, 0.0, screen).eye); // no swoop in at the start

    const Vec3d moved = plane_at(0, kGroundFloor, 0.0);
    const Vec2  target =
        view::runner_anchor({static_cast<f32>(moved.x), kFlight.lanes.ground_height},
                            kFlight.lanes.ground_height, screen.aspect);
    const auto soon = update(moved, 0.05f);
    CHECK(soon.eye.x > first.eye.x);
    CHECK(soon.eye.x < first.eye.x + (0.5 * target.x)); // still lagging

    const auto paused = update(moved, 0.0f);
    CHECK(paused.eye == soon.eye);

    for (int i = 0; i < 300; ++i) {
        (void)update(moved, 1.0f / 60.0f);
    }
    const auto caught_up = update(moved, 1.0f / 60.0f);
    CHECK(caught_up.eye.x == doctest::Approx(target.x).epsilon(1e-3));
}

TEST_CASE("runner camera: a counted bump shakes a little, once (C18)") {
    using view::BumpCounts;
    // Nothing before the first frame, nor without a new bump.
    CHECK_FALSE(view::counted_only(std::nullopt, {.counted = 1}));
    CHECK_FALSE(view::counted_only(BumpCounts{.counted = 1}, {.counted = 1}));
    // A debug bump, a forgiven front contact: counted only.
    CHECK(view::counted_only(BumpCounts{}, {.counted = 1}));
    // Against the wall or a side, it has shaken already.
    CHECK_FALSE(view::counted_only(BumpCounts{}, {.edge = 1, .counted = 1}));
    CHECK_FALSE(view::counted_only(BumpCounts{}, {.side = 1, .counted = 1}));

    // A clear shake, softer than the wall's.
    const Screen       screen = kLandscape;
    view::RunnerCamera calm;
    view::RunnerCamera bumped;
    view::RunnerCamera walled;
    const auto         update = [&](view::RunnerCamera& camera, f32 dt) {
        return camera.update(plane_at(1, kGroundFloor, 0.0), kFlight.lanes.ground_height, 0.0f, dt,
                             screen.aspect, screen.safe, kFogEnd, kFlight.lanes);
    };
    for (view::RunnerCamera* camera : {&calm, &bumped, &walled}) {
        (void)update(*camera, 0.0f);
    }
    bumped.shake(1.0f, bumped.settings().bump_shake);
    walled.shake(1.0f);
    const view::CameraRig still = update(calm, 0.04f);
    const f64             soft  = std::fabs(update(bumped, 0.04f).eye.x - still.eye.x);
    const f64             hard  = std::fabs(update(walled, 0.04f).eye.x - still.eye.x);
    CHECK(soft > 0.3);
    CHECK(soft < hard);
}

TEST_CASE("runner camera: the view trembles, a bump < the wall < a crash, and calms down (C18)") {
    const view::RunnerCameraSettings settings;
    CHECK(view::tremor_angles(0.0f, 0.3f, settings) == Vec3{});
    // Bounded by the angles, at full trauma.
    f32 widest = 0.0f;
    for (int i = 0; i < 400; ++i) {
        const Vec3 a = view::tremor_angles(1.0f, 0.005f * static_cast<f32>(i), settings);
        CHECK(std::fabs(a.x) <= radians(settings.tremor_angle) + 1e-5f);
        CHECK(std::fabs(a.z) <= radians(settings.tremor_roll) + 1e-5f);
        widest = std::fmax(widest, std::fabs(a.x));
    }
    CHECK(widest > radians(0.8f * settings.tremor_angle));

    // The camera's peak turn after a shake of each kind.
    const auto peak_turn = [&](const auto& kick) {
        view::RunnerCamera camera;
        const auto         update = [&](f32 dt) {
            return camera.update(plane_at(1, kGroundFloor, 0.0), kFlight.lanes.ground_height, 0.0f,
                                 dt, kLandscape.aspect, kLandscape.safe, kFogEnd, kFlight.lanes);
        };
        const Vec3 rest = update(0.0f).camera.forward;
        kick(camera);
        f32 turn = 0.0f;
        for (int i = 0; i < 30; ++i) { // half a second
            turn = std::fmax(turn, std::acos(clamp(dot(update(1.0f / 60.0f).camera.forward, rest),
                                                   -1.0f, 1.0f)));
        }
        for (int i = 0; i < 60; ++i) {
            (void)update(1.0f / 60.0f);
        }
        CHECK(camera.trauma() == 0.0f); // calm again within 1.5 s
        return turn;
    };
    const f32 bump  = peak_turn([&](view::RunnerCamera& c) { c.shake(1.0f, settings.bump_shake); });
    const f32 wall  = peak_turn([](view::RunnerCamera& c) { c.shake(1.0f); });
    const f32 crash = peak_turn([](view::RunnerCamera& c) { c.crash(1.0f, 3.0f, 30.0f); });
    CHECK(bump > radians(1.0f)); // visible
    CHECK(bump < wall);
    CHECK(wall < crash);
}

TEST_CASE("runner camera: a crash shakes it hard and pulls it back, the plane still framed (C18)") {
    for (const Screen& screen : {kLandscape, kPortrait}) {
        view::RunnerCamera calm;
        view::RunnerCamera crashed;
        const auto         update = [&](view::RunnerCamera& camera, f32 dt) {
            return camera.update(plane_at(1, kGroundFloor, 0.0), kFlight.lanes.ground_height, 0.0f,
                                 dt, screen.aspect, screen.safe, kFogEnd, kFlight.lanes);
        };
        (void)update(calm, 0.0f);
        (void)update(crashed, 0.0f);
        crashed.crash(1.0f, 3.0f, 30.0f);
        const view::CameraRig still  = update(calm, 0.05f);
        const view::CameraRig shaken = update(crashed, 0.05f);
        CHECK(std::fabs(shaken.eye.x - still.eye.x) > 0.5); // a hard kick
        for (int i = 0; i < 180; ++i) {
            (void)update(calm, 1.0f / 60.0f);
            (void)update(crashed, 1.0f / 60.0f);
        }
        const view::CameraRig settled_calm = update(calm, 1.0f / 60.0f);
        const view::CameraRig pulled       = update(crashed, 1.0f / 60.0f);
        // Settled 30 m further back along its view, looking the same way.
        CHECK(distance(to_vec3(pulled.eye - settled_calm.eye), Vec3{}) ==
              doctest::Approx(30.0f).epsilon(0.02));
        CHECK(pulled.eye.z < settled_calm.eye.z);
        CHECK(pulled.camera.forward == settled_calm.camera.forward);
        // Where the plane was, smaller, a little nearer the middle: still
        // in view, low on the screen.
        const Vec2 before = on_screen(settled_calm, plane_at(1, kGroundFloor, 0.0));
        const Vec2 after  = on_screen(pulled, plane_at(1, kGroundFloor, 0.0));
        CHECK(after.x == doctest::Approx(before.x).epsilon(0.05));
        CHECK(after.y < before.y);
        CHECK(after.y > 0.55f);
    }
}

TEST_CASE("runner camera: pinned at a height during the take-off, then its spring (C13 T3)") {
    view::RunnerCamera camera;
    const Screen       screen = kPortrait;
    const f32          ride   = kFlight.lanes.ground_height;
    const auto         update = [&](f64 z, f32 dt, std::optional<f32> height) {
        return camera.update({0.0, ride, z}, ride, 0.0f, dt, screen.aspect, screen.safe, kFogEnd,
                             kFlight.lanes, height);
    };
    const auto at = [&](f64 z, f32 y) {
        return view::runner_camera(z, {0.0f, y}, 0.0f, screen.aspect, screen.safe, kFogEnd,
                                   kFlight.lanes);
    };
    // Exactly where it is pinned, the plane's height aside.
    CHECK(update(0.0, 0.0f, -60.0f).eye == at(0.0, -60.0f).eye);
    constexpr f32 kDt = 1.0f / 60.0f;
    CHECK(update(2.5, kDt, -50.0f).eye == at(2.5, -50.0f).eye);
    // Free again: the spring goes on upwards at about the pinned speed
    // (600 m/s here), then settles on the plane.
    const view::CameraRig free = update(5.0, kDt, std::nullopt);
    CHECK(free.eye.y > at(5.0, -50.0f).eye.y + 5.0);
    for (int i = 0; i < 600; ++i) {
        (void)update(5.0, kDt, std::nullopt);
    }
    CHECK(update(5.0, kDt, std::nullopt).eye.y == doctest::Approx(at(5.0, ride).eye.y));
}

TEST_CASE("runner camera: the sky takes about a quarter of an upright phone's screen") {
    // The horizon: where a point far ahead at the camera's height lands.
    const auto horizon = [](const Screen& screen) {
        const auto rig = settled(1, kGroundFloor, 0.0, screen);
        return on_screen(rig, rig.eye + Vec3{0.0f, 0.0f, 20'000.0f}).y;
    };
    const f32 upright = horizon(kPortrait);
    CHECK(upright > 0.2f);
    CHECK(upright < 0.3f);
    // A wide screen keeps its view (C05 T2: the horizon a little above the middle).
    const f32 wide = horizon(kLandscape);
    CHECK(wide > 0.4f);
    CHECK(wide < 0.5f);
}

TEST_CASE("runner camera: a steady tilt keeps the horizon and the plane where they are as the "
          "field of view widens (C13 T4)") {
    for (const Screen& screen : kScreens) {
        const Vec3d plane  = plane_at(1, kGroundFloor, 1000.0);
        const Vec2  anchor = {static_cast<f32>(plane.x), static_cast<f32>(plane.y)};
        const auto  rest   = view::runner_camera(plane.z, anchor, 0.0f, screen.aspect, screen.safe,
                                                 kFogEnd, kFlight.lanes, {}, true);
        const auto  wide   = view::runner_camera(plane.z, anchor, 1.0f, screen.aspect, screen.safe,
                                                 kFogEnd, kFlight.lanes, {}, true);
        CHECK(wide.camera.fov_y > rest.camera.fov_y);
        CHECK(wide.camera.forward.y == doctest::Approx(rest.camera.forward.y));
        CHECK(wide.eye.y > rest.eye.y);
        CHECK(on_screen(wide, plane).y == doctest::Approx(on_screen(rest, plane).y).epsilon(1e-3));
        // Without it, the camera tilts down as the field of view widens.
        const auto tilted = view::runner_camera(plane.z, anchor, 1.0f, screen.aspect, screen.safe,
                                                kFogEnd, kFlight.lanes);
        CHECK(tilted.camera.forward.y > wide.camera.forward.y);
    }
}

TEST_CASE(
    "runner camera: passed overhead obstacles leave the main pass at the oriented exit face") {
    constexpr AssetId    kBeam = asset_id("test.span");
    constexpr std::array kBoxes{Box{.min = {-60, 14, -3}, .max = {60, 44, 7}}};
    sim::ShapeTable      shapes;
    REQUIRE(shapes.add(kBeam, 0, kBoxes).has_value());
    world::Piece piece{.kind     = world::PieceKind::Skybridge,
                       .model    = kBeam,
                       .position = {0.0, 0.0, 1'000'000.25},
                       .obstacle = {1}};
    for (const auto turn : {sim::QuarterTurn::None, sim::QuarterTurn::Half}) {
        piece.turn     = turn;
        const f64 back = piece.position.z + (turn == sim::QuarterTurn::None ? 7.0 : 3.0);
        for (const auto kind : {world::PieceKind::Skybridge, world::PieceKind::HighScaffold,
                                world::PieceKind::Helicopter, world::PieceKind::Crane}) {
            piece.kind = kind;
            CHECK(view::piece_pass(piece, shapes, back - 80.0, {}) == view::ModelPass::Normal);
            CHECK(view::piece_pass(piece, shapes, back, {}) == view::ModelPass::Normal);
            CHECK(view::piece_pass(piece, shapes, back + 0.001, {}) == view::ModelPass::ShadowOnly);
            sim::Contacts contacts;
            contacts.add({.obstacle = piece.obstacle});
            CHECK(view::piece_pass(piece, shapes, back + 0.001, contacts) ==
                  view::ModelPass::Normal);
        }
        for (const auto kind :
             {world::PieceKind::LowScaffold, world::PieceKind::LoadedHelicopter}) {
            piece.kind = kind;
            CHECK(view::piece_pass(piece, shapes, back + 10.0, {}) == view::ModelPass::Normal);
        }
    }
}

TEST_CASE("runner camera: a drifting balloon clears the view before the camera reaches it") {
    const auto           library = testing::test_library({{"balloon", "+1.5  .. .] .."}});
    const auto&          shapes  = testing::game_shapes().table;
    world::WorldSettings settings;
    settings.biomes.front().scene.pieces.helicopter = asset_id("farm.drift");
    world::World                                 route(library, shapes, kFlight, settings);
    constexpr std::array<world::SegmentIndex, 1> kScript{0};
    route.reset_script(kScript, 0.0);
    usize balloons = 0;
    route.for_each_piece(0.0, settings.ahead, [&](const world::Piece& piece) {
        if (piece.model != asset_id("farm.drift")) {
            return;
        }
        ++balloons;
        const auto& motion = piece.approach;
        const auto  moving = motion.front - motion.speed * motion.duration;
        CHECK(motion.shift(moving) != 0.0f);
        CHECK(view::piece_pass(piece, shapes, moving, {}) == view::ModelPass::Normal);
        const f64 passed = piece.position.z + 20.0;
        CHECK(motion.shift(passed) == 0.0f);
        for (const auto& screen : kScreens) {
            CHECK(settled(1, kGroundFloor, passed, screen).eye.z < piece.position.z);
        }
        CHECK(view::piece_pass(piece, shapes, passed, {}) == view::ModelPass::ShadowOnly);
    });
    CHECK(balloons == 1);
}

TEST_CASE("runner camera: the harbor gantry still collides while the chase camera clears it") {
    const auto          library = testing::game_library();
    const auto&         shapes  = testing::game_shapes();
    sim::FlightSettings flight;
    const auto          settings = testing::harbor_start(library, flight);
    world::World        route(library, shapes.table, flight, settings);
    route.reset(41, 0.0);
    const auto* block = route.block_at(1130.0);
    REQUIRE(block != nullptr);
    const auto span = std::ranges::find_if(block->placed(), [](const world::Piece& piece) {
        return piece.kind == world::PieceKind::Skybridge && piece.variant == 2;
    });
    REQUIRE(span != block->placed().end());
    CHECK(span->model == asset_id("port.gantry"));
    CHECK(view::piece_pass(*span, shapes.table, 1100, {}) == view::ModelPass::Normal);
    for (const auto& screen : kScreens) {
        for (f64 z = 1130.0; z <= 1185.0; z += 5) {
            const auto rig = settled(1, kGroundFloor, z, screen);
            CHECK(rig.eye.z < span->position.z);
            CHECK(view::piece_pass(*span, shapes.table, z, {}) == view::ModelPass::ShadowOnly);
        }
    }
    std::array<sim::Obstacle, sim::kMaxNearObstacles> obstacles{};
    REQUIRE(route.gather(span->position.z, span->position.z, 0, obstacles) == 1);
    CHECK(obstacles.front().id == span->obstacle);
    // Fly straight without ducking: the original front collision must hold.
    sim::Simulation simulation(41, flight, 0.0, route.environment(),
                               {.plane_box = shapes.plane_box});
    for (int tick = 0; tick < 480 && !simulation.current().flight.held; ++tick) {
        route.advance(simulation.current().flight.distance);
        simulation.step(kStep);
    }
    REQUIRE(simulation.current().flight.held);
    REQUIRE(!simulation.current().contacts.empty());
    CHECK(simulation.current().contacts.view().front().obstacle == span->obstacle);
    CHECK(view::piece_pass(*span, shapes.table, simulation.current().flight.distance,
                           simulation.current().contacts) == view::ModelPass::Normal);
}
