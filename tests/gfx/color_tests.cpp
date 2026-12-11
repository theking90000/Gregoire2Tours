#include <g2t/gfx/color.hpp>

#include <doctest/doctest.h>

#include <initializer_list>

using namespace g2t;
using namespace g2t::gfx;

TEST_CASE("linear_to_srgb follows the sRGB transfer function") {
    CHECK(linear_to_srgb(0.0f) == 0.0f);
    CHECK(linear_to_srgb(1.0f) == 1.0f);
    CHECK(linear_to_srgb(0.001f) == doctest::Approx(0.01292f));             // linear toe
    CHECK(linear_to_srgb(0.18f) == doctest::Approx(0.4614f).epsilon(1e-3)); // mid grey
    CHECK(linear_to_srgb(0.5f) == doctest::Approx(0.7354f).epsilon(1e-3));
    CHECK(linear_to_srgb(-1.0f) == 0.0f);
    CHECK(linear_to_srgb(2.0f) == 1.0f);
}

TEST_CASE("srgb_to_linear undoes linear_to_srgb") {
    for (const f32 value : {0.0f, 0.002f, 0.04f, 0.2f, 0.5f, 0.9f, 1.0f}) {
        CHECK(srgb_to_linear(linear_to_srgb(value)) == doctest::Approx(value).epsilon(1e-4));
    }
}

TEST_CASE("srgb reads a hex colour into linear RGB") {
    const Color white = srgb(0xFFFFFF);
    CHECK(white.r == doctest::Approx(1.0f));
    const Color c = srgb(0x808080); // 128/255 encoded
    CHECK(c.g == doctest::Approx(0.2158f).epsilon(1e-3));
    CHECK(encode_srgb(c).b == doctest::Approx(128.0f / 255.0f).epsilon(1e-4));
}

TEST_CASE("srgb_code writes back the hex code srgb read (C16 T6)") {
    for (const u32 code : {0x000000u, 0xFFFFFFu, 0x87BFEBu, 0xF8D9B0u, 0x123456u}) {
        CHECK(srgb_code(srgb(code)) == code);
    }
    CHECK(srgb_code(Color{2.0f, -1.0f, 0.0f, 1.0f}) == 0xFF0000u); // clamped
}
