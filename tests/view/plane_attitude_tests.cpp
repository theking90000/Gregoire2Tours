#include <g2t/sim/flight.hpp>
#include <g2t/view/plane_attitude.hpp>

#include <doctest/doctest.h>

#include <cmath>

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

TEST_CASE("plane life: light swells and a shiver growing with the speed, off at zero (C18)") {
    const view::PlaneLifeSettings settings;
    f32                           most_bank  = 0.0f;
    f32                           most_pitch = 0.0f;
    f32                           most_lift  = 0.0f;
    for (int i = 0; i < 6000; ++i) {
        const f32             time = 2.0f + (0.01f * static_cast<f32>(i));
        const view::PlaneLife life = view::plane_life(time, 1.0f, 1.0f, settings);
        most_bank                  = std::fmax(most_bank, std::fabs(life.bank));
        most_pitch                 = std::fmax(most_pitch, std::fabs(life.pitch));
        most_lift                  = std::fmax(most_lift, std::fabs(life.lift));
    }
    // It moves, within its swells and shiver.
    CHECK(most_bank > 0.5f * settings.bank);
    CHECK(most_bank <= settings.bank + settings.shiver_bank + 1e-5f);
    CHECK(most_pitch > 0.5f * settings.pitch);
    CHECK(most_pitch <= settings.pitch + 1e-5f);
    CHECK(most_lift > 0.5f * settings.lift);
    CHECK(most_lift <= settings.lift + settings.shiver_lift + 1e-5f);

    // The same for the same time; smooth from one frame to the next.
    const view::PlaneLife a = view::plane_life(12.3f, 0.5f, 1.0f, settings);
    const view::PlaneLife b = view::plane_life(12.3f, 0.5f, 1.0f, settings);
    CHECK(a.bank == b.bank);
    CHECK(a.lift == b.lift);
    const view::PlaneLife next = view::plane_life(12.3f + (1.0f / 60.0f), 0.5f, 1.0f, settings);
    CHECK(std::fabs(next.lift - a.lift) < 0.05f);

    // The shiver: none at the start speed.
    const view::PlaneLife   slow        = view::plane_life(12.3f, 0.0f, 1.0f, settings);
    view::PlaneLifeSettings swells_only = settings;
    swells_only.shiver_bank             = 0.0f;
    swells_only.shiver_lift             = 0.0f;
    const view::PlaneLife swells        = view::plane_life(12.3f, 1.0f, 1.0f, swells_only);
    CHECK(slow.bank == doctest::Approx(swells.bank));
    CHECK(slow.lift == doctest::Approx(swells.lift));

    // Calmed in a move, nothing before the flight, off with its amount.
    const view::PlaneLife calm = view::plane_life(12.3f, 0.5f, 0.0f, settings);
    CHECK(calm.bank == 0.0f);
    CHECK(calm.lift == 0.0f);
    CHECK(view::plane_life(0.0f, 1.0f, 1.0f, settings).lift == 0.0f);
    CHECK(std::fabs(view::plane_life(0.05f, 1.0f, 1.0f, settings).lift) < 0.05f); // grows in
    view::PlaneLifeSettings off = settings;
    off.amount                  = 0.0f;
    const view::PlaneLife none  = view::plane_life(12.3f, 1.0f, 1.0f, off);
    CHECK(none.bank == 0.0f);
    CHECK(none.pitch == 0.0f);
    CHECK(none.lift == 0.0f);
}

TEST_CASE("plane life: calmed during a lane change, back after it; frozen in a pause (C18)") {
    view::PlaneAttitude attitude;
    run(attitude, {}, 0, 1.0f);
    attitude.live(10.0f, 1.0f);
    const view::PlaneLife straight = attitude.life();
    CHECK(straight.lift != 0.0f);
    CHECK(attitude.rotation() != view::flight_rotation(0.0f, 0.0f, 0.0f)); // alive

    run(attitude, {attitude.settings().bank_speed, 0.0f}, 0, 0.1f); // a lane change
    attitude.live(10.0f, 1.0f);
    CHECK(attitude.life().lift == 0.0f);

    run(attitude, {}, 0, 0.1f); // coming back softly
    attitude.live(10.0f, 1.0f);
    CHECK(std::fabs(attitude.life().lift) > 0.0f);
    CHECK(std::fabs(attitude.life().lift) < std::fabs(straight.lift));
    run(attitude, {}, 0, 2.0f);
    attitude.live(10.0f, 1.0f);
    CHECK(attitude.life().lift == doctest::Approx(straight.lift).epsilon(0.01));

    // A pause: the same time, the same life.
    attitude.update({}, 0, Command::Left, 0.0f);
    attitude.live(10.0f, 1.0f);
    CHECK(attitude.life().lift == doctest::Approx(straight.lift).epsilon(0.01));
}

TEST_CASE("plane life: the view's only, the simulation's flight is unchanged (C18)") {
    // Two flights fed the same commands, one of them watched by a living
    // attitude every step: where the simulation puts the plane is the same,
    // to the bit.
    const sim::FlightSettings settings;
    sim::Flight               plain   = sim::Flight::start(settings);
    sim::Flight               watched = sim::Flight::start(settings);
    view::PlaneAttitude       attitude;
    for (int i = 0; i < 600; ++i) {
        if (i == 60 || i == 300) {
            plain.apply(Command::Left, settings);
            watched.apply(Command::Left, settings);
        }
        if (i == 180) {
            plain.apply(Command::Up, settings);
            watched.apply(Command::Up, settings);
        }
        plain.advance(1.0 / 60.0, settings);
        watched.advance(1.0 / 60.0, settings);
        attitude.update(watched.velocity, watched.edge_bumps, watched.last_bump, 1.0f / 60.0f);
        attitude.live(static_cast<f32>(watched.flying_time), watched.speed_factor(settings));
        CHECK(watched.x == plain.x);
        CHECK(watched.y == plain.y);
        CHECK(watched.distance == plain.distance);
    }
    CHECK(attitude.life().lift != 0.0f); // and it was alive
}
