#pragma once

#include <g2t/core/types.hpp>
#include <g2t/ui/font.hpp>

#include <span>
#include <string_view>

namespace g2t::ui {

// How digits are spaced. Tabular: every digit takes the widest digit's
// advance, centred in it, without kerning between two digits, so a number
// does not shake as it rolls (C12, decision 14).
enum class Digits : u8 { Proportional, Tabular };

// The code point starting at `text[at]`, moving `at` past it. A malformed
// sequence gives U+FFFD and moves one byte (the font then draws its
// question mark). `at` must be inside `text`.
[[nodiscard]] u32 decode_utf8(std::string_view text, usize& at) noexcept;

[[nodiscard]] constexpr bool is_digit(u32 code) noexcept {
    return code >= '0' && code <= '9';
}

// Lays a line of UTF-8 text out at em size `size` (points): calls
// visit(glyph, pen) for each glyph, `pen` its pen position from the line's
// start in points, kerning applied; returns the line's width (the pen after
// the last glyph). Never allocates.
//
//     const f32 width = ui::layout_line(font, "×3", 24.0f, ui::Digits::Proportional,
//                                       [&](const ui::Glyph& glyph, f32 pen) { ... });
template <typename Visit>
f32 layout_line(const Font& font, std::string_view text, f32 size, Digits digits, Visit visit) {
    const bool tabular  = digits == Digits::Tabular;
    f32        pen      = 0.0f; // em
    u32        previous = 0;
    for (usize at = 0; at < text.size();) {
        const u32    code  = decode_utf8(text, at);
        const Glyph& glyph = font.glyph(code);
        const bool   digit = tabular && is_digit(code);
        if (previous != 0 && !(digit && is_digit(previous))) {
            pen += font.kerning(previous, code);
        }
        const f32 advance = digit ? font.digit_advance() : glyph.advance;
        visit(glyph, (pen + ((advance - glyph.advance) * 0.5f)) * size);
        pen += advance;
        previous = code;
    }
    return pen * size;
}

// The width of a line of text at em size `size`, in points.
[[nodiscard]] f32 measure(const Font& font, std::string_view text, f32 size,
                          Digits digits = Digits::Proportional) noexcept;

// Splits `text` into lines no wider than `width` points at em size `size`:
// at spaces, and at each '\n'. A word wider than `width` stays whole on a
// line of its own. The spaces where a line breaks are dropped. Writes views
// into `text` to `lines` and returns how many there are; lines past
// lines.size() are dropped. Never allocates.
//
//     std::array<std::string_view, 4> lines;
//     const usize count = ui::wrap(font, message, 24.0f, 300.0f, lines);
[[nodiscard]] usize wrap(const Font& font, std::string_view text, f32 size, f32 width,
                         std::span<std::string_view> lines) noexcept;

} // namespace g2t::ui
