#include <g2t/anim/timeline.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/approx.hpp>

using namespace g2t;
using namespace g2t::anim;
using g2t::testing::allocation_count;
using g2t::testing::near;

TEST_CASE("steps of a track play in sequence") {
    Timeline         timeline;
    const Track<f32> track = timeline.add(0.0f);
    timeline.tween(track, 1.0f, 1.0f);
    timeline.tween(track, 3.0f, 1.0f);
    CHECK(timeline.remaining(track) == doctest::Approx(2.0f));

    timeline.update(0.5f);
    CHECK(timeline.value(track) == doctest::Approx(0.5f));
    timeline.update(1.0f);
    CHECK(timeline.value(track) == doctest::Approx(2.0f)); // halfway through the second
    timeline.update(1.0f);
    CHECK(timeline.value(track) == 3.0f);
    CHECK_FALSE(timeline.is_playing(track));
}

TEST_CASE("time left over at the end of a step carries into the next") {
    Timeline   one_frame;
    Timeline   many_frames;
    const auto queue = [](Timeline& timeline) {
        const Track<Vec2> track = timeline.add(Vec2{});
        timeline.tween(track, Vec2{1, 2}, 0.3f, Ease::CubicOut);
        timeline.wait(track, 0.2f);
        timeline.tween(track, Vec2{-1, 0}, 0.5f, Ease::SineInOut);
        return track;
    };
    const Track<Vec2> a = queue(one_frame);
    const Track<Vec2> b = queue(many_frames);

    one_frame.update(0.85f);
    for (int frame = 0; frame < 85; ++frame) {
        many_frames.update(0.01f);
    }
    CHECK(near(one_frame.value(a), many_frames.value(b), 1e-4f));
}

TEST_CASE("a wait delays what follows") {
    Timeline         timeline;
    const Track<f32> track = timeline.add(5.0f);
    timeline.wait(track, 1.0f);
    timeline.tween(track, 6.0f, 1.0f);

    timeline.update(0.9f);
    CHECK(timeline.value(track) == 5.0f);
    timeline.update(0.6f);
    CHECK(timeline.value(track) == doctest::Approx(5.5f));
}

TEST_CASE("tracks play in parallel, and wait_for chains them") {
    Timeline          timeline;
    const Track<f32>  title   = timeline.add(0.0f);
    const Track<Vec3> buttons = timeline.add(Vec3{0, -1, 0});

    timeline.tween(title, 1.0f, 0.5f);
    timeline.wait(title, 0.25f);
    timeline.wait_for(buttons, title);
    timeline.tween(buttons, Vec3{}, 1.0f);

    timeline.update(0.25f);
    CHECK(timeline.value(title) == doctest::Approx(0.5f));
    CHECK(timeline.value(buttons) == Vec3{0, -1, 0}); // still waiting

    timeline.update(1.0f); // the title is done at 0.75 s
    CHECK(timeline.value(title) == 1.0f);
    CHECK(near(timeline.value(buttons), Vec3{0, -0.5f, 0}));
}

TEST_CASE("a new tween starts from wherever the value is") {
    Timeline         timeline;
    const Track<f32> track = timeline.add(0.0f);
    timeline.tween(track, 10.0f, 1.0f);
    timeline.update(0.5f);

    timeline.cancel(track); // interrupted halfway...
    CHECK(timeline.value(track) == doctest::Approx(5.0f));
    CHECK_FALSE(timeline.is_playing(track));

    timeline.tween(track, 0.0f, 1.0f); // ...and sent back from there
    timeline.update(0.5f);
    CHECK(timeline.value(track) == doctest::Approx(2.5f));
}

TEST_CASE("set cancels and jumps") {
    Timeline          timeline;
    const Track<Vec4> color = timeline.add(Vec4{1, 1, 1, 1});
    timeline.tween(color, Vec4{1, 0, 0, 1}, 1.0f);
    timeline.update(0.5f);

    timeline.set(color, Vec4{0, 0, 1, 1});
    timeline.update(1.0f);
    CHECK(timeline.value(color) == Vec4{0, 0, 1, 1});
}

TEST_CASE("rotation tracks slerp") {
    Timeline          timeline;
    const Track<Quat> attitude = timeline.add(Quat::identity());
    timeline.tween(attitude, Quat::from_axis_angle(kForward, radians(60.0f)), 1.0f);
    timeline.update(0.5f);
    CHECK(near(timeline.value(attitude), Quat::from_axis_angle(kForward, radians(30.0f))));
}

TEST_CASE("removed tracks leave stale handles that do nothing") {
    Timeline         timeline({.tracks = 1, .steps = 4});
    const Track<f32> old = timeline.add(7.0f);
    timeline.remove(old);
    CHECK_FALSE(timeline.contains(old));
    CHECK(timeline.value(old) == 0.0f);

    // The slot is reused; the old handle must not reach the new track.
    const Track<f32> reused = timeline.add(3.0f);
    REQUIRE(reused);
    CHECK_FALSE(timeline.tween(old, 100.0f, 1.0f));
    timeline.set(old, 100.0f);
    timeline.remove(old);
    CHECK(timeline.contains(reused));
    CHECK(timeline.value(reused) == 3.0f);
}

TEST_CASE("a full timeline refuses politely") {
    Timeline timeline({.tracks = 2, .steps = 2});

    SUBCASE("tracks") {
        CHECK(timeline.add(0.0f));
        CHECK(timeline.add(0.0f));
        const Track<f32> overflow = timeline.add(0.0f);
        CHECK_FALSE(overflow);
        CHECK_FALSE(timeline.tween(overflow, 1.0f, 1.0f));
        CHECK(timeline.value(overflow) == 0.0f);
    }
    SUBCASE("steps, which come back once played") {
        const Track<f32> track = timeline.add(0.0f);
        CHECK(timeline.tween(track, 1.0f, 1.0f));
        CHECK(timeline.wait(track, 1.0f));
        CHECK_FALSE(timeline.tween(track, 2.0f, 1.0f));

        timeline.update(1.5f); // the first step is done and freed
        CHECK(timeline.tween(track, 2.0f, 1.0f));
        timeline.update(1.5f);
        CHECK(timeline.value(track) == 2.0f);
    }
}

TEST_CASE("a timeline allocates only when it is built") {
    const usize at_start = allocation_count();
    Timeline    timeline({.tracks = 8, .steps = 32});
    REQUIRE(allocation_count() > at_start); // the counter does see allocations

    const usize before = allocation_count();
    for (int round = 0; round < 50; ++round) {
        const Track<f32>  scale = timeline.add(1.0f);
        const Track<Vec3> slide = timeline.add(Vec3{});
        const Track<Quat> spin  = timeline.add(Quat{});
        timeline.tween(scale, 1.3f, 0.1f, Ease::BackOut);
        timeline.tween(scale, 1.0f, 0.2f);
        timeline.wait_for(slide, scale);
        timeline.tween(slide, Vec3{1, 2, 3}, 0.3f, Ease::ElasticOut);
        timeline.tween(spin, Quat::from_axis_angle(kUp, 1.0f), 0.4f);
        for (int frame = 0; frame < 20; ++frame) {
            timeline.update(1.0f / 60.0f);
        }
        timeline.cancel(spin);
        timeline.remove(scale);
        timeline.remove(slide);
        timeline.remove(spin);
    }
    CHECK(allocation_count() == before);
}
