#include <g2t/core/math.hpp>
#include <g2t/view/scene_view.hpp>
#include <g2t/world/decor.hpp>

#include <algorithm>
#include <cmath>
#include <functional>

namespace g2t::view {

namespace {

// Each bank reacts as the flight reaches it. The wave travels along the
// landscape, so it stays in place on pause and leads a fast plane too.
struct Crossing {
    std::reference_wrapper<gfx::DrawList> list;
    Vec3d                                 eye;
    f64                                   distance  = 0;
    f64                                   joint     = 0;
    f32                                   time      = 0;
    f32                                   remaining = 0;
    ModelRef                              puff;
    ModelRef                              sand;
    ModelRef                              slate;
    ModelRef                              ivory;
    ModelRef                              ochre;

    CourseFrame frame;

    void put(ModelRef model, Vec3d centre, f32 size, f32 stretch = 1.0f, Quat turn = {}) const {
        size *= remaining;
        if (size > 0.05f) {
            list.get().add(model.mesh, model.bounds,
                           {.position = relative_to(frame.place(centre), eye),
                            .rotation = frame.turn() * turn,
                            .scale    = size,
                            .stretch  = stretch});
        }
    }

    // One flock takes off from the roofs, banks over them, then parts.
    // The wing roots stay together during both strokes and the glide.
    void flock(f64 z, f32 side, ModelRef wing, f32 height, f32 rate) const {
        for (int i = 0; i < 7; ++i) {
            const f32 n     = static_cast<f32>(i);
            const f32 phase = n * 2.4f + side;
            const f64 perch = z + 45 * n;
            const f32 ahead = static_cast<f32>(perch - distance);
            const f32 t     = saturate((1130.0f - ahead) / 940.0f);
            if (t <= 0 || ahead < -260) {
                continue;
            }
            const f32   rise = smoothstep(0.0f, 0.68f, t);
            const f32   turn = smoothstep(0.36f, 1.0f, t);
            const f32   size = smoothstep(0.0f, 0.17f, t) * (0.59f + 0.12f * std::cos(phase));
            const f32   beat = 0.28f + (0.73f - 0.60f * turn) * std::sin(rate * time + phase);
            const Vec3d centre{
                side * (168.0f + 22.0f * std::sin(phase) - 29.0f * rise + 142.0f * turn),
                height + rise * (107.0f + 41.0f * std::cos(phase)) + n * 6.0f, perch + 162.0f * t};
            const Quat attitude = Quat::from_euler(
                {.yaw = side * (0.62f - 1.6f * turn), .roll = side * (0.35f - 0.68f * turn)});
            put(wing, centre, 6.0f * size, 2.1f, attitude);
            for (const f32 hand : {-1.0f, 1.0f}) {
                const Quat flap =
                    attitude * Quat::from_euler({.pitch = -beat, .yaw = hand * 1.57f});
                const Vec3 half = flap * Vec3{0, 0, 9.0f * size};
                put(wing, centre + to_vec3d(half), 7.0f * size, 2.75f, flap);
            }
        }
    }

    // Smoke, spray and the curl of the wind share the small shapes already
    // resident for flight effects. The anchors stay on the far side of the
    // shoulders even at full extension. No shadow or flight particle slots.
    void spray(f64 z) const {
        for (const f32 side : {-1.0f, 1.0f}) {
            for (int i = 0; i < 11; ++i) {
                const f32 n      = static_cast<f32>(i);
                const f64 source = z + n * 27.0f + side * 25.0f;
                const f32 t = saturate((920.0f - static_cast<f32>(source - distance)) / 790.0f);
                if (t <= 0 || t >= 1) {
                    continue;
                }
                const f32 swell  = 4.0f * t * (1.0f - t);
                const f32 ripple = 0.85f + 0.15f * std::sin(n * 1.7f + side);
                const f32 x      = 119.0f + 46.0f * t + 17.0f * std::sin(n * 0.65f);
                const f32 height = swell * 28.0f * ripple;
                put(puff, {side * x, 0.0, source}, height, 2.0f);
                const Vec3d crest{side * (x + height * 0.24f), height * 0.68f, source};
                put(puff, crest, height * 0.7f, 2.6f, Quat::from_euler({.yaw = side * 0.34f}));
                const f32 jet = swell * (66.0f + 29.0f * std::sin(1.7f * n + side));
                put(puff, crest + Vec3d{side * jet * 0.26f, jet * 0.3f, 4.0f}, swell * 6.0f,
                    jet * 0.09f, Quat::from_euler({.pitch = -1.05f, .yaw = side}));
                put(ivory, crest + Vec3d{side * jet * 0.7f, jet, 6.0f}, swell * 7.0f, 1.65f,
                    Quat::from_euler({.pitch = 3.0f * time + n}));
            }
        }
    }

    // A gust curls up from the base of each cliff. Windblown leaves over
    // the fields follow a lower, wider arc.
    void gust(f64 z, f32 side, bool field) const {
        const f64 centre = z + 154.0 + side * 109.0;
        const f32 t      = saturate((1190.0f - static_cast<f32>(centre - distance)) / 1080.0f);
        if (t <= 0 || t >= 1) {
            return;
        }
        const f32 spread = smoothstep(0.35f, 1.0f, t);
        const f32 weight = smoothstep(0.0f, 0.22f, t) * (1.0f - smoothstep(0.69f, 1.0f, t));
        const f32 base   = field ? 175.0f : 146.0f;
        for (int i = 0; i < 26; ++i) {
            const f32   n        = static_cast<f32>(i);
            const f32   h        = std::fmod(n / 26.0f + 0.72f * t, 1.0f);
            const f32   strength = weight * 4 * h * (1 - h);
            const f32   drift    = std::sin(n * 2.32f + side);
            const f32   a        = h * (field ? 8.0f : 13.0f) + time * 2.7f + side + 0.53f * drift;
            const f32   radius   = (field ? 48.0f : 31.0f) * (0.53f + h + 0.12f * drift);
            const Vec3d pos{side * (base + spread * 113.0f * h + radius * std::cos(a)),
                            h * (field ? 162.0f : 271.0f) * (0.61f + 0.42f * t + 0.15f * drift),
                            centre + radius * std::sin(a) + (field ? 155.0f : 54.0f) * h};
            const Quat  roll =
                Quat::from_euler({.pitch = h * 6.0f + time * 2.0f, .yaw = -side * a, .roll = a});
            put((field && i % 3 == 0) ? ivory : ochre, pos, strength * (field ? 14.0f : 11.0f),
                1.45f, roll);
            if (!field && i % 2 == 0) {
                put(sand, pos + Vec3d{0, -12.0, 0}, strength * 9.0f, 5.5f,
                    Quat::from_euler({.pitch = -0.35f, .yaw = -side * a}));
            }
        }
    }

    // A bend can place the inside bank between the chase camera and
    // the three lanes. Thin the vapour before it reaches that corridor.
    void cloud(Vec3d centre, f32 size, f32 stretch) const {
        const auto p   = frame.place(centre);
        const f64  z   = std::clamp(p.z, eye.z, std::max(eye.z, distance + 150.0));
        const f64  gap = std::hypot(p.x, p.z - z);
        put(puff, centre, size * smoothstep(164, 284, static_cast<f32>(gap)), stretch);
    }

    // Low clouds part in two tiers, with a second bank above the rooftops.
    void clouds(f64 z) const {
        for (const f32 side : {-1.0f, 1.0f}) {
            for (int i = 0; i < 10; ++i) {
                const f32 n      = static_cast<f32>(i);
                const f64 source = z + 32.0f * n + side * 52.0f;
                const f32 t = saturate((1220.0f - static_cast<f32>(source - distance)) / 1050.0f);
                const f32 open   = smoothstep(0.20f, 0.91f, t);
                const f32 billow = std::sin(n * 2.6f + side + time * 0.91f);
                const f32 width  = smoothstep(0.0f, 0.2f, t) * (74.0f + 23.0f * billow);
                const f32 edge   = 178.0f + open * 204.0f + 24.0f * std::cos(n * 1.56f + side);
                cloud({side * edge, 66.0f + billow * 23.0f - 22.0f * open, source}, width, 1.54f);
                cloud({side * (edge + 48.0f - 43.0f * billow),
                       144.0f - billow * 32.0f + 76.0f * open, source + 38.0},
                      width * 0.92f, 1.92f);
            }
        }
    }

    void bank(const world::BiomeScene& scene, f32 direction) const {
        // Centre each group on its own side, leading to a second movement
        // about half a kilometre beyond the first one.
        const f64 z = joint + direction * 235.0 - 130.0;
        if (scene.layers.empty()) {
            clouds(z);
            return;
        }
        const auto ground = scene.layers.front().model;
        if (ground == asset_id("mons.street")) {
            flock(z, -1.0f, slate, 41.0f, 15.0f);
        } else if (ground == asset_id("bruxelles.street")) {
            flock(z, 1.0f, ivory, 54.0f, 11.0f);
        } else if (ground == asset_id("coast.water")) {
            spray(z);
            flock(z, -1.0f, ivory, 92.0f, 9.0f);
        } else if (ground == asset_id("canyon.wash")) {
            gust(z, -1.0f, false);
            gust(z, 1.0f, false);
        } else if (ground == asset_id("port.quay")) {
            flock(z, 1.0f, slate, 87.0f, 8.0f);
        } else if (ground == asset_id("farm.meadow")) {
            gust(z, -1.0f, true);
            gust(z, 1.0f, true);
        }
    }
};

} // namespace

void SceneView::add_crossing_motion(const world::World& world, Vec3d plane, Vec3d eye,
                                    Seconds time) noexcept {
    const auto& biomes   = world.settings().biomes;
    const f64   distance = plane.z;
    world.for_each_block([&](const world::Block& block) {
        if (!block.transition() || block.end < distance || block.start > distance + 1650.0) {
            return;
        }
        if (biomes.at(block.biome).segments == "port" &&
            biomes.at(block.next_biome).segments == "campagne") {
            return;
        }
        const auto& before = biomes.at(block.biome).scene;
        const auto& after  = biomes.at(block.next_biome).scene;
        const f64   joint =
            world::ground_joint(world.start_distance(), block, before.layers, after.layers);
        // Reuse the air puff, light smoke and the folded plates of C18.
        const auto& shards = explosion_.at(3).meshes.looks;
        Crossing crossing{list_,
                          eye,
                          distance,
                          joint,
                          static_cast<f32>(time),
                          smoothstep(0.0f, 145.0f, static_cast<f32>(block.end - distance)),
                          actions_.at(static_cast<usize>(ActionBurst::JumpPuff)).meshes.looks.at(0),
                          explosion_.at(2).meshes.looks.at(1),
                          shards.at(2),
                          shards.at(0),
                          shards.at(3),
                          path_.at(before.layers.empty() ? joint - 215.0 : block.start)};
        crossing.bank(before, -1.0f);
        crossing.frame = path_.at(after.layers.empty() ? joint + 215.0 : block.end);
        crossing.bank(after, 1.0f);
    });
}

} // namespace g2t::view
