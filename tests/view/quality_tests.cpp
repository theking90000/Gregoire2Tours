#include <g2t/view/quality.hpp>

#include <doctest/doctest.h>

using namespace g2t;

namespace {

// `seconds` of frames at `ms` each; the drops it gave.
int play(view::QualityWatch& watch, f64 seconds, f64 ms, bool counted = true) {
    int        drops  = 0;
    const auto frames = static_cast<int>(seconds * 1000.0 / ms);
    for (int i = 0; i < frames; ++i) {
        if (watch.add(ms, counted)) {
            ++drops;
        }
    }
    return drops;
}

} // namespace

TEST_CASE("quality profiles get cheaper step by step") {
    const view::QualityProfile high   = view::quality_profile(view::Quality::High);
    const view::QualityProfile medium = view::quality_profile(view::Quality::Medium);
    const view::QualityProfile low    = view::quality_profile(view::Quality::Low);
    // High is the game as it was.
    CHECK(high.max_pixel_ratio == doctest::Approx(2.0f));
    CHECK(high.shadows.map_size == 2048);
    CHECK(high.particles == 384);
    CHECK(medium.max_pixel_ratio < high.max_pixel_ratio);
    CHECK(medium.shadows.map_size < high.shadows.map_size);
    CHECK(medium.particles < high.particles);
    CHECK(low.max_pixel_ratio < medium.max_pixel_ratio);
    CHECK(low.shadows.map_size == 0);
    CHECK(low.shadows.blob);
    CHECK(low.particles < medium.particles);

    CHECK(view::lower(view::Quality::High) == view::Quality::Medium);
    CHECK(view::lower(view::Quality::Medium) == view::Quality::Low);
    CHECK(view::lower(view::Quality::Low) == view::Quality::Low);
    for (const view::Quality q : {view::Quality::Low, view::Quality::Medium, view::Quality::High}) {
        CHECK(view::parse_quality(view::name(q)) == q);
    }
    CHECK_FALSE(view::parse_quality("ultra"));
}

TEST_CASE("the start-up quality is high unless the device says it is small") {
    CHECK(view::choose_quality({}) == view::Quality::High); // nothing known
    CHECK(view::choose_quality({.cores = 6, .memory_gb = 8.0f}) == view::Quality::High);
    CHECK(view::choose_quality({.cores = 4}) == view::Quality::High);
    CHECK(view::choose_quality({.cores = 2}) == view::Quality::Medium);
    CHECK(view::choose_quality({.cores = 8, .memory_gb = 2.0f}) == view::Quality::Medium);
}

TEST_CASE("quality drops one step when most frames are slow for a long time") {
    view::QualityWatch watch(view::Quality::High);
    // Smooth, with a hitch now and then: nothing.
    CHECK(play(watch, 30.0, 16.7) == 0);
    for (int i = 0; i < 50; ++i) {
        CHECK_FALSE(watch.add(60.0, true));
    }
    CHECK(play(watch, 10.0, 16.7) == 0);
    CHECK(watch.quality() == view::Quality::High);

    // Slow for a long while: one step per window, down to Low, no further.
    CHECK(play(watch, 12.0, 33.3) == 1);
    CHECK(watch.quality() == view::Quality::Medium);
    CHECK(play(watch, 60.0, 33.3) == 1);
    CHECK(watch.quality() == view::Quality::Low);
}

TEST_CASE("touches, pauses and gaps never lower the quality") {
    view::QualityWatch watch(view::Quality::High);
    // 45 ms frames while a finger is on the screen (an iPhone, C20 T2b).
    CHECK(play(watch, 60.0, 45.0, false) == 0);
    // A hidden tab.
    for (int i = 0; i < 20; ++i) {
        CHECK_FALSE(watch.add(5'000.0, true));
    }
    // Touch-heavy seconds mixed with smooth play.
    for (int second = 0; second < 60; ++second) {
        play(watch, 0.5, 45.0, false);
        play(watch, 0.5, 16.7, true);
    }
    CHECK(watch.quality() == view::Quality::High);
}

namespace {

// `seconds` of slow frames (40 ms) in play; the drops the policy gave.
int struggle(view::QualityPolicy& policy, f64 seconds) {
    int        drops  = 0;
    const auto frames = static_cast<int>(seconds * 1000.0 / 40.0);
    for (int i = 0; i < frames; ++i) {
        if (policy.add(40.0, true)) {
            ++drops;
        }
    }
    return drops;
}

} // namespace

TEST_CASE("quality choice (C32): Auto is the device's choice and drops when frames stay slow") {
    view::QualityPolicy policy{view::Quality::High, std::nullopt};
    CHECK(policy.choice() == view::QualityChoice::Auto);
    CHECK(policy.quality() == view::Quality::High);
    CHECK(policy.watched());
    CHECK_FALSE(policy.forced());
    CHECK(struggle(policy, 11.0) == 1);
    CHECK(policy.quality() == view::Quality::Medium);
    CHECK_FALSE(policy.choose(view::QualityChoice::Auto)); // the same: nothing changes
    CHECK(policy.quality() == view::Quality::Medium);
}

TEST_CASE("quality choice (C32): a profile chosen is kept, never lowered; Auto again starts over") {
    view::QualityPolicy policy{view::Quality::Medium, std::nullopt, view::QualityChoice::High};
    CHECK(policy.quality() == view::Quality::High);
    CHECK_FALSE(policy.watched());
    CHECK(struggle(policy, 60.0) == 0);
    CHECK(policy.quality() == view::Quality::High);

    CHECK(policy.choose(view::QualityChoice::Low) == view::Quality::Low);
    CHECK(policy.choose(view::QualityChoice::Medium) == view::Quality::Medium);
    // Auto: the device's choice (Medium here, as now: no change to apply), watched again.
    CHECK_FALSE(policy.choose(view::QualityChoice::Auto).has_value());
    CHECK(policy.quality() == view::Quality::Medium);
    CHECK(policy.watched());
    CHECK(struggle(policy, 11.0) == 1);
    CHECK(policy.quality() == view::Quality::Low);
    // A choice after a drop applies at once.
    CHECK(policy.choose(view::QualityChoice::High) == view::Quality::High);
    CHECK_FALSE(view::chosen_quality(view::QualityChoice::Auto).has_value());
    CHECK(view::chosen_quality(view::QualityChoice::Medium) == view::Quality::Medium);
}

TEST_CASE("quality choice (C32): the launch option wins over the choice, never drops") {
    view::QualityPolicy policy{view::Quality::High, view::Quality::Low, view::QualityChoice::High};
    CHECK(policy.forced());
    CHECK(policy.quality() == view::Quality::Low);
    CHECK_FALSE(policy.watched());
    CHECK_FALSE(policy.choose(view::QualityChoice::Auto).has_value());
    CHECK(policy.choice() == view::QualityChoice::Auto); // kept, for the save
    CHECK(policy.quality() == view::Quality::Low);
    CHECK(struggle(policy, 30.0) == 0);
}
