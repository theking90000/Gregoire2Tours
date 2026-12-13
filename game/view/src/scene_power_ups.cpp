#include <g2t/anim/ease.hpp>
#include <g2t/core/math.hpp>
#include <g2t/view/scene_view.hpp>

#include <algorithm>
#include <bit>
#include <cmath>

// The power-ups in the scene (C25 T4): SceneView's, apart from the rest of
// its frame.

namespace g2t::view {

namespace {

// What is drawn behind the plane (as the world's pieces).
constexpr f64 kBehind = 150.0;

// The ring's model across (T1: pickup.halo, 14 m).
constexpr f32 kHaloSize = 14.0f;

// Turned about y so that its face (±z) looks at `eye` from `at`.
[[nodiscard]] Quat facing(Vec3d at, Vec3d eye) noexcept {
    const Vec3d to = eye - at;
    return Quat::from_axis_angle(kUp, std::atan2(static_cast<f32>(to.x), static_cast<f32>(to.z)));
}

// The phase of a periodic motion at `time`, in [0, 1).
[[nodiscard]] f32 phase(Seconds time, Seconds period) noexcept {
    const Seconds turns = time / period;
    return static_cast<f32>(turns - std::floor(turns));
}

} // namespace

void SceneView::add_power_ups(const world::World& world, Vec3d plane, f32 speed, Seconds time,
                              Vec3d eye) noexcept {
    const PowerUpLook& look = power_up_look_;
    const ModelRef     halo = models_.find(world::kPowerUpHalo);
    if (halo.mesh != gfx::kNoMesh) {
        glow_.at(halo.mesh) = look.halo_glow;
    }
    const auto spin = Quat::from_axis_angle(
        kUp, phase(time * static_cast<f64>(look.turns_per_second), 1.0) * kTau);
    const f32 bob = look.bob * std::sin(phase(time, look.bob_period) * kTau);
    // A power-up and its ring around `centre`, `scale` times their size.
    // Neither is drawn until its model has arrived (they stream in): a
    // silhouette's box would read as a bug.
    const auto place = [&](world::PowerUp kind, Vec3d centre, f32 scale) {
        const ModelRef model = models_.find(world::power_up_model(kind));
        if (model.mesh != gfx::kNoMesh && !model.is_silhouette) {
            glow_.at(model.mesh) = look.glow;
            add(model, centre - Vec3d{0.0, static_cast<f64>(model.bounds.center.y * scale), 0.0},
                spin, eye, 1.0f, true, scale);
        }
        if (halo.mesh != gfx::kNoMesh && !halo.is_silhouette) {
            // Turned about its centre, which is its model's half height up.
            const Quat turn = facing(centre, eye);
            add(halo, centre + (turn * Vec3{0.0f, -halo.bounds.center.y * scale, 0.0f}), turn, eye,
                1.0f, true, scale);
        }
    };

    const world::TakenPowerUps* taken = context_.taken_power_ups;
    world.for_each_power_up(
        plane.z - kBehind, plane.z + static_cast<f64>(frame_.fog.end),
        [&](world::PowerUpRef ref, const world::PowerUpSpot& spot) {
            if (taken == nullptr || !taken->contains(ref)) {
                place(spot.kind, spot.centre + Vec3d{0.0, static_cast<f64>(bob), 0.0}, 1.0f);
            }
        });
    if (taken == nullptr) {
        return;
    }
    // The latest taken pop and burst into sparks, riding along with the
    // plane (as the coins').
    const Seconds pop   = look.pop_swell + look.pop_vanish;
    const Seconds flown = time - context_.ended;
    taken->for_each_recent([&](const world::TakenPowerUps::Taking& taking) {
        const Seconds             since = std::max(time - taking.time, 0.0);
        const world::PowerUpSpot* spot  = world.power_up(taking.power_up);
        if (spot == nullptr || since >= static_cast<Seconds>(look.sparks.lifetime)) {
            return;
        }
        const Seconds ridden = std::max(flown - taking.time, 0.0);
        const Vec3d   at =
            spot->centre + Vec3d{0.0, static_cast<f64>(bob), static_cast<f64>(speed) * ridden};
        if (since < look.pop_swell) {
            const f32 t = anim::ease(anim::Ease::QuadOut, static_cast<f32>(since / look.pop_swell));
            place(taking.kind, at, lerp(1.0f, look.pop_scale, t));
        } else if (since < pop) {
            const f32 t = anim::ease(anim::Ease::QuadIn,
                                     static_cast<f32>((since - look.pop_swell) / look.pop_vanish));
            place(taking.kind, at, lerp(look.pop_scale, 0.0f, t));
        }
        ParticleEffect sparks{
            .burst  = look.sparks,
            .meshes = {.looks = {bright_spark_}, .count = 1},
        };
        sparks.burst.normal = to_vec3(eye - at);
        const u64 seed      = mix64(taking.power_up.block, taking.power_up.index);
        particles_.burst(sparks, seed, static_cast<f32>(since),
                         [&](ModelRef mesh, const anim::Spark& spark) {
                             add_particle(mesh, at + to_vec3d(spark.offset), spin, eye, spark.size);
                         });
    });
}

void SceneView::add_shield(Vec3d centre, Seconds time, Vec3d eye) noexcept {
    const PowerUpLook& look = power_up_look_;
    const ModelRef     halo = models_.find(world::kPowerUpHalo);
    if (halo.mesh == gfx::kNoMesh || halo.is_silhouette) {
        return;
    }
    const Vec3 to     = to_vec3(eye - centre);
    const f32  away   = length(to);
    const Vec3 normal = away > 1e-3f ? to / away : Vec3{0.0f, 0.0f, -1.0f};
    const Quat turn =
        rotation_between({0.0f, 0.0f, 1.0f}, normal) *
        Quat::from_axis_angle({0.0f, 0.0f, 1.0f},
                              phase(time * static_cast<f64>(look.shield_turns), 1.0) * kTau);
    const f32  size = look.shield_size / kHaloSize;
    const auto ring = [&](f32 scale) {
        add(halo, centre + (turn * Vec3{0.0f, -halo.bounds.center.y * scale, 0.0f}), turn, eye,
            1.0f, true, scale);
    };

    const Seconds left = context_.shield_left;
    if (left > 0.0) {
        // Blinking its last seconds: off half of each blink.
        const bool shown = left > look.blink_last || phase(left, look.blink_period) >= 0.5f;
        if (shown) {
            ring(size * (1.0f + (look.shield_pulse *
                                 std::sin(phase(time, look.shield_pulse_period) * kTau))));
        }
        return;
    }
    // Broken (decision 8): it swells away, its sparks burst out.
    const Seconds broke = context_.shield_broke;
    if (broke < 0.0) {
        return;
    }
    const Seconds since = time - broke;
    if (since < 0.0 || since >= static_cast<Seconds>(look.shield_sparks.lifetime)) {
        return;
    }
    if (since < look.shield_burst) {
        ring(size *
             lerp(1.0f, look.shield_burst_scale,
                  anim::ease(anim::Ease::QuadOut, static_cast<f32>(since / look.shield_burst))));
    }
    ParticleEffect sparks{
        .burst  = look.shield_sparks,
        .meshes = {.looks = {shield_spark_}, .count = 1},
    };
    sparks.burst.normal = normal;
    particles_.burst(sparks, mix64(std::bit_cast<u64>(broke)), static_cast<f32>(since),
                     [&](ModelRef mesh, const anim::Spark& spark) {
                         add_particle(mesh, centre + to_vec3d(spark.offset), turn, eye, spark.size);
                     });
}

} // namespace g2t::view
