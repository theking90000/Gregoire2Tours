#include <g2t/view/particles.hpp>

#include <doctest/doctest.h>

#include <array>
#include <vector>

using namespace g2t;
using namespace g2t::view;

namespace {

// An effect of `count` particles, all alive for a second, in `looks` looks
// over their life, each look a mesh numbered from 10.
[[nodiscard]] ParticleEffect effect_of(u32 count, u32 looks = 1) {
    ParticleEffect effect{
        .burst  = {.count = count, .lifetime = 1.0f, .stages = looks},
        .meshes = {.count = looks},
    };
    for (u32 i = 0; i < looks; ++i) {
        effect.meshes.looks.at(i) = {
            .mesh          = static_cast<gfx::MeshId>(10 + i),
            .bounds        = {},
            .is_silhouette = false,
        };
    }
    return effect;
}

} // namespace

TEST_CASE("particles: a burst's live particles are drawn with the mesh of their look") {
    Particles            particles;
    const ParticleEffect fire = effect_of(6, 3);
    particles.begin();
    std::vector<gfx::MeshId> meshes;
    particles.burst(fire, 4, 0.1f, [&](ModelRef mesh, const anim::Spark& spark) {
        CHECK(mesh.mesh == static_cast<gfx::MeshId>(10 + spark.look));
        meshes.push_back(mesh.mesh);
    });
    CHECK(meshes == std::vector<gfx::MeshId>(6, 10)); // all young: the first look
    meshes.clear();
    particles.burst(fire, 4, 0.9f,
                    [&](ModelRef mesh, const anim::Spark&) { meshes.push_back(mesh.mesh); });
    CHECK(meshes == std::vector<gfx::MeshId>(6, 12)); // all old: the last
    CHECK(particles.stats().drawn == 12);

    // Over, or before: nothing.
    u32 drawn = 0;
    particles.burst(fire, 4, 1.0f, [&](ModelRef, const anim::Spark&) { ++drawn; });
    particles.burst(fire, 4, -0.1f, [&](ModelRef, const anim::Spark&) { ++drawn; });
    CHECK(drawn == 0);
}

TEST_CASE("particles: a look without its mesh is not drawn, nor counted") {
    Particles      particles;
    ParticleEffect effect          = effect_of(5);
    effect.meshes.looks.at(0).mesh = gfx::kNoMesh; // not uploaded
    particles.begin();
    u32 drawn = 0;
    particles.burst(effect, 1, 0.5f, [&](ModelRef, const anim::Spark&) { ++drawn; });
    CHECK(drawn == 0);
    CHECK(particles.stats().drawn == 0);
    effect.meshes.count = 0; // no looks at all
    particles.burst(effect, 1, 0.5f, [&](ModelRef, const anim::Spark&) { ++drawn; });
    CHECK(drawn == 0);
}

TEST_CASE("particles: over the budget, the rest is dropped and counted, frame by frame") {
    Particles            particles{10};
    const ParticleEffect smoke = effect_of(8);
    particles.begin();
    u32        drawn = 0;
    const auto count = [&](ModelRef, const anim::Spark&) { ++drawn; };
    particles.burst(smoke, 1, 0.5f, count);
    particles.burst(smoke, 2, 0.5f, count);
    particles.finish();
    CHECK(drawn == 10);
    CHECK(particles.stats().drawn == 10);
    CHECK(particles.stats().dropped == 6);

    particles.begin(); // a new frame: a budget of its own
    CHECK(particles.stats().drawn == 0);
    CHECK(particles.stats().dropped == 0);
    particles.burst(smoke, 1, 0.5f, count);
    CHECK(particles.stats().drawn == 8);
}

TEST_CASE("particles: emitted bursts in fixed memory, drawn while alive, from their origin") {
    Particles                           particles;
    const std::array<ParticleEffect, 2> effects{effect_of(2), effect_of(3)};
    particles.emit({.effect = 0, .origin = {1.0, 0.0, 0.0}}, 1.0, 7);
    particles.emit({.effect = 1, .origin = {9.0, 0.0, 0.0}, .relative_x = true}, 1.5, 8);
    particles.emit({.effect = 5, .origin = {3.0, 0.0, 0.0}}, 1.5, 9); // no such effect

    const auto origins_at = [&](Seconds now, f64 x = 0.0) {
        std::vector<f64> origins;
        particles.begin();
        particles.draw_emitted(now, effects, x, [&](ModelRef, Vec3d origin, const anim::Spark&) {
            origins.push_back(origin.x);
        });
        return origins;
    };
    CHECK(origins_at(0.9).empty());                       // none yet
    CHECK(origins_at(1.2) == std::vector<f64>{1.0, 1.0}); // the first
    // Through a wall kick only the sparks on the flank follow the sideways motion.
    CHECK(origins_at(1.7, 46) == std::vector<f64>{1.0, 1.0, 55.0, 55.0, 55.0});
    CHECK(origins_at(1.8, 66) == std::vector<f64>{1.0, 1.0, 75.0, 75.0, 75.0});
    CHECK(origins_at(2.2, 46) == std::vector<f64>{55.0, 55.0, 55.0}); // the first is over
    particles.clear();
    CHECK(origins_at(1.7).empty());

    // A full ring forgets the oldest.
    for (usize i = 0; i < Particles::kMaxEmitted + 4; ++i) {
        particles.emit({.effect = 0, .origin = {static_cast<f64>(i), 0.0, 0.0}}, 0.0, i);
    }
    CHECK(origins_at(0.5).size() == 2 * Particles::kMaxEmitted);
}
