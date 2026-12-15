#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/debug_text.hpp>
#include <g2t/view/render_stats.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <span>
#include <string_view>
#include <utility>

namespace g2t::view {

// The performance counter's text (C19): two short lines, formatted without
// allocating.
//
//     60 fps  worst 18.3 ms
//     12 draws  45.2k tris
struct PerfText {
    static constexpr usize kLineSize = 40;

    std::array<char, kLineSize> timing{};
    usize                       timing_size = 0;
    std::array<char, kLineSize> load{};
    usize                       load_size = 0;
    // The worst frame missed two refreshes at 60 Hz: a hitch the player sees.
    bool hitch = false;

    [[nodiscard]] std::string_view timing_line() const noexcept {
        return {timing.data(), timing_size};
    }
    [[nodiscard]] std::string_view load_line() const noexcept { return {load.data(), load_size}; }
};

[[nodiscard]] PerfText format_perf(const RenderLive& live) noexcept;

// One line of debug text, formatted without allocating; cut when too long.
//
//     const TextLine line = text_line("touch {:.0f} ms", delay);
//     overlay.draw(..., {line.view()}, ...);
struct TextLine {
    static constexpr usize kSize = 48;

    std::array<char, kSize> chars{};
    usize                   size = 0;

    [[nodiscard]] std::string_view view() const noexcept { return {chars.data(), size}; }
};

template <typename... Args>
[[nodiscard]] TextLine text_line(std::format_string<Args...> format, Args&&... args) noexcept {
    TextLine   line;
    const auto result =
        std::format_to_n(line.chars.data(), static_cast<std::ptrdiff_t>(line.chars.size()), format,
                         std::forward<Args>(args)...);
    line.size = std::min(static_cast<usize>(result.size), line.chars.size());
    return line;
}

// How many times the 8-pixel font is scaled, for a screen of `pixel_scale`
// framebuffer pixels per point: about 12 points a glyph, whole pixels.
[[nodiscard]] f32 debug_text_scale(f32 pixel_scale) noexcept;

// Text placed anywhere on the screen: `position` normalized (0 to 1 from the
// top left, like platform::safe_rect()), the text's top-left corner.
struct ScreenText {
    Vec2             position;
    std::string_view text;
    u32              rgb = gfx::DebugText::kWhite;
};

// The debug tools' text over the frame (C19): the performance counter in the
// top-left corner of the safe area, then other lines (the debug keys' help
// and state) under it; and labels anywhere (the debug drawings' names of
// the segments). Created only when a debug option asks for it.
//
//     overlay.draw(&scene.stats().live(), lines, platform::safe_rect(),
//                  platform::framebuffer_size(), platform::pixel_scale());
class DebugOverlay {
public:
    explicit DebugOverlay(const gfx::Device& device) : text_(device) {}

    // Inside the frame's pass, after the scene. `perf`: the counter's
    // readings, or null to hide it. `labels` are drawn first, under the
    // lines. `bottom`: lines in the bottom-left corner of the safe area, the
    // last one lowest (C20: the performance report, clear of the menus).
    void draw(const RenderLive* perf, std::span<const std::string_view> lines, Rect safe,
              Vec2 framebuffer, f32 pixel_scale, std::span<const ScreenText> labels = {},
              std::span<const std::string_view> bottom = {}) noexcept;

private:
    gfx::DebugText text_;
};

} // namespace g2t::view
