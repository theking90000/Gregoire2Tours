#include <g2t/core/math.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using g2t::testing::near;

// ---------------------------------------------------------------- scalars

static_assert(clamp(5.0f, 0.0f, 1.0f) == 1.0f);
static_assert(clamp(-5.0f, 0.0f, 1.0f) == 0.0f);
static_assert(saturate(0.25f) == 0.25f);
static_assert(lerp(2.0f, 4.0f, 0.5f) == 3.0f);
static_assert(lerp(2.0f, 4.0f, 1.5f) == 5.0f, "lerp extrapolates");
static_assert(inverse_lerp(2.0f, 4.0f, 3.0f) == 0.5f);
static_assert(remap(5.0f, 0.0f, 10.0f, 100.0f, 200.0f) == 150.0f);
static_assert(smoothstep(0.0f, 1.0f, -1.0f) == 0.0f);
static_assert(smoothstep(0.0f, 1.0f, 0.5f) == 0.5f);
static_assert(smoothstep(0.0f, 1.0f, 2.0f) == 1.0f);

TEST_CASE("smoothstep eases in and out") {
    CHECK(smoothstep(0.0f, 1.0f, 0.1f) < 0.1f);
    CHECK(smoothstep(0.0f, 1.0f, 0.9f) > 0.9f);
    CHECK(smoothstep(10.0f, 20.0f, 15.0f) == doctest::Approx(0.5f));
}

TEST_CASE("degrees and radians convert both ways") {
    CHECK(radians(180.0f) == doctest::Approx(kPi));
    CHECK(degrees(kPi / 2.0f) == doctest::Approx(90.0f));
}

TEST_CASE("wrap_angle brings any angle into [-pi, pi)") {
    CHECK(near(wrap_angle(0.0f), 0.0f));
    CHECK(near(wrap_angle(kPi), -kPi));
    CHECK(near(wrap_angle(3.0f * kPi / 2.0f), -kPi / 2.0f));
    CHECK(near(wrap_angle(-3.0f * kPi / 2.0f), kPi / 2.0f));
    CHECK(near(wrap_angle(10.0f * kTau + 1.0f), 1.0f, 1e-4f));
}

TEST_CASE("angles interpolate along the shortest arc") {
    const f32 from = radians(170.0f);
    const f32 to   = radians(-170.0f);

    CHECK(near(angle_delta(from, to), radians(20.0f), 1e-5f));
    // Halfway is ±180°, not 0° as a naive lerp would give.
    CHECK(near(std::fabs(lerp_angle(from, to, 0.5f)), kPi, 1e-5f));
    CHECK(near(lerp_angle(from, to, 0.25f), radians(175.0f), 1e-5f));
}

// ---------------------------------------------------------------- vectors

static_assert(Vec3{1, 2, 3} + Vec3{1, 1, 1} == Vec3{2, 3, 4});
static_assert(Vec3{1, 2, 3} - Vec3{1, 1, 1} == Vec3{0, 1, 2});
static_assert(Vec3{1, 2, 3} * 2.0f == Vec3{2, 4, 6});
static_assert(2.0f * Vec2{1, 2} == Vec2{2, 4});
static_assert(Vec4{2, 4, 6, 8} / 2.0f == Vec4{1, 2, 3, 4});
static_assert(Vec3{1, 2, 3} * Vec3{2, 0, 1} == Vec3{2, 0, 3});
static_assert(-Vec2{1, -2} == Vec2{-1, 2});
static_assert(dot(Vec3{1, 2, 3}, Vec3{4, 5, 6}) == 32.0f);
static_assert(cross(kRight, kUp) == Vec3{0, 0, 1}, "right-handed");
static_assert(cross(kUp, kForward) == -kRight);
static_assert(lerp(Vec2{0, 0}, Vec2{2, 4}, 0.5f) == Vec2{1, 2});
static_assert(length_squared(Vec3{1, 2, 2}) == 9.0f);
static_assert(Vec3{} == Vec3{0, 0, 0});

TEST_CASE("compound assignment works on every vector") {
    Vec3 v{1, 2, 3};
    v += Vec3{1, 1, 1};
    v -= Vec3{0, 1, 0};
    v *= 2.0f;
    v /= 4.0f;
    CHECK(v == Vec3{1, 1, 2});
}

TEST_CASE("length, distance and normalize") {
    CHECK(length(Vec3{1, 2, 2}) == doctest::Approx(3.0f));
    CHECK(length(Vec2{3, 4}) == doctest::Approx(5.0f));
    CHECK(distance(Vec3{1, 1, 1}, Vec3{1, 4, 5}) == doctest::Approx(5.0f));
    CHECK(near(normalize(Vec3{0, 0, -7}), kForward));
    CHECK(length(normalize(Vec4{1, 2, 3, 4})) == doctest::Approx(1.0f));
    CHECK(normalize_or_zero(Vec3{}) == Vec3{});
}

// ---------------------------------------------------------------- quaternions

static_assert(Quat{} == Quat::identity());
static_assert(Quat::identity() * Vec3{1, 2, 3} == Vec3{1, 2, 3});
static_assert(conjugate(Quat{1, 2, 3, 4}) == Quat{-1, -2, -3, 4});

TEST_CASE("axis-angle rotations follow the right-hand rule") {
    const Quat quarter_turn_up = Quat::from_axis_angle(kUp, kPi / 2.0f);
    CHECK(near(quarter_turn_up * kForward, -kRight)); // yawing left
    CHECK(near(quarter_turn_up * kRight, kForward));
    CHECK(near(length(quarter_turn_up), 1.0f));
}

TEST_CASE("quaternion products compose rotations right to left") {
    const Quat yaw   = Quat::from_axis_angle(kUp, kPi / 2.0f);
    const Quat pitch = Quat::from_axis_angle(kRight, kPi / 2.0f);
    const Vec3 v{0.3f, -0.7f, 0.2f};

    CHECK(near((yaw * pitch) * v, yaw * (pitch * v)));
    CHECK(near(conjugate(yaw) * (yaw * v), v));
    CHECK(near(yaw * conjugate(yaw), Quat::identity()));
}

TEST_CASE("rotation_between turns one direction onto another, the shortest way") {
    const Vec3 to = normalize(Vec3{0.3f, -0.6f, 0.7f});
    CHECK(near(rotation_between(kForward, to) * kForward, to));
    CHECK(near(rotation_between(kUp, kUp), Quat::identity()));
    CHECK(near(rotation_between(kUp, -kUp) * kUp, -kUp)); // half a turn
    CHECK(near(rotation_between(kRight, -kRight) * kRight, -kRight));
    // The shortest way: what is at right angles to both stays put.
    CHECK(near(rotation_between(kForward, kRight) * kUp, kUp));
}

TEST_CASE("from_euler gives the plane's attitude") {
    const Vec3 nose  = kForward;
    const Vec3 wing  = kRight;
    const f32  angle = radians(30.0f);

    SUBCASE("positive pitch lifts the nose") {
        CHECK((Quat::from_euler({.pitch = angle}) * nose).y > 0.0f);
    }
    SUBCASE("positive yaw turns left") {
        CHECK((Quat::from_euler({.yaw = angle}) * nose).x < 0.0f);
    }
    SUBCASE("positive roll raises the right wing") {
        CHECK((Quat::from_euler({.roll = angle}) * wing).y > 0.0f);
    }
    SUBCASE("yaw, then pitch, then roll, around the plane's own axes") {
        const Euler e{.pitch = 0.4f, .yaw = 1.1f, .roll = -0.7f};
        const Quat  expected = Quat::from_axis_angle(kUp, e.yaw) *
                               Quat::from_axis_angle(kRight, e.pitch) *
                               Quat::from_axis_angle({0, 0, 1}, e.roll);
        CHECK(near(Quat::from_euler(e), expected));
        // Pitch happens after the yaw: the nose still points along the heading.
        const Vec3 heading = Quat::from_axis_angle(kUp, e.yaw) * nose;
        const Vec3 rotated = Quat::from_euler(e) * nose;
        CHECK(near(normalize(Vec3{rotated.x, 0, rotated.z}), heading));
    }
}

TEST_CASE("slerp moves at constant speed along the shortest arc") {
    const Quat from = Quat::identity();
    const Quat to   = Quat::from_axis_angle(kUp, radians(90.0f));

    CHECK(near(slerp(from, to, 0.0f), from));
    CHECK(near(slerp(from, to, 1.0f), to));
    CHECK(near(slerp(from, to, 0.5f), Quat::from_axis_angle(kUp, radians(45.0f))));
    CHECK(near(slerp(from, to, 0.25f), Quat::from_axis_angle(kUp, radians(22.5f))));

    SUBCASE("the opposite sign of the same rotation changes nothing") {
        const Quat negated{-to.x, -to.y, -to.z, -to.w};
        CHECK(near(slerp(from, negated, 0.5f), Quat::from_axis_angle(kUp, radians(45.0f))));
    }
    SUBCASE("nearly identical rotations stay stable") {
        const Quat close = Quat::from_axis_angle(kUp, 1e-4f);
        CHECK(near(length(slerp(from, close, 0.5f)), 1.0f));
        CHECK(near(slerp(from, close, 0.5f), Quat::from_axis_angle(kUp, 0.5e-4f)));
    }
}

TEST_CASE("angle_between measures the rotation from one attitude to another") {
    const Quat a = Quat::from_axis_angle(kRight, 0.3f);
    const Quat b = Quat::from_axis_angle(kRight, 1.0f);
    CHECK(angle_between(a, b) == doctest::Approx(0.7f));
    CHECK(angle_between(a, a) == doctest::Approx(0.0f));
}

// ---------------------------------------------------------------- matrices

static_assert(Mat4::identity() * Vec4{1, 2, 3, 1} == Vec4{1, 2, 3, 1});
static_assert(transform_point(Mat4::translation({1, 2, 3}), {1, 1, 1}) == Vec3{2, 3, 4});
static_assert(transform_vector(Mat4::translation({1, 2, 3}), {1, 1, 1}) == Vec3{1, 1, 1});
static_assert(transform_point(Mat4::scale({2, 3, 4}), {1, 1, 1}) == Vec3{2, 3, 4});
static_assert(Mat4::translation({1, 2, 3})[3] == Vec4{1, 2, 3, 1}, "column-major");
static_assert(transpose(transpose(Mat4::translation({1, 2, 3}))) == Mat4::translation({1, 2, 3}));
static_assert(Mat4::rotation(Quat::identity()) == Mat4::identity());

TEST_CASE("matrix products apply the right-hand matrix first") {
    const Mat4 move_then_scale = Mat4::scale({2, 2, 2}) * Mat4::translation({1, 0, 0});
    CHECK(near(transform_point(move_then_scale, {}), Vec3{2, 0, 0}));
}

TEST_CASE("rotation matrices agree with quaternions") {
    const Quat q = Quat::from_euler({.pitch = 0.4f, .yaw = 1.1f, .roll = -0.7f});
    const Vec3 v{0.3f, -0.7f, 0.2f};
    CHECK(near(transform_vector(Mat4::rotation(q), v), q * v));
}

TEST_CASE("look_at puts the target straight ahead, down -Z") {
    const Vec3 eye{0, 5, 10};
    const Vec3 target{0, 5, 0};
    const Mat4 view = Mat4::look_at(eye, target);

    CHECK(near(transform_point(view, eye), Vec3{}));
    CHECK(near(transform_point(view, target), Vec3{0, 0, -10}));
    CHECK(near(transform_point(view, Vec3{0, 6, 10}), Vec3{0, 1, 0})); // up stays up
    CHECK(near(transform_point(view, Vec3{1, 5, 10}), Vec3{1, 0, 0})); // right stays right
}

TEST_CASE("perspective maps the near and far planes to the clip depth range") {
    const f32 z_near = 0.5f;
    const f32 z_far  = 100.0f;

    const auto ndc_depth = [&](ClipDepth depth, f32 view_z) {
        const Mat4 projection =
            Mat4::perspective(radians(60.0f), 16.0f / 9.0f, z_near, z_far, depth);
        const Vec4 clip = projection * Vec4{0, 0, view_z, 1};
        return clip.z / clip.w;
    };

    CHECK(ndc_depth(ClipDepth::ZeroToOne, -z_near) == doctest::Approx(0.0f));
    CHECK(ndc_depth(ClipDepth::ZeroToOne, -z_far) == doctest::Approx(1.0f));
    CHECK(ndc_depth(ClipDepth::MinusOneToOne, -z_near) == doctest::Approx(-1.0f));
    CHECK(ndc_depth(ClipDepth::MinusOneToOne, -z_far) == doctest::Approx(1.0f));

    SUBCASE("the edge of the field of view lands on the edge of the screen") {
        const Mat4 projection =
            Mat4::perspective(radians(90.0f), 2.0f, z_near, z_far, ClipDepth::ZeroToOne);
        const Vec4 top   = projection * Vec4{0, 10, -10, 1};
        const Vec4 right = projection * Vec4{20, 0, -10, 1};
        CHECK(top.y / top.w == doctest::Approx(1.0f));
        CHECK(right.x / right.w == doctest::Approx(1.0f));
    }
}

// ---------------------------------------------------------------- rect

static_assert(kUnitRect.size() == Vec2{1.0f, 1.0f});
static_assert(kUnitRect.center() == Vec2{0.5f, 0.5f});
static_assert(inflated(Rect{.min = {10, 20}, .max = {30, 40}}, 5) ==
              Rect{.min = {5, 15}, .max = {35, 45}});
static_assert(inflated(Rect{.min = {10, 20}, .max = {30, 40}}, -5) ==
              Rect{.min = {15, 25}, .max = {25, 35}});

TEST_CASE("rect contains its edges and nothing outside") {
    const Rect rect{.min = {0.25f, 0.5f}, .max = {0.75f, 1.0f}};
    CHECK(rect.contains({0.25f, 0.5f}));
    CHECK(rect.contains({0.75f, 1.0f}));
    CHECK(rect.contains(rect.center()));
    CHECK_FALSE(rect.contains({0.2f, 0.75f}));
    CHECK_FALSE(rect.contains({0.5f, 0.4f}));
}

// ---------------------------------------------------------------- boxes

static_assert(min(Vec3{1, 5, -2}, Vec3{3, 2, -1}) == Vec3{1, 2, -2});
static_assert(max(Vec3{1, 5, -2}, Vec3{3, 2, -1}) == Vec3{3, 5, -1});
static_assert(kEmptyBox.is_empty());
static_assert(enclose(kEmptyBox, Vec3{1, 2, 3}) == Box{.min = {1, 2, 3}, .max = {1, 2, 3}},
              "a first point gives a box of that point");
static_assert(!enclose(kEmptyBox, Vec3{1, 2, 3}).is_empty());

TEST_CASE("box: enclosing points and boxes") {
    Box box = kEmptyBox;
    for (const Vec3 point : {Vec3{1, 0, -4}, Vec3{-2, 3, 0}, Vec3{0, 1, 2}}) {
        box = enclose(box, point);
    }
    CHECK(box == Box{.min = {-2, 0, -4}, .max = {1, 3, 2}});
    CHECK(near(box.size(), Vec3{3, 3, 6}));
    CHECK(near(box.center(), Vec3{-0.5f, 1.5f, -1.0f}));
    CHECK(near(box.half_extents(), Vec3{1.5f, 1.5f, 3.0f}));
    CHECK(box.contains({0, 0, 0}));
    CHECK(box.contains(box.max));
    CHECK_FALSE(box.contains({0, 4, 0}));

    const Box other{.min = {0, -1, 0}, .max = {5, 0, 0}};
    CHECK(enclose(box, other) == Box{.min = {-2, -1, -4}, .max = {5, 3, 2}});
    CHECK(enclose(kEmptyBox, other) == other);
}

TEST_CASE("Mat4::orthographic maps its box to clip space, in both depth conventions") {
    for (const ClipDepth depth : {ClipDepth::ZeroToOne, ClipDepth::MinusOneToOne}) {
        const Mat4 m       = Mat4::orthographic(-10.0f, 30.0f, -5.0f, 15.0f, 2.0f, 102.0f, depth);
        const f32  near_z  = depth == ClipDepth::ZeroToOne ? 0.0f : -1.0f;
        const Vec3 corner0 = transform_point(m, {-10.0f, -5.0f, -2.0f});
        const Vec3 corner1 = transform_point(m, {30.0f, 15.0f, -102.0f});
        CHECK(near(corner0, Vec3{-1.0f, -1.0f, near_z}));
        CHECK(near(corner1, Vec3{1.0f, 1.0f, 1.0f}));
        // Parallel: no perspective divide.
        CHECK(near((m * Vec4{10.0f, 5.0f, -52.0f, 1.0f}).w, 1.0f));
    }
}
