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
