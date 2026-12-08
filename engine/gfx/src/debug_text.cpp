#include <g2t/gfx/debug_text.hpp>
#include <g2t/gfx/device.hpp>

// clang-format off: sokol_debugtext.h needs sokol_gfx.h first.
#include <sokol_gfx.h>
#include <sokol_log.h>
#include <sokol_debugtext.h>
// clang-format on

#include <algorithm>

namespace g2t::gfx {

namespace {

constexpr int kFont = 0;

// The shadow's colour and offset (one font pixel down and right).
constexpr u32 kShadow       = 0x101418;
constexpr f32 kShadowOffset = 1.0f / DebugText::kGlyphSize; // in glyphs

void put(Vec2 cell, std::string_view line, u32 rgb) noexcept {
    sdtx_origin(cell.x, cell.y);
    sdtx_home();
    sdtx_color3b(static_cast<u8>((rgb >> 16u) & 0xFFu), static_cast<u8>((rgb >> 8u) & 0xFFu),
                 static_cast<u8>(rgb & 0xFFu));
    sdtx_putr(line.data(), static_cast<int>(line.size()));
}

} // namespace

DebugText::DebugText([[maybe_unused]] const Device& device) {
    sdtx_desc_t desc{};
    desc.fonts[kFont] = sdtx_font_oric(); // thick strokes: readable when small
    desc.logger.func  = slog_func;
    sdtx_setup(&desc);
}

DebugText::~DebugText() {
    sdtx_shutdown();
}

void DebugText::begin(Vec2 framebuffer, f32 scale) noexcept {
    scale_ = std::max(scale, 1.0f);
    sdtx_canvas(framebuffer.x / scale_, framebuffer.y / scale_);
    sdtx_font(kFont);
}

// Not const: it adds to the frame's text (sokol_debugtext's own state).
// NOLINTNEXTLINE(readability-make-member-function-const)
void DebugText::text(Vec2 position, std::string_view line, u32 rgb) noexcept {
    line            = line.substr(0, line.find('\n'));
    const Vec2 cell = position / glyph();
    put(cell + Vec2{kShadowOffset, kShadowOffset}, line, kShadow);
    put(cell, line, rgb);
}

void DebugText::draw() noexcept {
    sdtx_draw();
}

} // namespace g2t::gfx
