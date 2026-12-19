#include <g2t/view/debug_overlay.hpp>

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace g2t::view {

namespace {

// Two refreshes at 60 Hz, with a little slack for the clock's jitter.
constexpr f64 kHitchMs = 34.0;

// A glyph's size on screen, in points.
constexpr f32 kGlyphPoints = 12.0f;

template <typename... Args>
usize format_line(std::array<char, PerfText::kLineSize>& line, std::format_string<Args...> format,
                  Args&&... args) noexcept {
    const auto result = std::format_to_n(line.data(), static_cast<std::ptrdiff_t>(line.size()),
                                         format, std::forward<Args>(args)...);
    return std::min(static_cast<usize>(result.size), line.size());
}

} // namespace

PerfText format_perf(const RenderLive& live) noexcept {
    PerfText text;
    text.timing_size =
        format_line(text.timing, "{:.0f} fps  worst {:.1f} ms", live.fps, live.worst_ms);
    text.load_size = format_line(text.load, "{} draws  {:.1f}k tris", live.draw_calls,
                                 static_cast<f64>(live.triangles) / 1000.0);
    text.hitch     = live.worst_ms > kHitchMs;
    return text;
}

f32 debug_text_scale(f32 pixel_scale) noexcept {
    return std::max(1.0f, std::round(pixel_scale * kGlyphPoints / gfx::DebugText::kGlyphSize));
}

void DebugOverlay::draw(const RenderLive* perf, std::span<const std::string_view> lines, Rect safe,
                        Vec2 framebuffer, f32 pixel_scale, std::span<const ScreenText> labels,
                        std::span<const std::string_view> bottom) noexcept {
    if (perf == nullptr && lines.empty() && labels.empty() && bottom.empty()) {
        return;
    }
    text_.begin(framebuffer, debug_text_scale(pixel_scale));
    const f32 glyph = text_.glyph();
    const f32 line  = glyph * 1.5f;
    for (const ScreenText& label : labels) {
        text_.text(label.position * framebuffer, label.text, label.rgb);
    }
    // Half a glyph inside the safe area: clear of the rounded corners.
    Vec2 at = Vec2{safe.min.x * framebuffer.x, safe.min.y * framebuffer.y} +
              Vec2{glyph * 0.5f, glyph * 0.5f};
    if (perf != nullptr) {
        const PerfText perf_text = format_perf(*perf);
        text_.text(at, perf_text.timing_line(),
                   perf_text.hitch ? gfx::DebugText::kYellow : gfx::DebugText::kWhite);
        at.y += line;
        text_.text(at, perf_text.load_line(), gfx::DebugText::kWhite);
        at.y += line;
    }
    for (const std::string_view text : lines) {
        text_.text(at, text, gfx::DebugText::kWhite);
        at.y += line;
    }
    Vec2 low = Vec2{safe.min.x * framebuffer.x, safe.max.y * framebuffer.y} +
               Vec2{glyph * 0.5f, -glyph * 0.5f - line * static_cast<f32>(bottom.size())};
    for (const std::string_view text : bottom) {
        text_.text(low, text, gfx::DebugText::kWhite);
        low.y += line;
    }
    text_.draw();
}

} // namespace g2t::view
