#include <g2t/view/plane_attitude.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using sim::Command;

namespace {

constexpr Vec3 kNose{0.0f, 0.0f, 1.0f};     // models face +z
constexpr Vec3 kLeftWing{1.0f, 0.0f, 0.0f}; // their left is +x

void run(view::PlaneAttitude& attitude, Vec2 velocity, u32 bumps, f32 seconds) {
    for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
        attitude.update(velocity, bumps, Command::Left, 1.0f / 60.0f);
    }
}

} // namespace

TEST_CASE("flight rotation: angles in the plane's own terms, for a model facing +z") {
    const f32 angle = 0.3f;
    CHECK((view::flight_rotation(angle, 0.0f, 0.0f) * kLeftWing).y < -0.2f); // left wing down
    CHECK((view::flight_rotation(0.0f, angle, 0.0f) * kNose).y > 0.2f);      // nose up
    CHECK((view::flight_rotation(0.0f, 0.0f, angle) * kNose).x > 0.2f);      // nose left
    const Vec3 still = view::flight_rotation(0.0f, 0.0f, 0.0f) * kNose;
    CHECK(still.z == doctest::Approx(1.0f));
}

TEST_CASE("plane attitude: banks and turns into a sideways move, pitches into a climb") {
    view::PlaneAttitude attitude;
    const auto&         settings = attitude.settings();
    attitude.update({}, 0, Command::Left, 0.0f);
    CHECK(attitude.bank() == 0.0f);

    run(attitude, {settings.bank_speed, 0.0f}, 0, 2.0f); // to the left, at full speed
    CHECK(attitude.bank() == doctest::Approx(settings.max_bank).epsilon(0.01));
    CHECK(attitude.yaw() == doctest::Approx(settings.max_yaw).epsilon(0.01));
    CHECK(attitude.pitch() == doctest::Approx(0.0f));

    run(attitude, {-10.0f * settings.bank_speed, -settings.pitch_speed}, 0, 2.0f); // clamped
    CHECK(attitude.bank() == doctest::Approx(-settings.max_bank).epsilon(0.01));
    CHECK(attitude.pitch() == doctest::Approx(-settings.max_pitch).epsilon(0.01));

    run(attitude, {}, 0, 3.0f); // levels off once the move is over
    CHECK(attitude.bank() == doctest::Approx(0.0f).epsilon(0.001));
}

TEST_CASE("plane attitude: lags a little behind a sudden move") {
    view::PlaneAttitude attitude;
    attitude.update({}, 0, Command::Left, 0.0f);
    attitude.update({attitude.settings().bank_speed, 0.0f}, 0, Command::Left, 1.0f / 60.0f);
    CHECK(attitude.bank() > 0.0f);
    CHECK(attitude.bank() < 0.5f * attitude.settings().max_bank);
}

TEST_CASE("plane attitude: a move refused at the edge jolts the wings towards it") {
    view::PlaneAttitude attitude;
    attitude.update({}, 3, Command::Left, 0.0f); // old bumps: nothing
    attitude.update({}, 3, Command::Left, 0.05f);
    CHECK(attitude.bank() == 0.0f);

    attitude.update({}, 4, Command::Left, 0.05f);
    CHECK(attitude.bank() > 0.05f); // towards the left edge
    run(attitude, {}, 4, 3.0f);
    CHECK(attitude.bank() == doctest::Approx(0.0f).epsilon(0.001)); // and back

    attitude.update({}, 5, Command::Right, 0.05f);
    CHECK(attitude.bank() < -0.05f);
}

TEST_CASE("plane attitude: a bump against an obstacle jolts the wings the same way (C06)") {
    view::PlaneAttitude attitude;
    attitude.jolt(-1.0f); // hit on its right
    attitude.update({}, 0, Command::Left, 0.05f);
    CHECK(attitude.bank() < -0.05f);
    CHECK(attitude.pitch() > 0.0f);
}

TEST_CASE("plane attitude: frozen during a pause") {
    view::PlaneAttitude attitude;
    attitude.update({}, 0, Command::Left, 0.0f);
    attitude.update({100.0f, 50.0f}, 0, Command::Left, 0.05f);
    const f32 bank  = attitude.bank();
    const f32 pitch = attitude.pitch();
    attitude.update({100.0f, 50.0f}, 0, Command::Left, 0.0f);
    CHECK(attitude.bank() == bank);
    CHECK(attitude.pitch() == pitch);
}
