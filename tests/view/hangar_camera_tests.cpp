#include <g2t/anim/ease.hpp>
#include <g2t/core/math/frustum.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/runner_camera.hpp>
#include <g2t/view/takeoff.hpp>
#include <g2t/view/title_camera.hpp>
#include <g2t/world/runway.hpp>

#include <doctest/doctest.h>

#include <array>
#include <optional>
#include <span>
#include <string_view>

using namespace g2t;

// The shop's hangar (C15 T5): out of the title camera's sight, the shop's
// camera framing the plane parked in it (the gallery's hangarSeen and
// hangarRig, tools/gallery/interface.js).

namespace {

constexpr f32                 kFogEnd = 1400.0f;
constexpr sim::FlightSettings kFlight{};
// The towers' cut, as the game's heights (World::heights()).
constexpr f32 kBase = -260.0f;

struct Screen {
    std::string_view name;
    f32              aspect;
    Rect             safe;
};
// The gallery's devices, and the odd ones it also tries.
constexpr std::array kScreens{
    Screen{"portrait", 393.0f / 852.0f, {.min = {0.0f, 0.07f}, .max = {1.0f, 0.96f}}},
    Screen{"landscape", 852.0f / 393.0f, {.min = {0.07f, 0.0f}, .max = {0.93f, 0.95f}}},
    Screen{"small", 320.0f / 568.0f, {.min = {0.0f, 0.035f}, .max = {1.0f, 1.0f}}},
    Screen{"small landscape", 568.0f / 320.0f, kUnitRect},
    Screen{"desktop", 1280.0f / 720.0f, kUnitRect},
    Screen{"square", 1.0f, kUnitRect},
    Screen{"tablet", 768.0f / 1024.0f, kUnitRect},
    Screen{"21:9", 21.0f / 9.0f, kUnitRect},
};

// The game's runway and hangar for a world starting at 0.
const world::Runway runway = world::runway_at(0.0, kBase);

// The hangar's whole box, its tower too (the model's bounds, turned a
// quarter), its middle `shift` metres away.
struct Block {
    Vec3d min;
    Vec3d max;
};
[[nodiscard]] Block hangar_box(Vec3d shift = {}) {
    const world::Hangar&         hangar = runway.hangar;
    const world::HangarSettings& set    = world::RunwaySettings{}.hangar;
    const Vec3d                  middle = hangar.position + shift;
    return {
        .min = {middle.x - set.half_across, middle.y, middle.z - set.half_along},
        .max = {middle.x + set.half_across, middle.y + 187.0, middle.z + set.half_along},
    };
}

// Whether any of the box may be in the camera's field (a plane leaving
// all its corners out hides it: a safe answer, the fog left out).
[[nodiscard]] bool in_sight(const view::CameraRig& rig, const Block& box) {
    const Frustum field =
        Frustum::from(rig.camera.view_projection(ClipDepth::ZeroToOne), ClipDepth::ZeroToOne);
    for (const Plane& plane : field.planes) {
        bool all_out = true;
        for (u32 corner = 0; corner < 8; ++corner) {
            const Vec3d point{
                (corner & 1u) != 0 ? box.max.x : box.min.x,
                (corner & 2u) != 0 ? box.max.y : box.min.y,
                (corner & 4u) != 0 ? box.max.z : box.min.z,
            };
            if (plane.signed_distance(relative_to(point, rig.eye)) >= 0.0f) {
                all_out = false;
                break;
            }
        }
        if (all_out) {
            return false;
        }
    }
    return true;
}

// The plane waiting on its runway (its centre over its wheels).
const Vec3d waiting_plane{sim::lane_x(1, kFlight.lanes), -92.0, runway.wait};

// Where the title camera ever looks from, on `screen`, the hangar moved by
// `shift`: all along its swing, then the departure's glide from ten points
// of it (the gallery's hangarSeen). The first sighting's time, or none.
[[nodiscard]] std::optional<Seconds> title_sighting(const Screen& screen, Vec3d shift = {}) {
    const Block                     box = hangar_box(shift);
    const view::TitleCameraSettings settings{};
    const view::CameraRig           still = view::runner_camera(
        waiting_plane.z, {static_cast<f32>(waiting_plane.x), static_cast<f32>(waiting_plane.y)},
        0.0f, screen.aspect, screen.safe, kFogEnd, kFlight.lanes);
    for (int i = 0; i < 200; ++i) {
        const Seconds time = 0.2 * i;
        if (in_sight(view::title_camera(waiting_plane, time, 0.0f, still, screen.safe), box)) {
            return time;
        }
    }
    // The departure (the take-off as the game plays it: view::TakeoffLook).
    const view::TakeoffLook look{};
    const f32               riding = kFlight.lanes.ground_height;
    const f32               drop   = riding - (-100.0f + 7.75f);
    const auto              run    = static_cast<f32>(-runway.wait);
    const Vec3d             start{sim::lane_x(1, kFlight.lanes), riding, 0.0};
    for (int k = 0; k < 10; ++k) {
        for (int i = 0; i <= 25; ++i) {
            const Seconds           time  = settings.glide * static_cast<f64>(i) / 25.0;
            const view::TakeoffPose pose  = view::takeoff_pose(time, look.length, run, drop, look);
            const Vec3d             plane = start - Vec3d{0.0, pose.below, pose.behind};
            const f32               below =
                view::takeoff_camera_below(time, look.length, run, drop, screen.aspect, look);
            const view::CameraRig race =
                view::runner_camera(plane.z, {static_cast<f32>(plane.x), riding - below}, 0.0f,
                                    screen.aspect, screen.safe, kFogEnd, kFlight.lanes, {}, true);
            const view::CameraRig rig = view::title_camera(
                plane, 4.0 * k, view::title_glide(time, settings), race, screen.safe);
            if (in_sight(rig, box)) {
                return 100.0 + time;
            }
        }
    }
    return std::nullopt;
}

// Where a world point lands on the screen, normalized (top left, y down).
[[nodiscard]] Vec2 on_screen(const view::CameraRig& rig, Vec3d point) {
    const Mat4 vp   = rig.camera.view_projection(ClipDepth::ZeroToOne);
    const Vec3 p    = relative_to(point, rig.eye);
    const Vec4 clip = vp * Vec4{p.x, p.y, p.z, 1.0f};
    REQUIRE(clip.w > 0.0f);
    return {((clip.x / clip.w) + 1.0f) * 0.5f, (1.0f - (clip.y / clip.w)) * 0.5f};
}

} // namespace

TEST_CASE("hangar: never in the title camera's sight, on any screen, swing and departure") {
    for (const Screen& screen : kScreens) {
        CAPTURE(screen.name);
        CHECK_FALSE(title_sighting(screen).has_value());
    }
    // With room to spare on the gallery's five devices: still hidden 40 m
    // nearer the runway's axis, or 170 m further behind (its report; a
    // screen as wide as 21:9 has less).
    for (const Screen& screen : std::span{kScreens}.first(5)) {
        CAPTURE(screen.name);
        CHECK_FALSE(title_sighting(screen, {-40.0, 0.0, 0.0}).has_value());
        CHECK_FALSE(title_sighting(screen, {0.0, 0.0, -170.0}).has_value());
    }
    // The check sees it where it would show: in front of the title camera.
    CHECK(title_sighting(kScreens[0], {-220.0, 0.0, 400.0}).has_value());
}

TEST_CASE("hangar: the shop's camera frames the parked plane, the hangar on the picture's right") {
    const world::Hangar&             hangar = runway.hangar;
    const view::HangarCameraSettings settings{};
    // Parked as the view parks it: tail first, `inside` metres in.
    const Vec3d plane{
        hangar.door + static_cast<f64>(settings.inside - (0.5f * settings.plane_length)),
        static_cast<f64>(hangar.floor) + 8.0,
        hangar.position.z,
    };
    const Vec3d nose  = plane - Vec3d{0.5 * settings.plane_length, 0.0, 0.0};
    const Vec3d depth = {hangar.position.x + 40.0, plane.y, plane.z};
    for (const Screen& screen : kScreens) {
        CAPTURE(screen.name);
        const bool upright = screen.aspect < 1.0f;
        // The shop's room: upright between the craft's name and the
        // livery's, the airliner's sphere (C33 T5); wide, C15's framing.
        const std::optional<view::HangarFrame> at =
            upright ? std::optional<view::HangarFrame>{view::HangarFrame{
                          .room   = {.min = {0.1f, 0.25f}, .max = {0.9f, 0.55f}},
                          .radius = 34.3f,
                      }}
                    : std::nullopt;
        const view::CameraRig base =
            view::runner_camera(plane.z, {static_cast<f32>(plane.x), static_cast<f32>(plane.y)},
                                0.0f, screen.aspect, screen.safe, kFogEnd, kFlight.lanes);
        for (const Seconds time : {0.0, 3.5, 7.0, 10.5}) {
            const view::CameraRig rig = view::orbit_camera(
                plane, view::hangar_orbit(time, screen.aspect, screen.safe, at, settings), base);
            // Outside the hangar, in front of the nose.
            CHECK(rig.eye.x < hangar.door);
            CHECK(relative_to(rig.eye, plane).x < 0.0f);
            const Vec2 centre = on_screen(rig, plane);
            const Vec2 front  = on_screen(rig, nose);
            const Vec2 inside = on_screen(rig, depth);
            CHECK(centre.x > 0.05f);
            CHECK(centre.x < 0.95f);
            CHECK(front.x > 0.0f);
            CHECK(front.x < 1.0f);
            CHECK(inside.x > centre.x); // the hangar on the right
            if (upright) {
                CHECK(centre.y == doctest::Approx(0.4f).epsilon(0.06));
            } else {
                CHECK(centre.x > 0.5f); // right of the shop's column
            }
        }
    }
    // It sways a little, ±4° over 14 s.
    const view::Orbit rest  = view::hangar_orbit(0.0, 2.0f, kUnitRect, std::nullopt, settings);
    const view::Orbit swung = view::hangar_orbit(3.5, 2.0f, kUnitRect, std::nullopt, settings);
    CHECK(swung.angle - rest.angle == doctest::Approx(radians(4.0f)));
    CHECK(view::hangar_orbit(14.0, 2.0f, kUnitRect, std::nullopt, settings).angle ==
          doctest::Approx(rest.angle));
}

TEST_CASE("hangar: the glide from the title's camera and back, smooth, over the gap, through "
          "nothing (C15)") {
    const world::Hangar&             hangar = runway.hangar;
    const world::RunwaySettings      set{};
    const view::HangarCameraSettings settings{};
    const view::TitleCameraSettings  title_settings{};
    const Vec3d                      parked{
        hangar.door + static_cast<f64>(settings.inside - (0.5f * settings.plane_length)),
        static_cast<f64>(hangar.floor) + 8.0,
        hangar.position.z,
    };
    const Vec3d title_aim = waiting_plane + title_settings.look;
    // What it must not go through: the runway's tower, the hangar's (its
    // walls and roof too), a decor tower (none in the clearings).
    const Block runway_tower{
        .min = {runway.position.x - (0.5 * set.width), -260.0, runway.start},
        .max = {runway.position.x + (0.5 * set.width), static_cast<f64>(runway.top), runway.end},
    };
    // The hangar: its tower up to the deck, its building from the door
    // back, up to the roof (y -73, the model's 187 m from its base).
    const Block whole = hangar_box();
    const Block hangar_tower{
        .min = whole.min,
        .max = {whole.max.x, static_cast<f64>(hangar.floor), whole.max.z},
    };
    const Block building{
        .min = {hangar.door, static_cast<f64>(hangar.floor), whole.min.z},
        .max = {hangar.position.x + 63.0, whole.max.y, whole.max.z},
    };
    const auto inside = [](const Block& box, Vec3d at, f64 margin) {
        return at.x > box.min.x - margin && at.x < box.max.x + margin &&
               at.y > box.min.y - margin && at.y < box.max.y + margin &&
               at.z > box.min.z - margin && at.z < box.max.z + margin;
    };
    for (const Screen& screen : kScreens) {
        CAPTURE(screen.name);
        const std::optional<view::HangarFrame> at =
            screen.aspect < 1.0f ? std::optional<view::HangarFrame>{view::HangarFrame{
                                       .room   = {.min = {0.1f, 0.25f}, .max = {0.9f, 0.55f}},
                                       .radius = 34.3f,
                                   }}
                                 : std::nullopt;
        const view::CameraRig base = view::runner_camera(
            waiting_plane.z, {static_cast<f32>(waiting_plane.x), static_cast<f32>(waiting_plane.y)},
            0.0f, screen.aspect, screen.safe, kFogEnd, kFlight.lanes);
        for (const Seconds clicked : {0.0, 11.0, 27.0}) {
            std::optional<Vec3d> last;
            std::optional<Vec3>  looked;
            for (int i = 0; i <= 120; ++i) {
                const f32             share = static_cast<f32>(i) / 120.0f;
                const Seconds         time  = clicked + (settings.glide * i / 120.0);
                const view::CameraRig title =
                    view::title_camera(waiting_plane, time, 0.0f, base, screen.safe);
                const view::Orbit orbit =
                    view::hangar_orbit(time, screen.aspect, screen.safe, at, settings);
                const view::CameraRig shop       = view::orbit_camera(parked, orbit, base);
                const Vec3d           hangar_aim = parked + orbit.look;
                const f32             eased      = anim::ease(settings.glide_ease, share);
                const view::CameraRig rig =
                    view::glide_camera(title, title_aim, shop, hangar_aim, eased, settings);
                if (i == 0) {
                    CHECK(rig.eye.x == title.eye.x);
                    CHECK(rig.camera.forward.z == doctest::Approx(title.camera.forward.z));
                }
                if (i == 120) {
                    CHECK(rig.eye.z == shop.eye.z);
                    CHECK(rig.camera.forward.x == doctest::Approx(shop.camera.forward.x));
                }
                // Through nothing: 3 m clear of the towers and the hangar,
                // in the clearings where no decor tower stands.
                CHECK_FALSE(inside(runway_tower, rig.eye, 3.0));
                CHECK_FALSE(inside(hangar_tower, rig.eye, 3.0));
                CHECK_FALSE(inside(building, rig.eye, 3.0));
                CHECK(
                    (runway.in_clearing(rig.eye, set) || hangar.in_clearing(rig.eye, set.hangar)));
                // Smooth: no jump from a frame to the next (120 steps of
                // 10 ms: under 6 m each).
                if (last && looked) {
                    CHECK(length(relative_to(rig.eye, *last)) < 6.0f);
                    CHECK(dot(rig.camera.forward, *looked) > std::cos(radians(4.0f)));
                }
                last   = rig.eye;
                looked = rig.camera.forward;
            }
        }
    }
}

TEST_CASE("hangar: the glide turns back from where it is, without a jump") {
    const view::HangarCameraSettings settings{};
    view::HangarGlide                glide;
    const f32                        frame = 1.0f / 60.0f;
    for (int i = 0; i < 30; ++i) {
        glide.update(true, frame, settings);
    }
    const f32 there = glide.progress();
    CHECK(there == doctest::Approx(30.0f * frame / static_cast<f32>(settings.glide)));
    glide.update(false, frame, settings); // « Retour » half-way
    CHECK(glide.progress() == doctest::Approx(there - (frame / static_cast<f32>(settings.glide))));
    for (int i = 0; i < 200; ++i) {
        glide.update(true, frame, settings);
    }
    CHECK(glide.progress() == 1.0f);
    CHECK(glide.share(settings) == 1.0f);
    glide.reset();
    CHECK(glide.share(settings) == 0.0f);
    // About 1.2 s, eased in and out.
    CHECK(settings.glide >= 1.0);
    CHECK(settings.glide <= 1.5);
}

TEST_CASE("hangar: each craft framed whole in the shop's room, its middle at the room's centre "
          "(C33 T5)") {
    const view::HangarCameraSettings settings{};
    const Rect                       room{.min = {0.05f, 0.2f}, .max = {0.95f, 0.6f}};
    const auto                       framed = [&](f32 aspect, f32 radius) {
        return view::hangar_orbit(
            0.0, aspect, kUnitRect,
            view::HangarFrame{.room = room, .radius = radius, .middle = {0.0f, 1.0f, 2.0f}},
            settings);
    };
    for (const f32 aspect : {0.46f, 0.56f, 1.78f, 2.17f}) {
        CAPTURE(aspect);
        for (const f32 radius : {20.0f, 28.0f, 34.3f}) {
            CAPTURE(radius);
            const view::Orbit orbit = framed(aspect, radius);
            // Within the hangar's clearing, its lens no wider than allowed.
            CHECK(orbit.distance >= settings.min_distance);
            CHECK(orbit.distance <= settings.max_distance);
            CHECK(orbit.fov_y <= radians(settings.max_fov_y) + 1e-4f);
            // The sphere's seen width and height within the room.
            const f32 seen = std::tan(0.5f * orbit.fov_y) * orbit.distance;
            CHECK(radius * settings.frame_width / (seen * aspect) <= room.size().x + 1e-3f);
            CHECK(radius * settings.frame_height / seen <= room.size().y + 1e-3f);
            CHECK(orbit.look.y == 1.0f);
            CHECK(orbit.lens_shift.y == doctest::Approx(1.0f - (2.0f * room.center().y)));
        }
        // A smaller craft is seen nearer, or through a narrower lens.
        const view::Orbit small = framed(aspect, 20.0f);
        const view::Orbit large = framed(aspect, 34.3f);
        CHECK(std::tan(0.5f * small.fov_y) * small.distance <
              std::tan(0.5f * large.fov_y) * large.distance);
    }
}
