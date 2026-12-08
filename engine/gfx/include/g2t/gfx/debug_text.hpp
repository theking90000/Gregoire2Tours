#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

#include <string_view>

namespace g2t::gfx {

class Device;

// Plain pixel-font text drawn over the frame (sokol_debugtext): the debug
// tools' counter and help line (C19), on every backend. Not for the
// player's interface (C12).
//
// Owns the sokol_debugtext context: create it only when text is wanted (it
// allocates its buffers and pipeline), after the Device, and destroy it
// before. Per frame: begin(), then text(), then draw() inside the pass.
//
//     text.begin(framebuffer, scale);
//     text.text({x, y}, "60 fps", gfx::DebugText::kWhite);
//     text.draw();
class DebugText {
public:
    // Glyphs are this many pixels square before scaling.
    static constexpr f32 kGlyphSize = 8.0f;

    // Colours as the screen shows them (sRGB, 0xRRGGBB): the text is not
    // lit, so it is not converted.
    static constexpr u32 kWhite  = 0xFFFFFF;
    static constexpr u32 kYellow = 0xFFE066;

    explicit DebugText(const Device& device);
    ~DebugText();

    DebugText(const DebugText&)            = delete;
    DebugText& operator=(const DebugText&) = delete;
    DebugText(DebugText&&)                 = delete;
    DebugText& operator=(DebugText&&)      = delete;

    // Starts this frame's text on a `framebuffer`-sized screen, each glyph
    // `scale` times its 8 pixels (a whole number keeps it sharp).
    void begin(Vec2 framebuffer, f32 scale) noexcept;

    // Writes one line at `position` (framebuffer pixels, top-left of the
    // first glyph) in `rgb`, over a dark shadow that keeps it readable on
    // the bright sky. Lines are cut at the first newline.
    void text(Vec2 position, std::string_view line, u32 rgb) noexcept;

    // Draws this frame's text; call inside the frame's pass, after the scene.
    void draw() noexcept;

    // The size of one glyph on screen, in framebuffer pixels.
    [[nodiscard]] f32 glyph() const noexcept { return kGlyphSize * scale_; }

private:
    f32 scale_ = 1.0f;
};

} // namespace g2t::gfx
