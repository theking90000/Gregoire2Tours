#include <g2t/anim/tween.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using namespace g2t::anim;
using g2t::testing::near;

TEST_CASE("a tween goes from start to end along its curve") {
    Tween<f32> tween{.from = 2.0f, .to = 4.0f, .duration = 2.0f, .ease = Ease::QuadIn};
    CHECK(tween.value() == 2.0f);

    tween.update(1.0f);
    CHECK(tween.progress() == doctest::Approx(0.5f));
    CHECK(tween.value() == doctest::Approx(2.5f)); // quad-in: a quarter of the way
    CHECK_FALSE(tween.finished());

    tween.update(5.0f);
    CHECK(tween.finished());
    CHECK(tween.value() == 4.0f);
}

TEST_CASE("a tween without duration is already at its end") {
    const Tween<Vec2> tween{.from = {1, 1}, .to = {3, 5}};
    CHECK(tween.finished());
    CHECK(tween.value() == Vec2{3, 5});
}

TEST_CASE("rotations are tweened along the shortest arc") {
    Tween<Quat> tween{.to = Quat::from_axis_angle(kUp, radians(90.0f)), .duration = 1.0f};
    tween.update(0.5f);
    CHECK(near(tween.value(), Quat::from_axis_angle(kUp, radians(45.0f))));
}
