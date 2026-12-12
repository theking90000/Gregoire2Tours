#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>

#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::ui {

// Why a font atlas could not be read: one readable line, file first.
struct FontError {
    std::string message;
};

// The font's vertical measures, in em, y up from the baseline.
struct FontMetrics {
    f32 line_height = 0.0f;
    f32 ascender    = 0.0f;
    f32 descender   = 0.0f; // negative: below the baseline
    f32 cap_height  = 0.0f;
    f32 x_height    = 0.0f;
};

// The atlas image the glyphs are cut from (a single-channel SDF, C12
// decision 11): its size in texels, how many texels an em spans, and the
// distance range: a texel value v means a signed distance to the outline
// of (v - 0.5) × distance_range texels, positive inside.
struct AtlasInfo {
    u32         width          = 0;
    u32         height         = 0;
    f32         texels_per_em  = 0.0f;
    f32         distance_range = 0.0f;
    std::string image; // the PNG's file name, next to the JSON
};

// A glyph's quad around its ink, in em from the pen on the baseline, y up
// (the SDF's margin included).
struct GlyphBounds {
    f32 left   = 0.0f;
    f32 bottom = 0.0f;
    f32 right  = 0.0f;
    f32 top    = 0.0f;
};

struct Glyph {
    u32 code    = 0;    // Unicode code point
    f32 advance = 0.0f; // em, to the next pen position
    // Only for a glyph with ink (not the space): its quad, and the same
    // quad in the atlas, normalized from the top left (texel for texel).
    bool        inked = false;
    GlyphBounds bounds{};
    Rect        uv{};
};

// A font of the interface: the metrics, glyphs and kerning of an atlas made
// by `just font-atlas` (tools/ui/font-atlas.mjs; format: the C12 sheet,
// « Interfaces »). CPU data only: the image goes to the GPU through
// ui::Renderer. Read once at startup; lookups never allocate.
//
//     auto font = ui::Font::parse(json, "fonts/titan-one.json");
//     const ui::Glyph& a = font->glyph('A');
class Font {
public:
    // Reads an atlas's JSON; `source` names it in the error messages.
    [[nodiscard]] static std::expected<Font, FontError> parse(std::string_view json,
                                                              std::string_view source);

    [[nodiscard]] const FontMetrics&     metrics() const noexcept { return metrics_; }
    [[nodiscard]] const AtlasInfo&       atlas() const noexcept { return atlas_; }
    [[nodiscard]] std::span<const Glyph> glyphs() const noexcept { return glyphs_; }

    // The glyph of `code`, or the question mark when the font lacks it.
    [[nodiscard]] const Glyph& glyph(u32 code) const noexcept;

    // Added to the first glyph's advance when `second` follows it, in em.
    [[nodiscard]] f32 kerning(u32 first, u32 second) const noexcept;

    // The widest digit's advance: every digit's, with tabular digits (C12,
    // decision 14).
    [[nodiscard]] f32 digit_advance() const noexcept { return digit_advance_; }

private:
    struct KerningPair {
        u64 pair    = 0; // first << 32 | second: one sorted key
        f32 advance = 0.0f;
    };

    Font() = default;

    FontMetrics              metrics_;
    AtlasInfo                atlas_;
    std::vector<Glyph>       glyphs_;  // sorted by code
    std::vector<KerningPair> kerning_; // sorted by pair
    usize                    fallback_      = 0;
    f32                      digit_advance_ = 0.0f;
};

// An atlas's image, one byte a texel (the signed distance), rows from the
// top.
struct FontImage {
    u32             width  = 0;
    u32             height = 0;
    std::vector<u8> texels;
};

// Decodes the atlas's PNG (8-bit grey); `source` names it in the error
// messages.
[[nodiscard]] std::expected<FontImage, FontError> decode_font_image(std::span<const std::byte> png,
                                                                    std::string_view source);

} // namespace g2t::ui
