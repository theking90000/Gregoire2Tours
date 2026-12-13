#include <g2t/ui/color.hpp>
#include <g2t/view/ui_bricks.hpp>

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

ui::BoxStyle veil() noexcept {
    const UiStyle::Tint& dim = kUiStyle.resume.dim;
    return {.top = ui::rgba(dim.color, dim.opacity), .bottom = ui::rgba(dim.color, dim.opacity)};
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

} // namespace g2t::view
