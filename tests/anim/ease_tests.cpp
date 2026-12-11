#include <g2t/anim/ease.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using namespace g2t::anim;
using g2t::testing::near;

namespace {

constexpr Ease curve_at(usize index) {
    return static_cast<Ease>(index);
}

// The three variants of a family follow each other in the enum.
struct Family {
    const char* name;
    Ease        in;
    bool        monotonic;
};

constexpr Family kFamilies[] = {
    {"sine", Ease::SineIn, true},        {"quad", Ease::QuadIn, true},
    {"cubic", Ease::CubicIn, true},      {"quart", Ease::QuartIn, true},
    {"quint", Ease::QuintIn, true},      {"expo", Ease::ExpoIn, true},
    {"circ", Ease::CircIn, true},        {"back", Ease::BackIn, false},
    {"elastic", Ease::ElasticIn, false}, {"bounce", Ease::BounceIn, false},
};

Ease out_of(Ease in) {
    return static_cast<Ease>(static_cast<u8>(in) + 1);
}
Ease in_out_of(Ease in) {
    return static_cast<Ease>(static_cast<u8>(in) + 2);
}

constexpr int kSamples = 200;

f32 sample(int i) {
    return static_cast<f32>(i) / static_cast<f32>(kSamples);
}

} // namespace

TEST_CASE("every curve starts at 0 and ends at 1") {
    for (usize i = 0; i < kEaseCount; ++i) {
        CAPTURE(i);
        CHECK(near(ease(curve_at(i), 0.0f), 0.0f));
        CHECK(near(ease(curve_at(i), 1.0f), 1.0f));
    }
}

TEST_CASE("progress outside [0, 1] is clamped") {
    for (usize i = 0; i < kEaseCount; ++i) {
        CAPTURE(i);
        CHECK(near(ease(curve_at(i), -0.5f), 0.0f));
        CHECK(near(ease(curve_at(i), 1.5f), 1.0f));
    }
}

TEST_CASE("Out is In played backwards, and InOut is symmetric") {
    for (const Family& family : kFamilies) {
        CAPTURE(family.name);
        for (int i = 0; i <= kSamples; ++i) {
            const f32 t = sample(i);
            CAPTURE(t);
            CHECK(near(ease(out_of(family.in), t), 1.0f - ease(family.in, 1.0f - t), 1e-5f));
            CHECK(near(ease(in_out_of(family.in), t), 1.0f - ease(in_out_of(family.in), 1.0f - t),
                       1e-5f));
        }
        CHECK(near(ease(in_out_of(family.in), 0.5f), 0.5f));
    }
}

TEST_CASE("curves that should never go backwards do not") {
    for (const Family& family : kFamilies) {
        if (!family.monotonic) {
            continue;
        }
        CAPTURE(family.name);
        for (const Ease curve : {family.in, out_of(family.in), in_out_of(family.in)}) {
            for (int i = 1; i <= kSamples; ++i) {
                CHECK(ease(curve, sample(i)) >= ease(curve, sample(i - 1)));
            }
        }
    }
}

TEST_CASE("curves have the expected character") {
    CHECK(ease(Ease::Linear, 0.3f) == doctest::Approx(0.3f));
    CHECK(ease(Ease::QuadIn, 0.5f) == doctest::Approx(0.25f));
    CHECK(ease(Ease::CubicOut, 0.5f) == doctest::Approx(0.875f));
    CHECK(ease(Ease::BackIn, 0.2f) < 0.0f);                              // pulls back first
    CHECK(ease(Ease::BackOut, 0.8f) > 1.0f);                             // then overshoots
    CHECK(ease(Ease::ElasticOut, 0.2f) > 1.0f);                          // springs past the end
    CHECK(ease(Ease::BounceOut, 1.0f / 2.75f) == doctest::Approx(1.0f)); // first landing
    for (int i = 0; i <= kSamples; ++i) {
        CHECK(ease(Ease::BounceOut, sample(i)) <= 1.0f + 1e-6f); // never through the floor
    }
}

TEST_CASE("cubic_bezier behaves like CSS") {
    SUBCASE("the diagonal is linear") {
        const CubicBezier linear{0.0f, 0.0f, 1.0f, 1.0f};
        for (int i = 0; i <= kSamples; ++i) {
            CHECK(near(linear(sample(i)), sample(i), 1e-5f));
        }
    }
    SUBCASE("it starts at 0, ends at 1 and is symmetric when its points are") {
        CHECK(near(kCssEaseInOut(0.0f), 0.0f));
        CHECK(near(kCssEaseInOut(1.0f), 1.0f));
        CHECK(near(kCssEaseInOut(0.5f), 0.5f, 1e-5f));
        for (int i = 0; i <= kSamples; ++i) {
            const f32 t = sample(i);
            CHECK(near(kCssEaseInOut(t), 1.0f - kCssEaseInOut(1.0f - t), 1e-5f));
        }
    }
    SUBCASE("ease-in starts slowly, ease-out ends slowly") {
        CHECK(kCssEaseIn(0.25f) < 0.25f);
        CHECK(kCssEaseOut(0.75f) > 0.75f);
        // Reference value from browsers: cubic-bezier(0.25, 0.1, 0.25, 1) at 0.5.
        CHECK(kCssEase(0.5f) == doctest::Approx(0.8024f).epsilon(0.001));
    }
    SUBCASE("y may overshoot, like a back curve") {
        const CubicBezier overshoot{0.3f, 0.0f, 0.4f, 1.6f};
        CHECK(overshoot(0.8f) > 1.0f);
        CHECK(near(overshoot(1.0f), 1.0f));
    }
    SUBCASE("a nearly vertical curve still resolves") {
        const CubicBezier steep{0.0f, 1.0f, 0.0f, 1.0f};
        CHECK(steep(0.001f) > 0.0f);
        CHECK(steep(0.5f) <= 1.0f);
    }
}

TEST_CASE("ease: every curve has a name in data files, read back") {
    for (usize i = 0; i < kEaseCount; ++i) {
        const auto curve = static_cast<Ease>(i);
        CHECK(parse_ease(name(curve)) == curve);
    }
    CHECK(name(Ease::SineOut) == "sine-out");
    CHECK(name(Ease::BounceInOut) == "bounce-in-out");
    CHECK_FALSE(parse_ease("sine_out"));
}
