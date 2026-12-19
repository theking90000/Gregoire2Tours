#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/mission_bricks.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>

namespace g2t::view {
namespace {

constexpr const MenuStyle::Missions& kStyle = kMenuStyle.missions;

constexpr std::array<std::string_view, 7> kWeekdays{
    "Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi",
};
constexpr std::array<std::string_view, 12> kMonths{
    "janvier", "février", "mars",      "avril",   "mai",      "juin",
    "juillet", "août",    "septembre", "octobre", "novembre", "décembre",
};

// A text being written into a TextLine, cut at its end.
struct Writer {
    TextLine line;

    void put(std::string_view text) noexcept {
        const usize count = std::min(text.size(), line.chars.size() - line.size);
        std::ranges::copy(text.substr(0, count),
                          std::next(line.chars.begin(), static_cast<std::ptrdiff_t>(line.size)));
        line.size += count;
    }
    // `value` with a space between thousands (« 1 500 », as describe()).
    void grouped(u64 value) noexcept {
        std::array<char, 24> digits{};
        const char* const    end =
            std::to_chars(digits.data(), std::to_address(digits.end()), value).ptr;
        const auto count = static_cast<usize>(end - digits.data());
        for (usize i = 0; i < count; ++i) {
            if (i > 0 && (count - i) % 3 == 0) {
                put(" ");
            }
            put({std::next(digits.data(), static_cast<std::ptrdiff_t>(i)), 1});
        }
    }
    // Kilometres, one decimal, « ,0 » dropped: « 1,8 », « 3 ».
    void kilometres(u64 metres) noexcept {
        const u64 tenths = (metres + 50) / 100;
        grouped(tenths / 10);
        if (tenths % 10 != 0) {
            put(",");
            grouped(tenths % 10);
        }
    }
};

} // namespace

MissionText MissionText::of(std::string_view text) noexcept {
    MissionText kept;
    usize       size = std::min(text.size(), kSize);
    // Never half a character: back to the start of the one cut.
    while (size < text.size() && size > 0 && (static_cast<u8>(text[size]) & 0xC0U) == 0x80U) {
        --size;
    }
    std::ranges::copy(text.substr(0, size), kept.chars.begin());
    kept.size = size;
    return kept;
}

f32 share_of(const MissionLine& line) noexcept {
    if (line.done) {
        return 1.0f;
    }
    return saturate(static_cast<f32>(line.value) / static_cast<f32>(std::max<u64>(line.goal, 1)));
}

TextLine count_text(const MissionLine& line) noexcept {
    Writer out;
    if (!line.distance) {
        out.grouped(line.value);
        out.put(" / ");
        out.grouped(line.goal);
    } else if (line.goal < 1000) {
        out.grouped(line.value);
        out.put(" / ");
        out.grouped(line.goal);
        out.put(" m");
    } else {
        out.kilometres(line.value);
        out.put(" / ");
        out.kilometres(line.goal);
        out.put(" km");
    }
    return out.line;
}

TextLine day_text(const Day& day) noexcept {
    Writer out;
    if (!is_valid(day)) {
        return out.line;
    }
    out.put(kWeekdays.at(weekday(day)));
    out.put(" ");
    out.grouped(day.day);
    if (day.day == 1) {
        out.put("er");
    }
    out.put(" ");
    out.put(kMonths.at(day.month - 1));
    return out.line;
}

void mission_star(ui::Batch& batch, Vec2 center, f32 size, bool lit, f32 alpha,
                  f32 scale) noexcept {
    const UiStyle::Star&   star = kUiStyle.score.star;
    const MenuStyle::Face& off  = kMenuStyle.settings.track.off;
    batch.star(
        center, size,
        ui::faded(
            ui::StarStyle{
                .top    = ui::rgba(lit ? star.top : off.top),
                .bottom = ui::rgba(lit ? star.bottom : off.bottom),
                .inner  = star.inner,
                .outline =
                    {
                        .width = star.outline.width * scale,
                        .color = ui::rgba(lit ? star.outline.color : kUiStyle.pause.outline.color),
                    },
            },
            alpha));
}

void progress_bar(ui::Batch& batch, const Rect& bar, f32 share, f32 alpha, f32 scale) noexcept {
    const MenuStyle::Face& off = kMenuStyle.settings.track.off;
    const MenuStyle::Face& on  = kMenuStyle.button.colors.green;
    const f32              h   = bar.size().y;
    batch.box(bar, ui::faded(
                       ui::BoxStyle{
                           .top    = ui::rgba(off.top),
                           .bottom = ui::rgba(off.bottom),
                           .radius = h * 0.5f,
                           .border = {.width = 1.5f * scale, .color = ui::rgba(off.border, 0.6f)},
                       },
                       alpha));
    if (share <= 0.0f) {
        return;
    }
    const f32 lit = std::max(h, bar.size().x * saturate(share));
    batch.box({.min = bar.min, .max = {bar.min.x + lit, bar.max.y}},
              ui::faded(
                  ui::BoxStyle{
                      .top    = ui::rgba(on.top),
                      .bottom = ui::rgba(on.bottom),
                      .radius = h * 0.5f,
                      .sheen  = kUiStyle.pause.sheen.opacity,
                  },
                  alpha));
}

f32 count_width(const ui::Font& font, std::span<const MissionLine> lines, f32 scale) noexcept {
    const f32 size  = kStyle.bar.count * scale;
    f32       width = 0.0f;
    for (const MissionLine& line : lines) {
        const TextLine count = count_text(line);
        width = std::max(width, ui::measure(font, line.done ? kStyle.done : count.view(), size,
                                            ui::Digits::Tabular));
    }
    return width;
}

void mission_row(ui::Batch& batch, const ui::Font& font, const Rect& rect, const MissionLine& line,
                 const MissionRowLook& look, f32 alpha, f32 scale) noexcept {
    const MenuStyle::MissionRow& row  = kStyle.row;
    const f32                    star = row.star * scale * (look.one_line ? 0.85f : 1.0f);
    const f32                    gap  = row.gap * scale;
    const f32                    cy   = rect.center().y;
    if (look.coin) {
        batch.coin({rect.min.x + (star * 0.5f), cy}, star, ui::faded(coin_style(scale), alpha));
    } else {
        mission_star(batch, {rect.min.x + (star * 0.5f), cy}, star, line.done, alpha, scale);
    }
    const f32 left  = rect.min.x + star + gap;
    const f32 width = rect.size().x - star - gap;

    // Two lines at most: shrunk (to 70 % at most) while it takes three.
    std::array<std::string_view, 3> lines{};
    f32                             size  = look.text_size;
    usize                           count = 1;
    lines.at(0)                           = line.text;
    if (!look.one_line) {
        count = std::min(ui::wrap(font, line.text, size, width, lines), lines.size());
        while (count > 2 && size > look.text_size * 0.7f) {
            size *= 0.92f;
            count = std::min(ui::wrap(font, line.text, size, width, lines), lines.size());
        }
    }
    const f32 line_h  = size * row.line_height;
    const f32 bar_h   = kStyle.bar.height * scale;
    const f32 bar_gap = look.bar_gap * scale;
    const f32 block   = (static_cast<f32>(count) * line_h) + bar_gap + bar_h;
    const f32 top     = rect.min.y + ((rect.size().y - block) * 0.5f);
    for (usize i = 0; i < std::min<usize>(count, 2); ++i) {
        const std::string_view text = lines.at(i);
        left_text(batch, font, text, {left, top + (line_h * (static_cast<f32>(i) + 0.5f))},
                  ui::faded(text_style(fitted_size(font, text, size, width)), alpha));
    }
    const f32      bar_y = top + (static_cast<f32>(count) * line_h) + bar_gap;
    const TextLine shown = count_text(line);
    progress_bar(batch,
                 {.min = {left, bar_y}, .max = {left + width - look.count_w - gap, bar_y + bar_h}},
                 share_of(line), alpha, scale);
    right_text(batch, font, line.done ? kStyle.done : shown.view(),
               {left + width, bar_y + (bar_h * 0.5f)},
               ui::faded(text_style(kStyle.bar.count * scale,
                                    line.done ? kMenuStyle.button.colors.green.top
                                              : kMenuStyle.label.color,
                                    ui::Digits::Tabular),
                         alpha));
}

void missions_header(ui::Batch& batch, const ui::Font& font, f32 left, f32 right, f32 y,
                     std::string_view series, std::string_view multiplier,
                     const MissionsHeaderLook& look, f32 alpha, f32 scale) noexcept {
    left_text(batch, font, series, {left, y},
              ui::faded(text_style(look.size, kMenuStyle.heading.color), alpha));
    const f32 width =
        right_text(batch, font, multiplier, {right, y},
                   ui::faded(text_style(look.multiplier, kUiStyle.score.multiplier.color), alpha));
    mission_star(batch, {right - width - (kUiStyle.score.star.gap * scale) - (look.star * 0.5f), y},
                 look.star, true, alpha, scale);
}

} // namespace g2t::view
