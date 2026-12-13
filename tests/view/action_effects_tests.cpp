#include <g2t/view/action_effects.hpp>
#include <g2t/view/particles.hpp>
#include <g2t/view/wing_trails.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using namespace g2t::view;
using sim::AirPhase;
using sim::Hop;

TEST_CASE("actions: a puff at a jump's take-off, at a landing, at a duck (C18)") {
    CHECK(hop_burst(Hop::None, Hop::Air, AirPhase::Rise) == ActionBurst::JumpPuff);
    CHECK(hop_burst(Hop::Air, Hop::None, AirPhase::Fall) == ActionBurst::LandPuff);
    CHECK(hop_burst(Hop::Air, Hop::Duck, AirPhase::Fall) == ActionBurst::LandPuff); // slammed
    CHECK(hop_burst(Hop::None, Hop::Duck, AirPhase::Fall) == ActionBurst::DuckPuff);
    // Nothing for the rest: off a roof's end, rising out of a duck, the same.
    CHECK_FALSE(hop_burst(Hop::None, Hop::Air, AirPhase::Fall));
    CHECK_FALSE(hop_burst(Hop::DuckHold, Hop::DuckUp, AirPhase::Fall));
    CHECK_FALSE(hop_burst(Hop::DuckUp, Hop::None, AirPhase::Fall));
    CHECK_FALSE(hop_burst(Hop::Air, Hop::Air, AirPhase::Rise));
}

TEST_CASE("actions: the bursts ride along with the plane, left behind slowly (C18)") {
    const Vec3d origin{3.0, -4.0, 1000.0};
    CHECK(riding(origin, 1000.0, 0.85f) == origin);
    const Vec3d later = riding(origin, 1100.0, 0.85f);
    CHECK(later.x == origin.x);
    CHECK(later.y == origin.y);
    CHECK(later.z == doctest::Approx(1085.0));
}

TEST_CASE("actions: small and brief, well within the particle budget (C18)") {
    const ActionLook look;
    for (const anim::BurstSettings& burst :
         {look.jump_puff, look.land_puff, look.duck_puff, look.sparks}) {
        CHECK(anim::burst_looks(burst) == 1); // one mesh each
        CHECK(anim::burst_duration(burst) <= 0.5f);
        CHECK(burst.count <= 16);
    }
    // Every emitted burst alive at once still fits.
    CHECK(Particles::kMaxEmitted * 16 <= Particles::kBudget);
}

TEST_CASE("wing trails: only in a move, the thicker the faster (C18)") {
    const WingTrailSettings settings;
    CHECK(trail_strength({}, false) == 0.0f);
    CHECK(trail_strength({settings.quiet_speed, 0.0f}, false) == 0.0f);
    CHECK(trail_strength({-settings.full_speed, 0.0f}, false) == 1.0f);
    CHECK(trail_strength({0.0f, settings.full_speed}, false) == 0.0f); // a ramp: none
    CHECK(trail_strength({0.0f, settings.full_speed}, true) == 1.0f);  // a jump
    const f32 half = 0.5f * (settings.quiet_speed + settings.full_speed);
    CHECK(trail_strength({half, 0.0f}, false) == doctest::Approx(0.5f));
}

TEST_CASE("wing trails: segments from the wingtips, thinner with age, gone after a while (C18)") {
    WingTrails trails;
    const auto segments = [&](Seconds now, f32* thickest = nullptr) {
        u32 count = 0;
        trails.draw(now, Vec3d{20.0, 0.0, now * 100.0}, Vec3d{-20.0, 0.0, now * 100.0},
                    [&](Vec3d from, Vec3d to, f32 thickness) {
                        ++count;
                        CHECK(to.z >= from.z);
                        if (thickest != nullptr && thickness > *thickest) {
                            *thickest = thickness;
                        }
                    });
        return count;
    };
    // A straight flight: nothing.
    for (int i = 0; i < 30; ++i) {
        const Seconds now = i / 60.0;
        trails.update(now, {20.0, 0.0, now * 100.0}, {-20.0, 0.0, now * 100.0}, 0.0f);
    }
    CHECK(segments(0.5) == 0);
    // A move: both wingtips leave a trail, in fixed memory.
    for (int i = 30; i < 300; ++i) {
        const Seconds now = i / 60.0;
        trails.update(now, {20.0, 0.0, now * 100.0}, {-20.0, 0.0, now * 100.0}, 1.0f);
    }
    f32       thickest = 0.0f;
    const u32 drawn    = segments(299 / 60.0, &thickest);
    CHECK(drawn > 0);
    CHECK(drawn % 2 == 0);
    CHECK(drawn <= 2 * WingTrails::kPoints);
    CHECK(thickest <= trails.settings().thickness);
    // Frozen in a pause: drawn again at the same time, the same.
    CHECK(segments(299 / 60.0) == drawn);
    // Once over, it fades out.
    CHECK(segments((299 / 60.0) + trails.settings().lifetime) == 0);
    // A new game: forgotten.
    trails.update(0.0, {}, {}, 0.0f);
    CHECK(segments(0.0) == 0);
}

TEST_CASE("wing trails: off with one setting (C18, decision 9 on trial)") {
    WingTrails trails{WingTrailSettings{.on = false}};
    for (int i = 0; i < 30; ++i) {
        trails.update(i / 60.0, {20.0, 0.0, i * 2.0}, {-20.0, 0.0, i * 2.0}, 1.0f);
    }
    u32 count = 0;
    trails.draw(0.5, {}, {}, [&](Vec3d, Vec3d, f32) { ++count; });
    CHECK(count == 0);
}
