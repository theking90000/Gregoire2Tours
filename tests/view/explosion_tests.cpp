#include <g2t/view/explosion.hpp>
#include <g2t/view/particles.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using namespace g2t::view;

TEST_CASE("explosion: slowed down at first, back to full speed, never going back") {
    constexpr f32 kRate = 0.3f;
    constexpr f32 kRamp = 0.5f;
    CHECK(slowed_time(0.0f, kRate, kRamp) == 0.0f);
    CHECK(slowed_time(-1.0f, kRate, kRamp) == 0.0f);
    // At first at 30 % of the speed.
    CHECK(slowed_time(0.01f, kRate, kRamp) == doctest::Approx(0.01f * kRate).epsilon(0.05));
    // Over the ramp, the mean of the rates: 0.65 × 0.5 s.
    CHECK(slowed_time(kRamp, kRate, kRamp) == doctest::Approx(0.325f));
    // Then at full speed, 0.175 s behind.
    CHECK(slowed_time(1.5f, kRate, kRamp) == doctest::Approx(1.5f - 0.175f));
    f32 previous = 0.0f;
    for (int i = 0; i < 200; ++i) {
        const f32 now = slowed_time(0.01f * static_cast<f32>(i), kRate, kRamp);
        CHECK(now >= previous);
        previous = now;
    }
    CHECK(slowed_time(0.7f, kRate, 0.0f) == 0.7f); // no ramp: not slowed
}

TEST_CASE("explosion: a white flash that fades out in a tenth of a second") {
    const ExplosionLook look;
    CHECK(flash_opacity(0.0f, look) == doctest::Approx(look.flash_opacity));
    CHECK(flash_opacity(0.05f, look) < look.flash_opacity);
    CHECK(flash_opacity(0.05f, look) > 0.0f);
    CHECK(flash_opacity(0.1f, look) == 0.0f);
    CHECK(flash_opacity(1.0f, look) == 0.0f);
}

TEST_CASE("explosion: its looks fit the meshes, and it stays within the particle budget") {
    const ExplosionLook look;
    CHECK(anim::burst_looks(look.fireball) == look.fire.size());
    CHECK(anim::burst_looks(look.smoke_column) == look.smoke.size());
    CHECK(anim::burst_looks(look.debris_burst) == look.debris.size());
    CHECK(look.fire.size() <= ParticleMeshes::kMaxLooks);
    const u32 count = look.flare.count + look.fireball.count + look.smoke_column.count +
                      look.debris_burst.count + look.sparks.count;
    CHECK(count <= Particles::kBudget / 2); // room left for the coins, and C25
}
