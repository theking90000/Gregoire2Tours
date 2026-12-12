#include <g2t/anim/smooth.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/hud.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <memory>
#include <numbers>
#include <utility>

namespace g2t::view {
namespace {

constexpr const UiStyle&   kStyle       = kUiStyle;
constexpr ui::ButtonId     kPauseButton = 0;
constexpr std::string_view kTimes       = "×"; // in the font's atlas (U+00D7)

// `value` written into `chars` after `prefix`; the length written.
template <usize N, typename T>
[[nodiscard]] usize format(std::array<char, N>& chars, std::string_view prefix, T value) noexcept {
    char* const start = std::ranges::copy(prefix, chars.data()).out;
    const auto  end   = std::to_chars(start, std::to_address(chars.end()), value).ptr;
    return static_cast<usize>(end - chars.data());
}

[[nodiscard]] ui::TextStyle text_style(f32 size, u32 color, ui::Digits digits) noexcept {
    const UiStyle::Text& text = kStyle.text;
    return {
        .size    = size,
        .color   = ui::rgba(color),
        .outline = {.width = text.outline.width, .color = ui::rgba(text.outline.color)},
        .shadow =
            {
                .offset   = text.shadow.offset,
                .softness = text.shadow.softness,
                .color    = ui::rgba(text.shadow.color, text.shadow.opacity),
            },
        .digits = digits,
    };
}

[[nodiscard]] ui::Outline outline(const UiStyle::Outline& style, f32 scale) noexcept {
    return {.width = style.width * scale, .color = ui::rgba(style.color)};
}

[[nodiscard]] ui::Outline outline(const UiStyle::FadedOutline& style, f32 scale) noexcept {
    return {.width = style.width * scale, .color = ui::rgba(style.color, style.opacity)};
}

[[nodiscard]] ui::DropShadow shadow(const UiStyle::DropShadow& style, f32 scale) noexcept {
    return {
        .offset = style.offset * scale,
        .blur   = style.blur * scale,
        .color  = ui::rgba(style.color, style.opacity),
    };
}

[[nodiscard]] ui::BoxStyle pill(const Rect& rect, f32 scale) noexcept {
    const UiStyle::Pill& style = kStyle.pill;
    return {
        .top    = ui::rgba(style.top, style.opacity),
        .bottom = ui::rgba(style.bottom, style.opacity),
        .radius = rect.size().y * 0.5f,
        .border = outline(style.border, scale),
        .shadow = shadow(style.shadow, scale),
    };
}

[[nodiscard]] ui::Digits digits_of(bool tabular) noexcept {
    return tabular ? ui::Digits::Tabular : ui::Digits::Proportional;
}

} // namespace

f32 Hud::Bump::scale(f32 amount) const noexcept {
    if (time.finished()) {
        return 1.0f;
    }
    return 1.0f + (amount * std::sin(std::numbers::pi_v<f32> * time.progress()));
}

Hud::Hud(ui::Font font, const HudTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning},
      multiplier_bump_{
          .time =
              {
                  .duration = kStyle.score.multiplier.bump.duration,
                  .elapsed  = kStyle.score.multiplier.bump.duration,
              },
      },
      coin_bump_{
          .time = {.duration = kStyle.coins.bump.duration, .elapsed = kStyle.coins.bump.duration},
      } {
}

HudInput Hud::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    return {
        .claimed = result.claimed,
        .command =
            result.pressed == kPauseButton ? std::optional(sim::Command::Pause) : std::nullopt,
    };
}

void Hud::update(const HudFrame& frame, f32 dt) noexcept {
    if (frame_) {
        if (frame.coins > frame_->coins) {
            coin_bump_.kick();
        }
        if (frame.multiplier != frame_->multiplier) {
            multiplier_bump_.kick();
        }
    }
    // The score rolls up to the game's, and drops at once (a new game).
    shown_score_ = frame_ && frame.score >= shown_score_
                       ? anim::damp(shown_score_, frame.score, tuning_.score_half_life, dt)
                       : frame.score;
    if (frame.score - shown_score_ < 0.5) {
        shown_score_ = frame.score; // the last point, which damping never reaches
    }
    resume_time_ = frame.paused ? std::fmod(resume_time_ + dt, kStyle.resume.pulse.period) : 0.0f;
    multiplier_bump_.time.update(dt);
    coin_bump_.time.update(dt);
    frame_ = frame;

    score_.size      = format(score_.chars, {}, static_cast<u64>(std::floor(shown_score_)));
    multiplier_.size = format(multiplier_.chars, kTimes, frame.multiplier);
    coins_.size      = format(coins_.chars, {}, frame.coins);
}

HudLayout Hud::layout_on(const ui::Screen& screen) const noexcept {
    const f32   scale  = screen.scale;
    const f32   margin = kStyle.margin * scale;
    const auto& score  = kStyle.score;
    const auto& coins  = kStyle.coins;

    const f32 score_content =
        ((score.star.size + score.star.gap + score.multiplier.gap) * scale) +
        ui::measure(font_, multiplier_.view(), score.multiplier.size * scale) +
        ui::measure(font_, score_.view(), score.size * scale, digits_of(score.tabular_digits));
    const Vec2 score_size{
        std::max(score.min_width * scale, score_content + (2.0f * score.padding * scale)),
        score.height * scale,
    };
    const f32 coins_content =
        ((coins.icon.size + coins.gap) * scale) +
        ui::measure(font_, coins_.view(), coins.size * scale, ui::Digits::Tabular);
    const Vec2 coins_size{
        std::max(coins.min_width * scale, coins_content + (2.0f * coins.padding * scale)),
        coins.height * scale,
    };

    HudLayout layout{.scale = scale};
    layout.score       = ui::anchored(screen.safe, ui::Anchor::TopRight, score_size, margin);
    layout.coins       = ui::below(layout.score, coins_size, kStyle.gap * scale, ui::Align::End);
    layout.pause       = ui::anchored(screen.safe, ui::Anchor::TopLeft,
                                      Vec2{kStyle.pause.size, kStyle.pause.size} * scale, margin);
    layout.pause_touch = inflated(layout.pause, tuning_.touch_slop * scale);

    // The slots in a column under the button, the first a gap and a half
    // under it (as in the mock-up).
    const Vec2 slot  = Vec2{kStyle.power_ups.size, kStyle.power_ups.size} * scale;
    Rect       above = layout.pause;
    f32        gap   = kStyle.gap * 1.5f * scale;
    for (Rect& place : layout.power_ups) {
        place = ui::below(above, slot, gap, ui::Align::Center);
        above = place;
        gap   = kStyle.power_ups.gap * scale;
    }
    return layout;
}

void Hud::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    if (!frame_) {
        return;
    }
    const bool paused = frame_->paused;
    layout_           = layout_on(screen);
    draw_score(screen);
    draw_coins(screen);
    draw_pause_button(screen);
    if (paused) {
        draw_resume(screen); // any touch resumes: the button is not touchable
    } else {
        buttons_.add(kPauseButton, screen.normalized(layout_.pause_touch));
    }
}

void Hud::line(std::string_view text, f32 x, f32 center_y, const ui::TextStyle& style,
               bool end) noexcept {
    const f32 width    = end ? ui::measure(font_, text, style.size, style.digits) : 0.0f;
    const f32 baseline = center_y + (font_.metrics().cap_height * style.size * 0.5f);
    static_cast<void>(batch_.text(font_, text, {x - width, baseline}, style));
}

void Hud::draw_score(const ui::Screen& screen) noexcept {
    const f32   scale    = screen.scale;
    const auto& score    = kStyle.score;
    const Rect& rect     = layout_.score;
    const f32   pulse    = multiplier_bump_.scale(score.multiplier.bump.amount);
    const f32   padding  = score.padding * scale;
    const f32   center_y = rect.center().y;

    batch_.box(rect, pill(rect, scale));
    const f32 star_size = score.star.size * scale;
    const f32 star_x    = rect.min.x + padding + (star_size * 0.5f);
    batch_.star({star_x, center_y}, star_size * pulse,
                {
                    .top     = ui::rgba(score.star.top),
                    .bottom  = ui::rgba(score.star.bottom),
                    .inner   = score.star.inner,
                    .outline = outline(score.star.outline, scale),
                });
    line(multiplier_.view(), star_x + (star_size * 0.5f) + (score.star.gap * scale), center_y,
         text_style(score.multiplier.size * scale * pulse, score.multiplier.color,
                    ui::Digits::Proportional),
         false);
    line(score_.view(), rect.max.x - padding, center_y,
         text_style(score.size * scale, kStyle.text.color, digits_of(score.tabular_digits)), true);
}

void Hud::draw_coins(const ui::Screen& screen) noexcept {
    const f32   scale   = screen.scale;
    const auto& coins   = kStyle.coins;
    const auto& icon    = coins.icon;
    const Rect& rect    = layout_.coins;
    const f32   pop     = coin_bump_.scale(coins.bump.amount);
    const f32   padding = coins.padding * scale;

    batch_.box(rect, pill(rect, scale));
    const f32 icon_size = icon.size * scale;
    batch_.coin(
        {rect.min.x + padding + (icon.offset * scale) + (icon_size * 0.5f), rect.center().y},
        icon_size * pop,
        {
            .rim     = ui::rgba(icon.rim),
            .disc    = ui::rgba(icon.disc),
            .groove  = ui::rgba(icon.groove),
            .star    = ui::rgba(icon.star),
            .outline = outline(icon.outline, scale),
        });
    line(coins_.view(), rect.max.x - padding, rect.center().y,
         text_style(coins.size * scale * pop, kStyle.text.color, ui::Digits::Tabular), true);
}

void Hud::draw_pause_button(const ui::Screen& screen) noexcept {
    const f32   scale  = screen.scale;
    const auto& button = kStyle.pause;
    const Rect& rect   = layout_.pause;
    // Held, the button sinks onto its shadow.
    const bool held = buttons_.held(kPauseButton);
    const Vec2 sink{0.0f, held ? button.shadow.offset * scale * 0.5f : 0.0f};
    const Rect face{.min = rect.min + sink, .max = rect.max + sink};
    batch_.box(face, {
                         .top     = ui::rgba(button.top),
                         .bottom  = ui::rgba(button.bottom),
                         .radius  = button.radius * scale,
                         .border  = outline(button.border, scale),
                         .outline = outline(button.outline, scale),
                         .shadow  = held ? ui::DropShadow{} : shadow(button.shadow, scale),
                         .sheen   = button.sheen.opacity,
                     });

    const auto& bars = button.bars;
    const Vec2  bar{bars.width * scale, bars.height * scale};
    const f32   apart = (bars.gap * scale + bar.x) * 0.5f; // from the centre to a bar's
    for (const f32 side : {-1.0f, 1.0f}) {
        const Vec2 center = face.center() + Vec2{side * apart, 0.0f};
        batch_.box({.min = center - (bar * 0.5f), .max = center + (bar * 0.5f)},
                   {
                       .top     = ui::rgba(bars.color),
                       .bottom  = ui::rgba(bars.color),
                       .radius  = bars.radius * scale,
                       .outline = outline(bars.outline, scale),
                   });
    }
}

void Hud::draw_resume(const ui::Screen& screen) noexcept {
    const auto& resume = kStyle.resume;
    const Rect  whole{.min = {}, .max = screen.size};
    batch_.box(whole, {
                          .top    = ui::rgba(resume.dim.color, resume.dim.opacity),
                          .bottom = ui::rgba(resume.dim.color, resume.dim.opacity),
                      });

    const f32 pulse = 1.0f + (resume.pulse.amount * std::sin(2.0f * std::numbers::pi_v<f32> *
                                                             resume_time_ / resume.pulse.period));
    const f32 size  = resume.size * screen.scale * pulse;
    // Shrunk to fit a narrow screen, margins kept.
    const f32  room   = screen.safe.size().x - (2.0f * kStyle.margin * screen.scale);
    const f32  width  = ui::measure(font_, resume.text, size);
    const f32  fit    = std::min(1.0f, room / width);
    const Vec2 center = screen.safe.center();
    line(resume.text, center.x - (width * fit * 0.5f), center.y,
         text_style(size * fit, kStyle.text.color, ui::Digits::Proportional), false);
}

} // namespace g2t::view
