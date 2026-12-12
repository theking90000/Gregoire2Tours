#include <g2t/ui/font.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>
#include <support/ui_data.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

using namespace g2t;
using testing::game_font;
using testing::near;

namespace {

// A font atlas's JSON, as `just font-atlas` writes it, with `glyphs` and
// `atlas` replaceable.
[[nodiscard]] std::string atlas_json(std::string_view glyphs = R"(
    {"unicode":32,"advance":0.25},
    {"unicode":63,"advance":0.5,"planeBounds":{"left":-0.1,"bottom":-0.2,"right":0.6,"top":0.9},
     "atlasBounds":{"left":10,"top":20,"right":30,"bottom":50}})",
                                     std::string_view atlas = R"("image":"test.png","type":"sdf",
    "width":100,"height":200,"size":48,"distanceRange":16,"yOrigin":"top")") {
    return std::string(R"({"format":"g2t-font-atlas","version":1,"font":{},"atlas":{)") +
           std::string(atlas) +
           R"(},"metrics":{"lineHeight":1.2,"ascender":0.9,"descender":-0.2,"capHeight":0.7,
           "xHeight":0.5},"glyphs":[)" +
           std::string(glyphs) + R"(],"kerning":[{"unicode1":63,"unicode2":32,"advance":-0.05}]})";
}

[[nodiscard]] std::string parse_error(const std::string& json) {
    const auto font = ui::Font::parse(json, "test.json");
    REQUIRE_FALSE(font.has_value());
    return font.has_value() ? std::string{} : font.error().message;
}

} // namespace

TEST_CASE("font: an atlas's metrics, glyphs and kerning") {
    const auto font = ui::Font::parse(atlas_json(), "test.json");
    REQUIRE(font.has_value());
    CHECK(font->atlas().width == 100);
    CHECK(font->atlas().height == 200);
    CHECK(font->atlas().texels_per_em == 48.0f);
    CHECK(font->atlas().distance_range == 16.0f);
    CHECK(font->atlas().image == "test.png");
    CHECK(font->metrics().cap_height == doctest::Approx(0.7f));
    CHECK(font->metrics().descender == doctest::Approx(-0.2f));

    const ui::Glyph& space = font->glyph(' ');
    CHECK(space.advance == 0.25f);
    CHECK_FALSE(space.inked);

    const ui::Glyph& mark = font->glyph('?');
    REQUIRE(mark.inked);
    CHECK(mark.bounds.left == doctest::Approx(-0.1f));
    CHECK(mark.bounds.top == doctest::Approx(0.9f));
    // The atlas's texels, normalized from the top left.
    CHECK(near(mark.uv.min, Vec2{0.1f, 0.1f}));
    CHECK(near(mark.uv.max, Vec2{0.3f, 0.25f}));

    CHECK(font->kerning('?', ' ') == doctest::Approx(-0.05f));
    CHECK(font->kerning(' ', '?') == 0.0f); // pairs are ordered
}

TEST_CASE("font: a missing glyph is drawn as the question mark") {
    const auto font = ui::Font::parse(atlas_json(), "test.json");
    REQUIRE(font.has_value());
    CHECK(&font->glyph('Z') == &font->glyph('?'));
    CHECK(&font->glyph(0x1F600) == &font->glyph('?'));
}

TEST_CASE("font: unreadable atlases say why, file first") {
    CHECK(parse_error("{").starts_with("test.json: not JSON"));
    CHECK(parse_error(R"({"format":"other","version":1})").find("not a font atlas") !=
          std::string::npos);
    CHECK(parse_error(atlas_json(R"({"unicode":32,"advance":0.25})")).find("question mark") !=
          std::string::npos);
    CHECK(parse_error(atlas_json(R"({"unicode":63})")) ==
          R"(test.json: "advance" should be a number)");
    CHECK(parse_error(atlas_json(R"({"unicode":63,"advance":0.5,"planeBounds":{}})"))
              .find("atlasBounds") != std::string::npos);
    CHECK(parse_error(atlas_json(R"({"unicode":63,"advance":0.5})", R"("type":"msdf")"))
              .find("SDF") != std::string::npos);
}

TEST_CASE("font: the game's font, Titan One") {
    const ui::Font& font = game_font().font;
    CHECK(font.atlas().image == "titan-one.png");
    CHECK(font.metrics().cap_height == doctest::Approx(0.71f));
    // The charter's characters are there (tools/ui/fonts.mjs, CHARSET).
    for (const u32 code : {
             u32{'A'},
             u32{'0'},
             u32{0xD7} /* × */,
             u32{0xE9} /* é */,
             u32{0x2026} /* … */,
             u32{0x20AC} /* € */,
         }) {
        CAPTURE(code);
        CHECK(font.glyph(code).code == code);
    }
    CHECK(font.kerning('W', 'A') == doctest::Approx(-0.13f));
    // Every digit as wide as the widest: 0.
    CHECK(font.digit_advance() == doctest::Approx(font.glyph('0').advance));
    for (u32 digit = '1'; digit <= '9'; ++digit) {
        CHECK(font.glyph(digit).advance <= font.digit_advance());
    }
}

TEST_CASE("font: each glyph's quad matches its texels in the atlas") {
    const ui::Font&      font  = game_font().font;
    const ui::AtlasInfo& atlas = font.atlas();
    usize                inked = 0;
    for (const ui::Glyph& glyph : font.glyphs()) {
        if (!glyph.inked) {
            continue;
        }
        ++inked;
        CAPTURE(glyph.code);
        const Vec2 texels =
            glyph.uv.size() * Vec2{static_cast<f32>(atlas.width), static_cast<f32>(atlas.height)};
        const f32 width  = (glyph.bounds.right - glyph.bounds.left) * atlas.texels_per_em;
        const f32 height = (glyph.bounds.top - glyph.bounds.bottom) * atlas.texels_per_em;
        CHECK(texels.x == doctest::Approx(width).epsilon(0.001));
        CHECK(texels.y == doctest::Approx(height).epsilon(0.001));
        CHECK(glyph.uv.min.x >= 0.0f);
        CHECK(glyph.uv.max.y <= 1.0f);
    }
    CHECK(inked > 100);
}

TEST_CASE("font: the atlas image, one byte a texel, outlines at mid-grey") {
    const ui::LoadedFont& loaded = game_font();
    const ui::FontImage&  image  = loaded.image;
    CHECK(image.width == loaded.font.atlas().width);
    CHECK(image.height == loaded.font.atlas().height);
    REQUIRE(image.texels.size() == static_cast<usize>(image.width) * image.height);
    // Inside a glyph's ink, far from its edge, the distance is positive;
    // the first texel is in the empty margin.
    const ui::Glyph& stem = loaded.font.glyph('I');
    const Vec2       middle =
        stem.uv.center() * Vec2{static_cast<f32>(image.width), static_cast<f32>(image.height)};
    const auto at = (static_cast<usize>(middle.y) * image.width) + static_cast<usize>(middle.x);
    CHECK(image.texels.at(at) > 128);
    CHECK(image.texels.front() < 64);
}

TEST_CASE("font: a file that is not a PNG") {
    const std::vector<std::byte> bytes(16, std::byte{0x42});
    const auto                   image = ui::decode_font_image(bytes, "fonts/broken.png");
    REQUIRE_FALSE(image.has_value());
    CHECK(image.error().message.starts_with("fonts/broken.png: not a PNG image"));
}
