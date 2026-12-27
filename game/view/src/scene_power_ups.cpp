#include <g2t/anim/ease.hpp>
#include <g2t/core/math.hpp>
#include <g2t/view/scene_view.hpp>

#include "particle_meshes.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

// The power-ups in the scene (C25 T4): SceneView's, apart from the rest of
// its frame.

namespace g2t::view {

namespace {

// What is drawn behind the plane (as the world's pieces).
constexpr f64 kBehind = 150.0;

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
                place(spot.kind, path_.place(spot.centre) + Vec3d{0.0, static_cast<f64>(bob), 0.0},
                      1.0f);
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
        const Vec3d   at     = path_.place(spot->centre) +
                               Vec3d{0.0, static_cast<f64>(bob), static_cast<f64>(speed) * ridden};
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
    gfx::Bubble        bubble{
        .centre    = relative_to(centre, eye) + Vec3{0.0f, look.shield_lift, 0.0f},
        .radius    = look.shield_radius,
        .color     = look.shield_color,
        .opacity   = 1.0f,
        .time      = static_cast<f32>(std::fmod(time, 1000.0)),
        .sharpness = look.shield_sharpness,
        .ripple    = look.shield_ripple,
        .core      = look.shield_core,
    };

    const Seconds left = context_.shield_left;
    if (left > 0.0) {
        bubble.radius *=
            1.0f + (look.shield_breathe * std::sin(phase(time, look.shield_breathe_period) * kTau));
        // Blinking its last seconds: dimmed half of each blink.
        if (left < look.blink_last && phase(left, look.blink_period) < 0.5f) {
            bubble.opacity = look.blink_low;
        }
        frame_.bubble = bubble;
        return;
    }
    // Broken (decision 21): it swells away, its shards burst out.
    const Seconds broke = context_.shield_broke;
    if (broke < 0.0) {
        return;
    }
    const Seconds since = time - broke;
    if (since < 0.0 || since >= static_cast<Seconds>(look.shield_shards.lifetime)) {
        return;
    }
    if (since < look.shield_burst) {
        const f32 t = anim::ease(anim::Ease::QuadOut, static_cast<f32>(since / look.shield_burst));
        bubble.radius *= lerp(1.0f, look.shield_burst_scale, t);
        bubble.opacity = 1.0f - t;
        frame_.bubble  = bubble;
    }
    ParticleEffect shards{
        .burst  = look.shield_shards,
        .meshes = {.looks = {shield_shard_}, .count = 1},
    };
    shards.burst.normal = normalize(to_vec3(eye - centre));
    particles_.burst(shards, mix64(std::bit_cast<u64>(broke)), static_cast<f32>(since),
                     [&](ModelRef mesh, const anim::Spark& spark) {
                         add_particle(mesh, centre + to_vec3d(spark.offset), spark.spin, eye,
                                      spark.size);
                     });
}

void SceneView::make_afterburner() {
    const PowerUpLook& look = power_up_look_;
    flame_.burst            = look.flame;
    for (usize i = 0; i < look.flame_colors.size(); ++i) {
        const ModelRef ball{
            .mesh          = upload_ball(meshes_, look.flame_colors.at(i), "afterburner flame"),
            .bounds        = {.center = {}, .radius = 0.5f},
            .is_silhouette = false,
        };
        flame_.meshes.looks.at(i) = ball;
        flame_.meshes.glow.at(i)  = look.flame_glow.at(i);
        glow_.at(ball.mesh)       = look.flame_glow.at(i);
    }
    flame_.meshes.count = static_cast<u32>(look.flame_colors.size());
}

void SceneView::add_afterburner(const CraftLook& craft, const CraftPose& pose,
                                std::optional<Quat> rotation, Vec3d centre, Seconds time, f32 boost,
                                Vec3d eye) noexcept {
    const PowerUpLook& look = power_up_look_;
    if (!rotation || time < flame_until_ - 1.0) {
        flame_until_ = -1.0; // not flying, or a new game
    }
    if (context_.afterburner_left > 0.0) {
        flame_until_ = time;
    }
    if (!rotation || flame_until_ < 0.0 || look.flame_period <= 0.0) {
        return;
    }
    // A burst every period, out of each nozzle, riding along with the
    // plane: those born while it burnt, still alive.
    const auto life = static_cast<Seconds>(anim::burst_duration(flame_.burst));
    if (time - flame_until_ > life) {
        return;
    }
    const auto           anchors = craft_nozzles(craft, pose);
    std::array<Vec3d, 2> origins{};
    for (usize i = 0; i < craft.nozzle_count; ++i) {
        origins.at(i) = craft_point(craft, anchors.at(i), centre, *rotation);
    }
    ParticleEffect flame = flame_;
    if (craft.articulated() && craft.model != asset_id("plane.bombardino")) {
        // Keep the heels visible and angle the jets over the receding deck.
        flame.burst.size *= 0.52f;
        flame.burst.spread *= 0.7f;
        flame.burst.normal.y = 0.12f * runner_.riding;
    }
    flame.burst.normal = *rotation * flame.burst.normal;
    flame.burst.speed *= lerp(1.0f, look.flame_stretch, boost); // longer, faster
    const auto last   = static_cast<i64>(std::floor(time / look.flame_period));
    const auto bursts = static_cast<i64>(std::ceil(life / look.flame_period));
    for (i64 k = last; k >= last - bursts; --k) {
        const Seconds born = static_cast<Seconds>(k) * look.flame_period;
        if (born > flame_until_) {
            continue;
        }
        for (usize i = 0; i < craft.nozzle_count; ++i) {
            const Vec3d nozzle = origins.at(i);
            const u64   seed   = mix64((static_cast<u64>(k) * 2u) + i);
            particles_.burst(flame, seed, static_cast<f32>(time - born),
                             [&](ModelRef mesh, const anim::Spark& spark) {
                                 add_particle(mesh, nozzle + to_vec3d(spark.offset), spark.spin,
                                              eye, spark.size);
                             });
        }
    }
}

} // namespace g2t::view
