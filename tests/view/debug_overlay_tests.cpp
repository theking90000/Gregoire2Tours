#include <g2t/view/debug_overlay.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

using namespace g2t;

TEST_CASE("debug overlay: the performance counter's lines") {
    const usize          before = g2t::testing::allocation_count();
    const view::PerfText smooth = view::format_perf(
        {.fps = 60.0, .worst_ms = 18.34, .draw_calls = 12, .objects = 80, .triangles = 45'230});
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(smooth.timing_line() == "60 fps  worst 18.3 ms");
    CHECK(smooth.load_line() == "12 draws  45.2k tris");
    CHECK_FALSE(smooth.hitch);

    const view::PerfText hitch = view::format_perf({.fps = 58.0, .worst_ms = 120.0});
    CHECK(hitch.hitch);

    // Absurd numbers are cut, never written past the line.
    const view::PerfText huge = view::format_perf({.fps = 1e30, .worst_ms = 1e30});
    CHECK(huge.timing_line().size() == view::PerfText::kLineSize);
}

TEST_CASE("debug overlay: about 12 points a glyph, in whole pixels") {
    CHECK(view::debug_text_scale(1.0f) == 2.0f); // 16 px
    CHECK(view::debug_text_scale(2.0f) == 3.0f); // Retina, a phone capped at 2: 24 px
    CHECK(view::debug_text_scale(3.0f) == 5.0f); // 40 px
    CHECK(view::debug_text_scale(0.25f) == 1.0f);
}

TEST_CASE("debug overlay: a formatted line, cut when too long") {
    CHECK(view::text_line("touch {:.0f}/{:.0f} ms", 4.2, 12.0).view() == "touch 4/12 ms");
    CHECK(view::text_line("{:>60}", "x").view().size() == view::TextLine::kSize);
}
