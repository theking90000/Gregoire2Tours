#pragma once

#include <g2t/anim/burst.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/view/model_cache.hpp>

#include <algorithm>
#include <array>
#include <span>

namespace g2t::view {

// What a burst's particles are drawn with (C18): a mesh per look
// (anim::burst_looks: variants × stages; there is no colour per copy, so a
// colour is a mesh), and how much of its colour each gives off, unlit
// (gfx::SceneRenderer's glow: fire, sparks). A look without a mesh is not
// drawn.
struct ParticleMeshes {
    static constexpr u32 kMaxLooks = 8;

    std::array<ModelRef, kMaxLooks> looks{};
    std::array<f32, kMaxLooks>      glow{};
    u32                             count = 0;
};

// A kind of burst: how its particles move, what they look like.
struct ParticleEffect {
    anim::BurstSettings burst;
    ParticleMeshes      meshes;
};

// The particles of a frame within a budget (C18, decision 10): a few
// hundred at most, the rest dropped and counted (a growing count is
// logged, as gfx::DrawList does), never silent. Nothing is kept per
// particle: each is computed from its burst's instant and seed
// (anim::burst_spark). Bursts that have no instant of their own to read (a
// bump, a puff: C18 T5) are emitted into a ring in fixed memory; those that
// have one (a coin taken, the crash) are drawn straight from it.
//
//     particles.begin();
//     particles.burst(effect, seed, since, [&](ModelRef mesh, const anim::Spark& spark) {
//         add(mesh, origin + to_vec3d(spark.offset), spark.spin, spark.size);
//     });
//     particles.draw_emitted(now, effects, x, [&](ModelRef mesh, Vec3d origin, const anim::Spark&)
//     {…}); particles.finish();
//
// The draw lists batch the copies by mesh: one draw call per look in view.
class Particles {
public:
    static constexpr u32   kBudget     = 384;
    static constexpr usize kMaxEmitted = 16;

    struct Emission {
        u32   effect = 0; // into the effects given to draw_emitted()
        Vec3d origin{};
        Vec3  normal{0.0f, 0.0f, 1.0f}; // replaces the effect's
        bool  relative_x = false;       // origin.x is relative to the moving craft
    };

    struct Stats {
        u32 drawn   = 0; // this frame
        u32 dropped = 0; // this frame, over the budget
    };

    explicit Particles(u32 budget = kBudget) noexcept : budget_(budget) {}

    // A new frame: nothing drawn yet.
    void begin() noexcept { stats_ = {}; }

    // Each live particle of `effect`'s burst `since` seconds old, within
    // the budget: draw(ModelRef, const anim::Spark&).
    template <typename Draw>
    void burst(const ParticleEffect& effect, u64 seed, f32 since, const Draw& draw) noexcept {
        const anim::BurstSettings& settings = effect.burst;
        if (since < 0.0f || since >= anim::burst_duration(settings)) {
            return;
        }
        for (u32 i = 0; i < settings.count; ++i) {
            const auto spark = anim::burst_spark(settings, seed, i, since);
            if (!spark || spark->look >= effect.meshes.count) {
                continue;
            }
            const ModelRef& mesh = effect.meshes.looks.at(spark->look);
            if (mesh.mesh == gfx::kNoMesh) {
                continue;
            }
            if (stats_.drawn >= budget_) {
                ++stats_.dropped;
                continue;
            }
            ++stats_.drawn;
            draw(mesh, *spark);
        }
    }

    // A burst of `effects[emission.effect]` from `start` on.
    void emit(const Emission& emission, Seconds start, u64 seed) noexcept {
        emitted_.add(emission, start, seed);
    }

    // Forgets every emitted burst (a new game).
    void clear() noexcept { emitted_.clear(); }

    // The live particles of the emitted bursts at `now`:
    // draw(ModelRef, Vec3d origin, const anim::Spark&).
    template <typename Draw>
    void draw_emitted(Seconds now, std::span<const ParticleEffect> effects, f64 craft_x,
                      const Draw& draw) noexcept {
        Seconds longest = 0.0;
        for (const ParticleEffect& effect : effects) {
            longest = std::max(longest, static_cast<Seconds>(anim::burst_duration(effect.burst)));
        }
        emitted_.for_each_alive(now, longest, [&](const Emitted::Entry& entry) {
            if (entry.where.effect >= effects.size()) {
                return;
            }
            ParticleEffect effect = effects[entry.where.effect];
            effect.burst.normal   = entry.where.normal;
            Vec3d origin          = entry.where.origin;
            if (entry.where.relative_x) {
                origin.x += craft_x;
            }
            burst(effect, entry.seed, static_cast<f32>(now - entry.start),
                  [&](ModelRef mesh, const anim::Spark& spark) { draw(mesh, origin, spark); });
        });
    }

    // The frame is over: a growing number of drops is logged.
    void finish() noexcept;

    [[nodiscard]] const Stats& stats() const noexcept { return stats_; }
    [[nodiscard]] u32          budget() const noexcept { return budget_; }
    // A new budget (C20 T3: the quality profile), from the next frame.
    void set_budget(u32 budget) noexcept { budget_ = budget; }

private:
    using Emitted = anim::BurstRing<Emission, kMaxEmitted>;

    u32     budget_;
    Stats   stats_;
    u32     worst_dropped_ = 0;
    Emitted emitted_;
};

} // namespace g2t::view
