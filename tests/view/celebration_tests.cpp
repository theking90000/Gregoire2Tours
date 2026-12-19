#include <g2t/core/math/scalar.hpp>
#include <g2t/view/celebration.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <cmath>

using namespace g2t;
using view::Cheer;

namespace {

constexpr const view::MenuStyle::Celebration& kStyle = view::kMenuStyle.celebration;

} // namespace

TEST_CASE("celebration: a swell grows, comes back with a small rebound, and ends") {
    const view::MenuStyle::Swell& swell = kStyle.over.land;
    CHECK(view::swell_of(swell, -0.1f) == 0.0f);
    CHECK(view::swell_of(swell, 0.0f) == 0.0f);
    CHECK(view::swell_of(swell, swell.rise * swell.duration) == doctest::Approx(swell.amount));
    // Back-out: under its rest a moment before it settles.
    bool rebounds = false;
    for (int step = 0; step < 100; ++step) {
        const f32 t =
            lerp(swell.rise * swell.duration, swell.duration, static_cast<f32>(step) / 100.0f);
        rebounds = rebounds || view::swell_of(swell, t) < 0.0f;
        CHECK(view::swell_of(swell, t) <= swell.amount + 1e-4f);
    }
    CHECK(rebounds);
    CHECK(view::swell_of(swell, swell.duration) == 0.0f);
}

TEST_CASE("celebration: a pop lands from its size to 1") {
    const view::MenuStyle::Pop& pop = kStyle.over.stars.pop;
    CHECK(view::pop_of(pop, -0.01f) == 0.0f);
    CHECK(view::pop_of(pop, 0.0f) == doctest::Approx(pop.from));
    CHECK(view::pop_of(pop, pop.duration) == doctest::Approx(1.0f));
    CHECK(view::pop_of(pop, 10.0f) == doctest::Approx(1.0f));
}

TEST_CASE("celebration: an arc, its ends and its top; colours mixed") {
    const Vec2 from{0.0f, 100.0f};
    const Vec2 to{200.0f, 50.0f};
    CHECK(view::arc_point(from, to, 0.0f, 60.0f).x == doctest::Approx(0.0f));
    CHECK(view::arc_point(from, to, 1.0f, 60.0f).y == doctest::Approx(50.0f));
    CHECK(view::arc_point(from, to, 0.5f, 60.0f).y < 50.0f); // above both ends
    CHECK(view::mix_rgb(0x000000, 0xFFFFFF, 0.5f) == 0x808080);
    CHECK(view::mix_rgb(0xFFD43B, 0x000000, 0.0f) == 0xFFD43Bu);
    CHECK(view::mix_rgb(0x102030, 0xFFFFFF, 2.0f) == 0xFFFFFFu);
}

TEST_CASE("celebration: the sparks are the gallery's (tools/ui/burst.mjs), flat on the screen") {
    // Numbers from burstSpark of tools/ui/burst.mjs with the charter's bursts.
    struct Reference {
        const view::MenuStyle::SparkBurst* burst;
        u64                                seed;
        u32                                index;
        f32                                since;
        f32                                x, y, size, life;
    };
    const Reference references[] = {
        {&kStyle.sparks.land, 37, 3, 0.1f, 5.505041f, 26.575458f, 12.627089f, 0.169368f},
        {&kStyle.sparks.chip, 41, 7, 0.25f, -4.662187f, -24.847322f, 7.020999f, 0.545802f},
        {&kStyle.sparks.star, 53, 0, 0.3f, 23.340049f, 3.510362f, 2.531711f, 0.847761f},
    };
    for (const Reference& r : references) {
        const anim::Spark spark =
            anim::burst_spark(view::spark_burst(*r.burst), r.seed, r.index, r.since)
                .value_or(anim::Spark{.offset = {}, .size = -1.0f});
        REQUIRE(spark.size >= 0.0f);
        CHECK(spark.offset.x == doctest::Approx(r.x).epsilon(1e-3));
        CHECK(spark.offset.y == doctest::Approx(r.y).epsilon(1e-3));
        CHECK(spark.offset.z == doctest::Approx(0.0f));
        CHECK(spark.size == doctest::Approx(r.size).epsilon(1e-3));
        CHECK(spark.life == doctest::Approx(r.life).epsilon(1e-3));
    }
}

TEST_CASE("celebration: at most the charter's sparks a frame, into the screen's batch, without "
          "allocating") {
    ui::Batch         batch;
    view::SparkBudget sparks;
    sparks.begin();
    sparks.draw(batch, 1.0f, kStyle.sparks.land, 37, {100.0f, 100.0f}, -0.1f, 1.0f);
    CHECK(sparks.drawn() == 0); // not yet
    sparks.draw(batch, 1.0f, kStyle.sparks.land, 37, {100.0f, 100.0f}, 0.05f, 1.0f);
    CHECK(sparks.drawn() == kStyle.sparks.land.count);
    CHECK(batch.quads().size() == kStyle.sparks.land.count);
    sparks.draw(batch, 1.0f, kStyle.sparks.land, 37, {100.0f, 100.0f}, 5.0f, 1.0f);
    CHECK(sparks.drawn() == kStyle.sparks.land.count); // over

    // Many at once: the budget holds.
    const usize before = testing::allocation_count();
    batch.clear();
    sparks.begin();
    for (u64 seed = 0; seed < 20; ++seed) {
        sparks.draw(batch, 1.0f, kStyle.sparks.chip, seed, {200.0f, 200.0f}, 0.05f, 1.0f);
    }
    CHECK(sparks.drawn() == kStyle.sparks.most);
    CHECK(batch.quads().size() == kStyle.sparks.most);
    CHECK(batch.dropped() == 0);
    CHECK(testing::allocation_count() == before);
}

TEST_CASE("celebration: the end's plan, everything at once within 3 s of the first count (the "
          "gallery's durations)") {
    const view::OverPlan plan = view::over_plan({
        .coins  = true,
        .record = true,
        .stars  = 3,
        .reward = true,
        .series = true,
    });
    // The fiche's numbers (C37, Interfaces « Durées »).
    CHECK(plan.tally == doctest::Approx(0.3f));
    CHECK(plan.land == doctest::Approx(1.2f));
    REQUIRE(plan.coins);
    CHECK(plan.coins.value_or(-1.0f) == doctest::Approx(1.264f).epsilon(0.002));
    REQUIRE(plan.record);
    CHECK(plan.record.value_or(-1.0f) == doctest::Approx(1.471f).epsilon(0.002));
    REQUIRE(plan.star_count == 3);
    CHECK(plan.stars.at(0) == doctest::Approx(1.758f).epsilon(0.002));
    CHECK(plan.stars.at(1) == doctest::Approx(1.862f).epsilon(0.002));
    CHECK(plan.stars.at(2) == doctest::Approx(1.965f).epsilon(0.002));
    REQUIRE(plan.reward);
    CHECK(plan.reward.value_or(-1.0f) == doctest::Approx(2.117f).epsilon(0.002));
    REQUIRE(plan.series);
    CHECK(plan.series.value_or(-1.0f) == doctest::Approx(2.38f).epsilon(0.002));
    CHECK(plan.series_lands().value_or(-1.0f) == doctest::Approx(2.95f).epsilon(0.002));
    CHECK(plan.end == doctest::Approx(kStyle.over.tally.delay + kStyle.over.budget));

    // A plain end: the score alone, not squeezed.
    const view::OverPlan plain = view::over_plan({});
    CHECK_FALSE(plain.coins);
    CHECK_FALSE(plain.series);
    CHECK(plain.end == doctest::Approx(plain.land + kStyle.over.land.duration));
    // Coins only: the gap after the landing, unsqueezed.
    const view::OverPlan coins = view::over_plan({.coins = true});
    CHECK(coins.coins.value_or(-1.0f) == doctest::Approx(coins.land + kStyle.over.coins.gap));
    CHECK(coins.coin_lands(0).value_or(-1.0f) ==
          doctest::Approx(coins.coins.value_or(-1.0f) + kStyle.over.coins.flight));
    CHECK_FALSE(coins.coin_lands(kStyle.over.coins.flying));
}

TEST_CASE("celebration: the end's sounds, each once as its time passes, the tally rising") {
    const view::OverPlan plan = view::over_plan({.coins = true, .stars = 2, .series = true});
    view::Cues           all;
    view::Cues           frames;
    plan.cues(-1.0f, 100.0f, all);
    for (int frame = 0; static_cast<f32>(frame) / 60.0f < plan.end + 0.1f; ++frame) {
        plan.cues(static_cast<f32>(frame) / 60.0f, static_cast<f32>(frame + 1) / 60.0f, frames);
    }
    const auto count = [](const view::Cues& cues, Cheer cheer) {
        usize n = 0;
        for (const view::Cue& cue : cues.view()) {
            n += cue.cheer == cheer ? 1u : 0u;
        }
        return n;
    };
    for (const view::Cues* cues : {&all, &frames}) {
        CHECK(count(*cues, Cheer::Tally) == kStyle.over.tally.ticks);
        CHECK(count(*cues, Cheer::Coin) == kStyle.over.coins.flying);
        CHECK(count(*cues, Cheer::Mission) == 2);
        CHECK(count(*cues, Cheer::Series) == 1);
        CHECK(count(*cues, Cheer::Record) == 0);
        CHECK(count(*cues, Cheer::Reward) == 0);
    }
    // The « tics » rise by the charter's semitones, an octave.
    f32 first = 0.0f;
    f32 last  = 0.0f;
    for (const view::Cue& cue : all.view()) {
        if (cue.cheer == Cheer::Tally) {
            first = first == 0.0f ? cue.pitch : first;
            last  = cue.pitch;
        }
    }
    CHECK(first == doctest::Approx(1.0f));
    CHECK(last == doctest::Approx(std::exp2(kStyle.over.tally.rise / 12.0f)));
    // A full list drops the rest.
    view::Cues full;
    for (usize i = 0; i < view::Cues::kCapacity + 5; ++i) {
        full.add(Cheer::Coin);
    }
    CHECK(full.view().size() == view::Cues::kCapacity);
}
