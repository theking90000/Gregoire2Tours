#include <g2t/view/scene_view.hpp>

#include <cmath>
#include <functional>

namespace g2t::view {

namespace {

// Local metres in a stationary part of the landscape. These are ordinary
// lit instances of the existing flat-shaded meshes, not a HUD or a burst.
struct Stage {
    std::reference_wrapper<gfx::DrawList>      list;
    std::reference_wrapper<const ModelCache>   models;
    std::reference_wrapper<const CrossingPath> path;
    Vec3d                                      eye;
    f32                                        t = 0;
    ModelRef                                   white;
    ModelRef                                   dark;
    ModelRef                                   stone;
    ModelRef                                   red;
    ModelRef                                   gold;
    ModelRef                                   black;
    ModelRef                                   ivory;

    struct Set {
        std::reference_wrapper<const Stage> stage;
        CourseFrame                         frame;
        Vec3d                               origin;
        Quat                                rotation{};

        [[nodiscard]] Set child(Vec3 offset, Quat turn = {}) const {
            return {stage, frame, origin + to_vec3d(rotation * offset), rotation * turn};
        }
        void put(ModelRef part, Vec3 offset, f32 size, f32 stretch = 1, Quat turn = {}) const {
            if (part.mesh == gfx::kNoMesh || size < .1f) {
                return;
            }
            const auto pos = frame.place(origin + to_vec3d(rotation * offset));
            stage.get().list.get().add(part.mesh, part.bounds,
                                       {.position = relative_to(pos, stage.get().eye),
                                        .rotation = frame.turn() * rotation * turn,
                                        .scale    = size,
                                        .stretch  = stretch});
        }
        void span(ModelRef part, Vec3 a, Vec3 b, f32 width) const {
            const Vec3 v     = b - a;
            const f32  along = length(v);
            if (along > 1) {
                put(part, (a + b) * .5f, width, 1.18f * along / width,
                    rotation_between({0, 0, 1}, v / along));
            }
        }
    };
    [[nodiscard]] Set at(f64 fraction) const {
        const auto& b = *path.get().passage();
        const f64   z = b.start + (b.end - b.start) * fraction;
        return {*this, path.get().at(z), {0, 0, z}};
    }

    [[nodiscard]] f32 direction() const { return static_cast<f32>(path.get().side()); }

    // Where the skyline thins out the lower roofs sink into mist.
    // Keep the taller groups outside the turn and leave a window on
    // the opposite bank, above the flight deck as well as below it.
    void skyline(bool leaving, bool port, bool coast) const {
        for (int i = 0; i < 4; ++i) {
            const f32  n    = static_cast<f32>(i);
            const auto city = at(leaving ? .18 + .094 * n : .79 - .094 * n);
            for (const f32 hand : {-1.f, 1.f}) {
                // Out on the bay, stop the buildings at the waterfront.
                // Each group stands on a pier or a rocky headland.
                if ((port || coast) && i > 0) {
                    continue;
                }
                const f32  x        = hand * (292 + 38 * std::sin(n * 4 + hand));
                const auto district = city.child({x, 0, 0});
                if (port) {
                    district.put(models.get().find(asset_id("port.quay")), {0, -12, 0}, .68f,
                                 1.98f);
                } else if (coast) {
                    district.put(models.get().find(asset_id("coast.cliff")), {0, -61, 0}, 1.f);
                }
                if (i % 2 == 0) {
                    district.put(
                        models.get().find(world::models::kSkyline, static_cast<u32>(i / 2)),
                        {hand * 34, -232 - 17 * n, 0}, 1.f - .09f * n);
                }
                for (int j = 0; j < 3; ++j) {
                    const f32 m = static_cast<f32>(j);
                    district.put(
                        models.get().find(world::models::kDecor, static_cast<u32>((i + j) % 6)),
                        {hand * (m * 60 - 57), -173 - 21 * n + 21 * std::cos(m + n), 45 + 8 * m},
                        1.f);
                }
            }
        }
    }

    // A regatta passes between the two banks. The hull, rig and coloured
    // battens heel together; the wake stays on the water.
    void regatta(bool harbour) const {
        for (int i = 0; i < 3; ++i) {
            const f32  n    = static_cast<f32>(i);
            const f32  s    = i % 2 == 0 ? -direction() : direction();
            const f32  u    = smoothstep(-.42f, .74f, t);
            const f32  sail = i % 2 == 0 ? .67f : .53f;
            const auto sea =
                at(.32 + .108 * n)
                    .child({s * (321 - 95 * u + 15 * n), harbour ? -10.f : -1.f, 87 - 97 * u});
            const auto boat =
                sea.child({0, 13, 0},
                          Quat::from_euler({.yaw = .51f * s, .roll = .18f * std::sin(8 * t + n)}));
            boat.put(dark, {}, 46 * sail, 3.8f);
            boat.put(white, {0, 10, 0}, 42 * sail, 4.1f);
            boat.span(stone, {0, 0, 0}, {0, 152 * sail, 0}, 5);
            const auto paint = i % 2 == 0 ? red : gold;
            for (int j = 0; j < 10; ++j) {
                const f32  h      = static_cast<f32>(j);
                const f32  w      = (10 - h) * 8 * sail;
                const f32  y      = (35 + 11 * h) * sail;
                const auto stripe = (j % 4 < 2) ? white : paint;
                boat.span(stripe, {-s * 4, y, -w * .46f}, {s * w * .86f, y, 1}, 21 * sail);
                sea.put(white, {s * (11 + h * 3), 3, 65 + h * 13}, 15 - h, 2);
            }
        }
    }

    // Balloons rise from the fields at different heights.
    void valley() const {
        for (int i = 0; i < 5; ++i) {
            const f32  n      = static_cast<f32>(i);
            const f32  s      = i % 2 == 0 ? -direction() : direction();
            const f32  ascent = smoothstep(-.46f + .06f * n, .57f + .06f * n, t);
            const f32  x      = s * (228 + 34 * std::cos(n * 2) + 68 * ascent);
            const auto basket = at(.24 + .104 * n);
            basket.put(models.get().find(asset_id("farm.balloon"), static_cast<u32>(i % 2)),
                       {x, 16 + 165 * ascent + 37 * std::sin(3 * n), 0}, .96f + .31f * std::cos(n),
                       1, Quat::from_euler({.roll = s * .113f * std::sin(n + 9 * t)}));
        }
    }

    // The local train crosses the lower town on its own rails. Even
    // the catenary is below the flying lanes.
    void railway() const {
        const auto rail = at(.448);
        const auto deck = Quat::from_euler({.yaw = 1.57f});
        rail.put(black, {0, -58, 0}, 71, 21, deck);
        for (const f32 s : {-1.f, 1.f}) {
            rail.span(stone, {-715, -45, 22 * s}, {715, -45, 22 * s}, 9);
            rail.span(dark, {-715, -43, 6 * s}, {715, -43, 6 * s}, 4);
        }
        rail.span(dark, {-706, -7, 0}, {706, -7, 0}, 1);
        for (int i = -5; i <= 5; ++i) {
            const f32 x = 135 * static_cast<f32>(i);
            rail.span(stone, {x, -152, 0}, {x, -58, 0}, 40);
            rail.span(dark, {x, -49, 21}, {x, -5, 21}, 3);
            rail.span(stone, {x, -7, 22}, {x, -7, -3}, 3);
        }
        const f32 head = direction() * (27 + 205 * t);
        for (int i = 0; i < 5; ++i) {
            const auto coach = rail.child({head - 53 * direction() * static_cast<f32>(i), -34, 0});
            coach.put(white, {}, 16, 3.87f, deck);
            coach.put(black, {0, -6, 0}, 17, 3.04f, deck);
            coach.put(ivory, {0, 7, 0}, 18, 2.83f, deck);
            for (const f32 s : {-1.f, 1.f}) {
                coach.put(ivory, {0, 0, s * 5}, 17, 3.04f,
                          Quat::from_euler({.yaw = 1.57f, .roll = s * 1.57f}));
                coach.span(dark, {-21, 2, 8 * s}, {21, 2, 8 * s}, 6);
                coach.span(red, {-24, -4, 8 * s}, {24, -4, 8 * s}, 3);
                coach.put(gold, {19, 0, 8 * s}, 5, 2.5f, Quat::from_euler({.pitch = 1.57f}));
            }
            if (i == 0) {
                coach.put(gold, {24 * direction(), -2, 0}, 13);
                coach.put(dark, {25 * direction(), 3, 0}, 13);
            }
        }
    }

    // Place the berth parallel to the *actual* field edge. The nearest
    // tile can move by half a field from one seed to the next.
    void freight(f64 edge) const {
        const auto& b      = *path.get().passage();
        const f64   berth  = 149 + .15 * (b.end - b.start);
        const auto  sea    = Set{*this, path.get().arrival(), {berth, 0, edge}};
        const auto  crane  = models.get().find(asset_id("port.crane"));
        const auto  across = Quat::from_euler({.yaw = 1.57f});
        sea.put(models.get().find(asset_id("port.quay")), {36, -12, -32}, .91f);
        sea.put(crane, {0, -11, -52}, 1.14f, 1, across);
        sea.put(models.get().find(asset_id("port.cargo")), {0, -11, -205}, .97f, 1.08f, across);
        at(0).put(crane, {-310, -12, 263}, 1.06f);
        const f32  lift  = smoothstep(-.17f, .25f, t);
        const f32  shift = smoothstep(.15f, .59f, t);
        const Vec3 load  = {-13, 26 + 28 * lift, -205 + 31 * shift};
        const auto hook  = sea.child(load, across);
        hook.put(models.get().find(asset_id("port.yard")), {}, .63f, .85f);
        for (const f32 s : {-1.f, 1.f}) {
            sea.span(dark, {s * 14, 81, -200 + 31 * shift}, load + Vec3{s * 22, 19, 0}, 1.9f);
            hook.span(gold, {s * 8, 19, -28}, {s * 8, 19, 28}, 3);
        }
    }

    // Overlapping ribs of sandstone over the bend. The high opening
    // leaves a second flight level clear for the afterburner.
    void cave() const {
        for (int i = 0; i < 8; ++i) {
            const f32  n     = static_cast<f32>(i);
            const auto ring  = at(.12 + .080 * n);
            const f32  ledge = std::cos(n * 2.9f);
            ring.put(dark, {0, 588 + ledge * 9, 0}, 412, 1.08f,
                     Quat::from_euler({.yaw = n * .65f}));
            for (const f32 s : {-1.f, 1.f}) {
                // On the inside of a tight turn, the normals converge
                // behind the bend. Leave the launch lanes clear there.
                if (s > 0 && (i == 2 || i == 3)) {
                    continue;
                }
                const f32 shift = 12 * ledge * s;
                ring.put(i == 0 ? stone : dark, {s * (284 + shift), 403, -10}, 329, 1.19f,
                         Quat::from_euler({.pitch = n * .64f}));
                ring.put(stone, {s * (339 - shift), 173, 7}, 370, 1.17f,
                         Quat::from_euler({.roll = n * .45f}));
                ring.put(dark, {s * 291, 33, -12}, 313, 1.13f, Quat::from_euler({.yaw = n}));
                // A shelf of wet rock and broken lines of foam at
                // water level give the passage a visible foothold.
                const auto foot = ring.child({s * (177 + shift), -4, 0});
                foot.put(stone, {}, 74 + 19 * ledge, 1.6f, Quat::from_euler({.yaw = s * .54f}));
                for (int j = 0; j < 6; ++j) {
                    const f32 a    = static_cast<f32>(j);
                    const f32 foam = 5 + 3 * std::sin(12 * t + 3 * n + a);
                    foot.put(white, {-s * (30 + 9 * std::sin(a)), 1, 15 * a - 42}, foam, 2.1f);
                }
            }
        }
        // The back wall hides the bay until the bend opens up.
        at(.44).put(dark, {302, 80, 74}, 308, 1.08f);
        at(.31).put(stone, {-433, 118, -150}, 474, 1.08f);
        at(.31).put(dark, {-460, 135, 76}, 453);
        at(.64).put(stone, {374, 143, 26}, 426, 1.20f);
        // A colony stirs in the vault and scatters towards daylight.
        const auto mouth = at(.65);
        for (int i = 0; i < 9; ++i) {
            const f32  n    = static_cast<f32>(i);
            const f32  u    = smoothstep(.03f + n * .012f, .63f, t);
            const f32  side = i % 2 == 0 ? 1.f : -1.f;
            const auto bat = mouth.child({side * (20 + u * 145 + 55 * std::sin(n * 2)),
                                          204 + 35 * std::cos(n) + 15 * u, 129 * u + 13 * n - 144});
            bat.put(dark, {}, 5, 1.74f);
            for (const f32 hand : {-1.f, 1.f}) {
                const f32  beat = .28f + .91f * std::sin(t * 57 + n);
                const auto wing = bat.child({}, Quat::from_euler({.roll = hand * beat}));
                wing.put(black, {hand * 7, 0, 0}, 8, 1.86f,
                         Quat::from_euler({.yaw = hand * 1.52f}));
                wing.put(black, {hand * 15, -2, -1}, 5, 1.6f,
                         Quat::from_euler({.yaw = hand * 1.42f, .roll = -hand * .64f}));
            }
        }
    }
};
} // namespace

void SceneView::add_interlude(std::string_view from, std::string_view to, f64 edge,
                              Vec3d eye) noexcept {
    const auto& block = *path_.passage();
    const auto& fire  = explosion_.at(1).meshes.looks;
    const Stage stage{
        list_,
        models_,
        path_,
        eye,
        static_cast<f32>((path_.distance() - block.start) / (block.end - block.start)),
        actions_.at(static_cast<usize>(ActionBurst::JumpPuff)).meshes.looks.at(0),
        fire.at(4),
        explosion_.at(2).meshes.looks.at(0),
        fire.at(3),
        fire.at(1),
        explosion_.at(3).meshes.looks.at(2),
        explosion_.at(3).meshes.looks.at(0)};
    if (from == "port" && to == "campagne") {
        stage.freight(edge);

    } else if (from == "canyon" && to == "cote") {
        stage.cave();
        const f32 shade = smoothstep(.097f, .239f, stage.t) * (1 - smoothstep(.50f, .69f, stage.t));
        auto&     light = frame_.lighting;
        light.sun.r *= 1 - .84f * shade;
        light.sun.g *= 1 - .74f * shade;
        light.sun.b *= 1 - .56f * shade;
        light.sky_ambient.r *= 1 - .79f * shade;
        light.sky_ambient.g *= 1 - .49f * shade;
        light.ground_ambient.r *= 1 - .78f * shade;
        light.ground_ambient.b *= 1 + .43f * shade;
    } else {
        const auto has = [&](std::string_view id) { return from == id || to == id; };
        if (has("cimes")) {
            stage.skyline(from == "cimes", has("port"), has("cote"));
        } else if (has("port") || has("cote")) {
            stage.regatta(has("port"));
        } else if (has("campagne")) {
            stage.valley();
        } else {
            stage.railway();
        }
    }
}

} // namespace g2t::view
