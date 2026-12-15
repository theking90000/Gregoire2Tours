#include <g2t/view/perf_recording.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <string_view>

using namespace g2t;

namespace {

// 100 frames: 90 at 16 ms, 10 at 40 ms; the slow ones while moving.
void record_game(view::PerfRecording& recording) {
    recording.start();
    for (int i = 0; i < 100; ++i) {
        const bool slow = i % 10 == 9;
        recording.add({
            .interval_ms = slow ? 40.0f : 16.0f,
            .work_ms     = static_cast<f32>(i % 10),
            .moving      = slow || i < 10,
            .touching    = i < 20,
        });
    }
}

} // namespace

TEST_CASE("a recorded game sums up its frame times, without allocating") {
    view::PerfRecording recording;
    const usize         before = g2t::testing::allocation_count();
    record_game(recording);
    const view::PerfReport report = recording.finish();
    CHECK(g2t::testing::allocation_count() == before);
    CHECK_FALSE(recording.recording());

    CHECK(report.all.frames == 100);
    CHECK(report.duration == doctest::Approx((90 * 16.0 + 10 * 40.0) / 1000.0));
    CHECK(report.all.fps == doctest::Approx(100.0 / report.duration));
    CHECK(report.all.p50_ms == doctest::Approx(16.0));
    CHECK(report.all.p95_ms == doctest::Approx(40.0));
    CHECK(report.all.worst_ms == doctest::Approx(40.0));
    CHECK(report.all.slow == 10);
    CHECK(report.all.slow_share == doctest::Approx(0.1));
    CHECK(report.work_worst_ms == doctest::Approx(9.0));
    CHECK(report.work_p50_ms == doctest::Approx(4.0));

    // The moves' frames and the others apart.
    CHECK(report.moving.frames == 19); // 10 slow, and the 9 first fast frames
    CHECK(report.moving.slow == 10);
    CHECK(report.steady.frames == 81);
    CHECK(report.steady.slow == 0);
    CHECK(report.steady.worst_ms == doctest::Approx(16.0));
    CHECK(report.touching.frames == 20);
    CHECK(report.touching.slow == 2);

    // The worst frames, the longest first, with their time.
    REQUIRE(report.worst_count == 5);
    CHECK(report.worst.at(0).interval_ms == doctest::Approx(40.0));
    CHECK(report.worst.at(0).at == doctest::Approx((9 * 16.0 + 40.0) / 1000.0));
    CHECK(report.worst.at(0).moving);
}

TEST_CASE("a recording leaves out paused frames and gaps, and stops when full") {
    view::PerfRecording recording;
    recording.add({.interval_ms = 16.0f}); // not started: ignored
    recording.start();
    recording.add({.interval_ms = 16.0f});
    recording.add({.interval_ms = 16.0f}, true); // paused
    recording.add({.interval_ms = 30'000.0f});   // a hidden tab
    view::PerfReport report = recording.finish();
    CHECK(report.all.frames == 1);
    CHECK(report.skipped == 2);
    CHECK_FALSE(report.full);

    recording.start(); // the next game starts afresh
    for (usize i = 0; i <= view::PerfRecording::kCapacity; ++i) {
        recording.add({.interval_ms = 16.0f});
    }
    report = recording.finish();
    CHECK(report.full);
    CHECK(report.all.frames == view::PerfRecording::kCapacity);
    CHECK(report.skipped == 0);
}

TEST_CASE("the report fits a phone's width and says what breaks the budget") {
    view::PerfRecording recording;
    record_game(recording);
    const view::PerfReport report = recording.finish();
    view::PerfContext      context{
        .backend         = "WebGL2 / GLES3",
        .quality         = "medium",
        .memory_used     = 52u << 20u,
        .memory_reserved = 96u << 20u,
        .title           = 2.4,
    };

    const view::PerfLines lines = view::format_report(report, context, recording.budget());
    REQUIRE(lines.count == 11);
    for (const view::TextLine& line : lines.view()) {
        CHECK(line.view().size() <= 32);
    }
    CHECK(lines.view()[0].view() == "game 2s  WebGL2 / GLES3 medium");
    CHECK(lines.view()[1].view() == "fps 54.3  >20ms 10.0% (10)");
    CHECK(lines.view()[7].view() == "touch 54.3 fps >20ms 10.0%");
    CHECK(lines.view()[8].view() == "mem 52/96 MB");
    CHECK(lines.view()[9].view() == "title 2.4 s");
    CHECK(lines.view()[10].view() == "budget over: fps slow (short)");

    const view::BudgetCheck check = view::check_budget(report, context, recording.budget());
    CHECK_FALSE(check.met());
    CHECK_FALSE(check.fps);
    CHECK_FALSE(check.slow);
    CHECK(check.title);
    CHECK_FALSE(check.long_enough);

    // A smooth 3-minute game meets it.
    recording.start();
    for (int i = 0; i < 60 * 181; ++i) {
        recording.add({.interval_ms = 1000.0f / 60.0f});
    }
    const view::PerfReport smooth = recording.finish();
    CHECK(view::check_budget(smooth, context, recording.budget()).met());
    context.title = 3.5;
    CHECK_FALSE(view::check_budget(smooth, context, recording.budget()).title);
    // Natively: the peak resident size.
    context.memory_reserved            = 0;
    context.memory_peak                = true;
    const view::PerfLines smooth_lines = view::format_report(smooth, context, recording.budget());
    CHECK(smooth_lines.view()[8].view() == "mem peak 52 MB");
    CHECK(smooth_lines.view()[5].view() == "moves -"); // no frame of that kind
}
