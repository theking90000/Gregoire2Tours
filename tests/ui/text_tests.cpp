#include <g2t/ui/text.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>

#include <array>
#include <string>
#include <string_view>
#include <vector>

using namespace g2t;
using testing::game_font;
using ui::Digits;

namespace {

// Every code point of `text`.
[[nodiscard]] std::vector<u32> code_points(std::string_view text) {
    std::vector<u32> codes;
    for (usize at = 0; at < text.size();) {
        codes.push_back(ui::decode_utf8(text, at));
    }
    return codes;
}

// A tiny font whose digits kern ('1' then '1': -0.1 em), unlike Titan One.
[[nodiscard]] ui::Font kerned_digits() {
    const auto font = ui::Font::parse(
        R"({"format":"g2t-font-atlas","version":1,"font":{},
            "atlas":{"image":"t.png","type":"sdf","width":64,"height":64,"size":48,
                     "distanceRange":16,"yOrigin":"top"},
            "metrics":{"lineHeight":1.2,"ascender":0.9,"descender":-0.2,"capHeight":0.7,"xHeight":0.5},
            "glyphs":[{"unicode":63,"advance":0.5},{"unicode":48,"advance":0.8},
                      {"unicode":49,"advance":0.4}],
            "kerning":[{"unicode1":49,"unicode2":49,"advance":-0.1}]})",
        "digits.json");
    REQUIRE(font.has_value());
    return *font;
}

struct Placed {
    u32 code = 0;
    f32 pen  = 0.0f;
};

[[nodiscard]] std::vector<Placed> placed(const ui::Font& font, std::string_view text, f32 size,
                                         Digits digits) {
    std::vector<Placed> glyphs;
    ui::layout_line(font, text, size, digits,
                    [&](const ui::Glyph& glyph, f32 pen) { glyphs.push_back({glyph.code, pen}); });
    return glyphs;
}

} // namespace

TEST_CASE("utf-8: one code point at a time") {
    CHECK(code_points("A ?") == std::vector<u32>{'A', ' ', '?'});
    CHECK(code_points("été") == std::vector<u32>{0xE9, 't', 0xE9});      // été
    CHECK(code_points("×3") == std::vector<u32>{0xD7, '3'});             // ×3
    CHECK(code_points("…€") == std::vector<u32>{0x2026, 0x20AC});        // …€
    CHECK(code_points("\xF0\x9F\x98\x80") == std::vector<u32>{0x1F600}); // an emoji
}

TEST_CASE("utf-8: a malformed sequence is one replacement character a byte") {
    CHECK(code_points("\x80"
                      "A") == std::vector<u32>{0xFFFD, 'A'}); // a lone continuation
    CHECK(code_points("\xC3") == std::vector<u32>{0xFFFD});   // cut short
    CHECK(code_points("\xC3"
                      "A") == std::vector<u32>{0xFFFD, 'A'});                       // not continued
    CHECK(code_points("\xC0\x80") == std::vector<u32>{0xFFFD, 0xFFFD});             // overlong
    CHECK(code_points("\xED\xA0\x80") == std::vector<u32>{0xFFFD, 0xFFFD, 0xFFFD}); // a surrogate
}

TEST_CASE("text: a line's width is its advances and its kerning, at its size") {
    const ui::Font& font = game_font().font;
    const f32       a    = font.glyph('A').advance;
    const f32       w    = font.glyph('W').advance;
    CHECK(ui::measure(font, "", 20.0f) == 0.0f);
    CHECK(ui::measure(font, "A", 20.0f) == doctest::Approx(a * 20.0f));
    CHECK(ui::measure(font, "WA", 20.0f) ==
          doctest::Approx((w + a + font.kerning('W', 'A')) * 20.0f));
    CHECK(ui::measure(font, "WA", 40.0f) == doctest::Approx(2.0f * ui::measure(font, "WA", 20.0f)));
    // Accents and the multiplication sign are in the font.
    CHECK(ui::measure(font, "×", 10.0f) == doctest::Approx(font.glyph(0xD7).advance * 10.0f));
    // A character the font lacks takes the question mark's place.
    CHECK(ui::measure(font, "中", 10.0f) == doctest::Approx(font.glyph('?').advance * 10.0f));
}

TEST_CASE("text: kerned glyphs are placed closer") {
    const ui::Font& font  = game_font().font;
    const auto      pairs = placed(font, "WA", 10.0f, Digits::Proportional);
    REQUIRE(pairs.size() == 2);
    CHECK(pairs[0].pen == 0.0f);
    CHECK(pairs[1].pen ==
          doctest::Approx((font.glyph('W').advance + font.kerning('W', 'A')) * 10.0f));
}

TEST_CASE("text: tabular digits are all as wide as the widest, centred in it") {
    const ui::Font& font  = game_font().font;
    const f32       digit = font.digit_advance() * 30.0f;
    CHECK(ui::measure(font, "1", 30.0f, Digits::Tabular) == doctest::Approx(digit));
    CHECK(ui::measure(font, "111", 30.0f, Digits::Tabular) ==
          doctest::Approx(ui::measure(font, "888", 30.0f, Digits::Tabular)));
    CHECK(ui::measure(font, "48210", 30.0f, Digits::Tabular) == doctest::Approx(5.0f * digit));
    // Proportional, a 1 is narrower than an 8.
    CHECK(ui::measure(font, "1", 30.0f) < ui::measure(font, "8", 30.0f));

    const auto ones = placed(font, "11", 30.0f, Digits::Tabular);
    REQUIRE(ones.size() == 2);
    const f32 centring = (font.digit_advance() - font.glyph('1').advance) * 0.5f * 30.0f;
    CHECK(ones[0].pen == doctest::Approx(centring));
    CHECK(ones[1].pen == doctest::Approx(digit + centring));
    // Other characters keep their own advance.
    CHECK(ui::measure(font, "×1", 30.0f, Digits::Tabular) ==
          doctest::Approx(font.glyph(0xD7).advance * 30.0f + digit));
}

TEST_CASE("text: tabular digits never kern with each other") {
    const ui::Font font = kerned_digits();
    CHECK(ui::measure(font, "11", 10.0f) == doctest::Approx((0.4f + 0.4f - 0.1f) * 10.0f));
    CHECK(ui::measure(font, "11", 10.0f, Digits::Tabular) == doctest::Approx(1.6f * 10.0f));
}

TEST_CASE("text: wrapping breaks at spaces, within the width") {
    const ui::Font&                 font  = game_font().font;
    constexpr std::string_view      kText = "Touchez pour reprendre";
    const f32                       width = ui::measure(font, "Touchez pour", 20.0f) + 1.0f;
    std::array<std::string_view, 4> lines;
    const usize                     count = ui::wrap(font, kText, 20.0f, width, lines);
    REQUIRE(count == 2);
    CHECK(lines[0] == "Touchez pour");
    CHECK(lines[1] == "reprendre");
    for (usize i = 0; i < count; ++i) {
        CHECK(ui::measure(font, lines[i], 20.0f) <= width);
    }
    // Wide enough: one line, untouched.
    CHECK(ui::wrap(font, kText, 20.0f, 10'000.0f, lines) == 1);
    CHECK(lines[0] == kText);
}

TEST_CASE("text: newlines, long words, many spaces, and too many lines") {
    const ui::Font&                 font = game_font().font;
    std::array<std::string_view, 3> lines;
    CHECK(ui::wrap(font, "Score\nPièces", 20.0f, 10'000.0f, lines) == 2);
    CHECK(lines[0] == "Score");
    CHECK(lines[1] == "Pièces");

    // A word wider than the width stays whole, on its own line.
    CHECK(ui::wrap(font, "a extraordinaire b", 20.0f, 30.0f, lines) == 3);
    CHECK(lines[0] == "a");
    CHECK(lines[1] == "extraordinaire");
    CHECK(lines[2] == "b");

    // The spaces at a break are dropped, those inside a line kept.
    CHECK(ui::wrap(font, "  un  deux  ", 20.0f, 10'000.0f, lines) == 1);
    CHECK(lines[0] == "un  deux");

    // An empty text, an empty paragraph: empty lines.
    CHECK(ui::wrap(font, "", 20.0f, 100.0f, lines) == 1);
    CHECK(lines[0].empty());
    CHECK(ui::wrap(font, "a\n\nb", 20.0f, 100.0f, lines) == 3);
    CHECK(lines[1].empty());

    // Lines past the room given are dropped.
    std::array<std::string_view, 2> two;
    CHECK(ui::wrap(font, "a\nb\nc\nd", 20.0f, 100.0f, two) == 2);
    CHECK(two[1] == "b");
}

TEST_CASE("text: measuring and wrapping never allocate") {
    const ui::Font&                 font = game_font().font;
    std::array<std::string_view, 4> lines;
    const usize                     before = testing::allocation_count();
    const f32   width = ui::measure(font, "Touchez pour reprendre ×3", 24.0f, Digits::Tabular);
    const usize count = ui::wrap(font, "Touchez pour reprendre", 24.0f, 150.0f, lines);
    CHECK(testing::allocation_count() == before);
    CHECK(width > 0.0f);
    CHECK(count > 1);
}
