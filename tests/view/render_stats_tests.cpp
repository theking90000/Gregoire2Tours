#include <g2t/view/render_stats.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

using namespace g2t;

TEST_CASE("render stats sum up a period of frames") {
    view::RenderStatsLog log(1.0);
    const gfx::DrawStats draw{.submitted = 120, .culled = 20, .drawn = 100, .batches = 9};

    const usize                        before = g2t::testing::allocation_count();
    std::optional<view::RenderSummary> summary;
    for (int frame = 0; frame <= 60 && !summary; ++frame) {
        const gfx::RenderCounters render{
            .draw_calls = frame == 10 ? 30u : 10u,
            .instances  = 100,
            .triangles  = 50'000,
        };
        summary = log.record(draw, render, 1.0 / 60.0, frame / 60.0);
    }
    CHECK(g2t::testing::allocation_count() == before);

    REQUIRE(summary.has_value());
    const view::RenderSummary r = summary.value_or(view::RenderSummary{});
    CHECK(r.frames == 61);
    CHECK(r.fps == doctest::Approx(61.0));
    CHECK(r.frame_ms == doctest::Approx(1000.0 / 60.0));
    CHECK(r.draw_calls_max == 30);
    CHECK(r.draw_calls == doctest::Approx(10.0 + 20.0 / 61.0));
    CHECK(r.objects == doctest::Approx(100.0));
    CHECK(r.culled == doctest::Approx(20.0));
    CHECK(r.triangles_max == 50'000);

    // The next period starts afresh.
    CHECK_FALSE(log.record(draw, {}, 1.0 / 60.0, 1.5));
}

TEST_CASE("render stats keep live readings for an on-screen counter") {
    view::RenderStatsLog log(100.0);
    const gfx::DrawStats draw{};
    const auto           frame = [&](Seconds now, Seconds frame_time, u32 draw_calls = 12) {
        log.record(draw, {.draw_calls = draw_calls, .instances = 40, .triangles = 9'000},
                   frame_time, now);
    };

    const usize before = g2t::testing::allocation_count();
    // Second 0: 60 frames, one of them a 100 ms hitch.
    for (int i = 0; i < 60; ++i) {
        frame(i / 60.0, i == 30 ? 0.1 : 1.0 / 60.0);
    }
    CHECK(log.live().fps == 0.0); // no whole second yet
    CHECK(log.live().worst_ms == doctest::Approx(100.0));

    // Second 1: 30 frames; the fps is the previous second's.
    for (int i = 0; i < 30; ++i) {
        frame(1.0 + (i / 30.0), 1.0 / 30.0, 20);
    }
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(log.live().fps == 60.0);
    CHECK(log.live().worst_ms == doctest::Approx(100.0));
    CHECK(log.live().draw_calls == 20);
    CHECK(log.live().objects == 40);
    CHECK(log.live().triangles == 9'000);

    frame(2.0, 1.0 / 30.0);
    CHECK(log.live().fps == 30.0);

    // The hitch is forgotten once it is more than five whole seconds old.
    frame(5.5, 1.0 / 60.0);
    CHECK(log.live().worst_ms == doctest::Approx(100.0));
    frame(6.0, 1.0 / 60.0);
    CHECK(log.live().worst_ms == doctest::Approx(1000.0 / 30.0));
    frame(7.0, 1.0 / 60.0);
    CHECK(log.live().worst_ms == doctest::Approx(1000.0 / 30.0)); // second 2's
    frame(8.0, 1.0 / 60.0);
    CHECK(log.live().worst_ms == doctest::Approx(1000.0 / 60.0));
    CHECK(log.live().fps == 1.0); // second 7 had one frame
}
