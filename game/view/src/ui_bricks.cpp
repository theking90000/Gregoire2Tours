#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {
namespace {

// The pill's look at `opacity`, its corners of `radius` points.
[[nodiscard]] ui::BoxStyle pill_look(f32 radius, f32 opacity, f32 scale) noexcept {
    const UiStyle::Pill& style = kUiStyle.pill;
    return {
        .top    = ui::rgba(style.top, opacity),
        .bottom = ui::rgba(style.bottom, opacity),
        .radius = radius,
        .border = outline(style.border, scale),
        .shadow = shadow(style.shadow, scale),
    };
}

} // namespace

ui::Digits digits_of(bool tabular) noexcept {
    return tabular ? ui::Digits::Tabular : ui::Digits::Proportional;
}

ui::TextStyle text_style(f32 size, u32 color, ui::Digits digits,
                         const UiStyle::Outline& outline) noexcept {
    const UiStyle::TextShadow& shadow = kUiStyle.text.shadow;
    return {
        .size    = size,
        .color   = ui::rgba(color),
        .outline = {.width = outline.width, .color = ui::rgba(outline.color)},
        .shadow =
            {
                .offset   = shadow.offset,
                .softness = shadow.softness,
                .color    = ui::rgba(shadow.color, shadow.opacity),
            },
        .digits = digits,
    };
}

ui::TextStyle title_style(f32 size, ui::Digits digits, u32 top, u32 bottom) noexcept {
    const MenuStyle::Outline& outline = kMenuStyle.title.outline;
    return {
        .size    = size,
        .color   = ui::rgba(top),
        .bottom  = ui::rgba(bottom),
        .outline = {.width = outline.width, .color = ui::rgba(outline.color)},
        .digits  = digits,
    };
}

ui::TextStyle relief_style(f32 size, ui::Digits digits) noexcept {
    const MenuStyle::Outline& outline = kMenuStyle.title.outline;
    return {
        .size    = size,
        .color   = ui::rgba(outline.color),
        .outline = {.width = outline.width, .color = ui::rgba(outline.color)},
        .digits  = digits,
    };
}

ui::Outline outline(const UiStyle::Outline& style, f32 scale) noexcept {
    return {.width = style.width * scale, .color = ui::rgba(style.color)};
}

ui::Outline outline(const UiStyle::FadedOutline& style, f32 scale) noexcept {
    return {.width = style.width * scale, .color = ui::rgba(style.color, style.opacity)};
}

ui::DropShadow shadow(const UiStyle::DropShadow& style, f32 scale) noexcept {
    return {
        .offset = style.offset * scale,
        .blur   = style.blur * scale,
        .color  = ui::rgba(style.color, style.opacity),
    };
}

ui::BoxStyle pill(const Rect& rect, f32 scale) noexcept {
    return pill_look(rect.size().y * 0.5f, kUiStyle.pill.opacity, scale);
}

ui::BoxStyle panel(f32 scale) noexcept {
    return pill_look(kMenuStyle.panel.radius * scale, kMenuStyle.panel.opacity, scale);
}

ui::CoinStyle coin_style(f32 scale) noexcept {
    const UiStyle::CoinIcon& icon = kUiStyle.coins.icon;
    return {
        .rim     = ui::rgba(icon.rim),
        .disc    = ui::rgba(icon.disc),
        .groove  = ui::rgba(icon.groove),
        .star    = ui::rgba(icon.star),
        .outline = outline(icon.outline, scale),
    };
}

ui::IconStyle trophy_style(f32 scale) noexcept {
    const MenuStyle::Trophy& trophy = kMenuStyle.top_bar.trophy;
    return {
        .top     = ui::rgba(trophy.top),
        .bottom  = ui::rgba(trophy.bottom),
        .outline = outline(trophy.outline, scale),
    };
}

ui::BoxStyle veil() noexcept {
    const UiStyle::Tint& dim = kUiStyle.resume.dim;
    return {.top = ui::rgba(dim.color, dim.opacity), .bottom = ui::rgba(dim.color, dim.opacity)};
}

ui::BoxStyle flash_veil(f32 opacity) noexcept {
    constexpr u32 kWarmWhite = 0xFFF8EA;
    return {.top = ui::rgba(kWarmWhite, opacity), .bottom = ui::rgba(kWarmWhite, opacity)};
}

ButtonFace pause_face() noexcept {
    const UiStyle::PauseButton& pause = kUiStyle.pause;
    return {.top = pause.top, .bottom = pause.bottom, .border = pause.border};
}

ButtonFace menu_face(const MenuStyle::Face& face) noexcept {
    return {
        .top    = face.top,
        .bottom = face.bottom,
        .border = {.color = face.border, .width = kMenuStyle.button.border},
    };
}

ui::BoxStyle button(const ButtonFace& face, f32 radius, bool held, f32 scale) noexcept {
    const UiStyle::PauseButton& light = kUiStyle.pause;
    return {
        .top     = ui::rgba(face.top),
        .bottom  = ui::rgba(face.bottom),
        .radius  = radius,
        .border  = outline(face.border, scale),
        .outline = outline(light.outline, scale),
        .shadow  = held ? ui::DropShadow{} : shadow(light.shadow, scale),
        .sheen   = light.sheen.opacity,
    };
}

f32 button_sink(bool held, f32 share, f32 scale) noexcept {
    return held ? kUiStyle.pause.shadow.offset * scale * share : 0.0f;
}

Presence presence(f32 time, f32 enter, f32 leave, const Slide& slide) noexcept {
    const MenuStyle::Transition& transition = kMenuStyle.transition;
    const f32                    away       = slide.slide * slide.side;
    if (time < enter) {
        return {.alpha = 0.0f, .dy = away};
    }
    if (time >= leave) {
        const f32 gone = (time - leave) / transition.leave.duration;
        const f32 l    = anim::ease(transition.leave.ease, gone);
        // Not faded: whole until it is out of the screen.
        const f32 whole = gone >= 1.0f ? 0.0f : 1.0f;
        return {.alpha = slide.fade ? 1.0f - l : whole, .dy = l * away};
    }
    const f32 u = (time - enter) / transition.enter.duration;
    return {
        .alpha = saturate(u * 3.0f),
        .dy    = (1.0f - anim::ease(transition.enter.ease, u)) * away,
    };
}

Rect moved(Rect rect, f32 dy) noexcept {
    rect.min.y += dy;
    rect.max.y += dy;
    return rect;
}

Rect centred(Vec2 center, Vec2 size) noexcept {
    return {.min = center - (size * 0.5f), .max = center + (size * 0.5f)};
}

f32 beat(f32 clock, const MenuStyle::Pulse& pulse) noexcept {
    return 1.0f + (pulse.amount * std::sin(kTau * clock / pulse.period));
}

f32 beat_clock(f32 clock, f32 dt, const MenuStyle::Pulse& pulse) noexcept {
    return std::fmod(clock + dt, pulse.period);
}

void ScreenClock::update(GameScreen now, GameScreen before, f32 dt) noexcept {
    if (!started || now != screen || before != previous) {
        time = 0.0f;
    } else {
        time += dt;
    }
    started  = true;
    screen   = now;
    previous = before;
}

f32 fitted_size(f32 wanted, f32 width, f32 room) noexcept {
    return width > 0.0f ? std::min(wanted, wanted * room / width) : wanted;
}

f32 fitted_size(const ui::Font& font, std::string_view text, f32 wanted, f32 room,
                ui::Digits digits) noexcept {
    return fitted_size(wanted, ui::measure(font, text, wanted, digits), room);
}

void centred_text(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 center,
                  const ui::TextStyle& style) noexcept {
    const f32 width    = ui::measure(font, text, style.size, style.digits);
    const f32 baseline = center.y + (font.metrics().cap_height * style.size * 0.5f);
    static_cast<void>(batch.text(font, text, {center.x - (width * 0.5f), baseline}, style));
}

f32 left_text(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 at,
              const ui::TextStyle& style) noexcept {
    const f32 baseline = at.y + (font.metrics().cap_height * style.size * 0.5f);
    return batch.text(font, text, {at.x, baseline}, style);
}

f32 right_text(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 at,
               const ui::TextStyle& style) noexcept {
    const f32 width = ui::measure(font, text, style.size, style.digits);
    return left_text(batch, font, text, {at.x - width, at.y}, style);
}

void centred_title(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 center,
                   f32 size, f32 alpha, ui::Digits digits, f32 tilt) noexcept {
    if (alpha <= 0.0f) {
        return;
    }
    const MenuStyle::Title& look     = kMenuStyle.title;
    const f32               width    = ui::measure(font, text, size, digits);
    const f32               baseline = center.y + (font.metrics().cap_height * size * 0.5f);
    const Vec2              pen{center.x - (width * 0.5f), baseline};
    batch.rotated(radians(tilt), center, [&] {
        static_cast<void>(batch.text(font, text, pen + Vec2{0.0f, look.relief * size},
                                     ui::faded(relief_style(size, digits), alpha)));
        static_cast<void>(batch.text(font, text, pen, ui::faded(title_style(size, digits), alpha)));
    });
}

f32 square_size(bool big, f32 scale) noexcept {
    return (big ? kMenuStyle.button.big_size : kMenuStyle.button.size) * scale;
}

f32 label_hang(const ui::Font& font, bool big, f32 scale) noexcept {
    const MenuStyle::ButtonLabel& label = kMenuStyle.button.label;
    return (big ? label.big_size : label.size) * scale * font.metrics().cap_height * 0.6f;
}

void square_button(ui::Batch& batch, const ui::Font& font, const Rect& rect,
                   const SquareButton& button, bool held, f32 alpha, f32 scale) noexcept {
    if (alpha <= 0.0f) {
        return;
    }
    const MenuStyle::Button& style = kMenuStyle.button;
    const f32                size  = rect.size().x;
    const Rect               face  = moved(rect, button_sink(held, style.held.sink, scale));
    batch.box(
        face,
        ui::faded(view::button(menu_face(button.face), size * style.radius, held, scale), alpha));

    const ui::Rgba ink  = ui::rgba(style.icon.color, style.icon.opacity);
    const f32      icon = size * style.icon.size;
    batch.icon(button.icon, {face.center().x, face.min.y + (size * 0.44f)}, {icon, icon},
               ui::faded(ui::IconStyle{.top = ink, .bottom = ink}, alpha));

    // The label across the bottom edge, shrunk to fit under the button.
    const f32 wanted = (button.big ? style.label.big_size : style.label.size) * scale;
    const f32 room   = size + (style.gap * scale * kLabelRoom);
    const f32 label  = fitted_size(font, button.label, wanted, room);
    centred_text(batch, font, button.label, {face.center().x, face.max.y},
                 ui::faded(text_style(label, style.label.color, ui::Digits::Proportional,
                                      kMenuStyle.title.outline),
                           alpha));
}

f32 square_row(std::span<const SquareButton> buttons, Vec2 center, f32 scale,
               std::span<Rect> out) noexcept {
    const f32 gap   = kMenuStyle.button.gap * scale;
    f32       width = 0.0f;
    for (const SquareButton& button : buttons) {
        width += square_size(button.big, scale);
    }
    if (!buttons.empty()) {
        width += gap * static_cast<f32>(buttons.size() - 1);
    }
    f32 x = center.x - (width * 0.5f);
    for (usize i = 0; i < buttons.size() && i < out.size(); ++i) {
        const f32 size = square_size(buttons[i].big, scale);
        out[i]         = centred({x + (size * 0.5f), center.y}, {size, size});
        x += size + gap;
    }
    return width;
}

} // namespace g2t::view
