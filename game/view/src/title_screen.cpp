#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/title_screen.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle& kStyle        = kMenuStyle;
constexpr ui::ButtonId     kCredits      = 0;
constexpr ui::Icon         kCreditsIcon  = ui::Icon::List;
constexpr std::string_view kCreditsLabel = "Crédits";

// « 2Tours » without its « 2 », drawn bigger in its own gradient.
[[nodiscard]] constexpr std::string_view logo_rest() noexcept {
    return kStyle.logo.lines[1].substr(kStyle.logo.accent.text.size());
}

[[nodiscard]] Rect centred(Vec2 center, Vec2 size) noexcept {
    return {.min = center - (size * 0.5f), .max = center + (size * 0.5f)};
}

[[nodiscard]] Rect moved(Rect rect, f32 dy) noexcept {
    rect.min.y += dy;
    rect.max.y += dy;
    return rect;
}

} // namespace

TitleScreen::TitleScreen(ui::Font font, const TitleTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
}

TitleInput TitleScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    if (!result.claimed && screen_ == GameScreen::Title) {
        if (event.type == input::EventType::PointerDown) {
            tapping_ = event.pointer;
        } else if ((event.type == input::EventType::PointerUp ||
                    event.type == input::EventType::PointerCancel) &&
                   tapping_ == event.pointer) {
            tapping_.reset();
        }
    }
    return {
        .claimed = result.claimed,
        .intent  = result.pressed == kCredits ? std::optional(FlowIntent::Credits) : std::nullopt,
    };
}

void TitleScreen::update(GameScreen screen, GameScreen previous, f32 dt) noexcept {
    if (!updated_ || screen != screen_ || previous != previous_) {
        time_ = 0.0f;
    } else {
        time_ += dt;
    }
    if (screen != GameScreen::Title) {
        tapping_.reset();
    }
    updated_  = true;
    screen_   = screen;
    previous_ = previous;
    pulse_    = std::fmod(pulse_ + dt, kStyle.tap_to_play.pulse.period);
}

std::optional<TitleScreen::Looks> TitleScreen::looks(f32 scale) const noexcept {
    constexpr f32 kNever = 1e9f;
    const f32     t      = time_;
    const f32     slide  = kStyle.transition.slide * scale;
    switch (screen_) {
    case GameScreen::Title: {
        const f32 far = tuning_.enter_slide * scale;
        return Looks{
            .logo = presence(t, tuning_.logo_enter, kNever, {.side = -1.0f, .slide = far}),
            .tap  = presence(t, tuning_.tap_enter, kNever, {.side = 1.0f, .slide = slide}),
            .row  = presence(t, tuning_.row_enter, kNever, {.side = 1.0f, .slide = far}),
        };
    }
    case GameScreen::Departure:
        // Thrown off the screen at the tap, speeding up, without fading.
        if (previous_ != GameScreen::Title || t >= kStyle.transition.leave.duration) {
            return std::nullopt;
        }
        return Looks{
            .logo = presence(t, -1.0f, 0.0f,
                             {.side = -1.0f, .slide = tuning_.logo_throw * scale, .fade = false}),
            .tap  = presence(t, -1.0f, 0.0f,
                             {.side = 1.0f, .slide = tuning_.tap_throw * scale, .fade = false}),
            .row  = presence(t, -1.0f, 0.0f,
                             {.side = 1.0f, .slide = tuning_.row_throw * scale, .fade = false}),
        };
    case GameScreen::Credits:
        // Leaving for the credits (C13 T5 draws them).
        if (t >= kStyle.transition.leave.duration) {
            return std::nullopt;
        }
        return Looks{
            .logo = presence(t, -1.0f, 0.0f, {.side = -1.0f, .slide = slide}),
            .tap  = presence(t, -1.0f, 0.0f, {.side = 1.0f, .slide = slide}),
            .row  = presence(t, -1.0f, 0.0f, {.side = 1.0f, .slide = slide}),
        };
    default: return std::nullopt;
    }
}

f32 TitleScreen::logo_height(f32 size) const noexcept {
    const MenuStyle::Logo&  logo  = kStyle.logo;
    const MenuStyle::Title& title = kStyle.title;
    return size * ((font_.metrics().cap_height * logo.accent.scale) + logo.line_gap + title.relief +
                   (2.0f * title.outline.width));
}

f32 TitleScreen::logo_size(f32 size, f32 width, f32 height) const noexcept {
    const MenuStyle::Logo& logo   = kStyle.logo;
    const f32              first  = ui::measure(font_, logo.lines[0], size);
    const f32              second = ui::measure(font_, logo.accent.text, size * logo.accent.scale) +
                                    ui::measure(font_, logo_rest(), size);
    const f32              wide   = std::max(first, second) + (logo.shift * size);
    return std::min({size, size * width / wide, size * height / logo_height(size)});
}

TitleLayout TitleScreen::layout_on(const ui::Screen& screen) const noexcept {
    const f32  scale  = screen.scale;
    const Rect area   = screen.safe;
    const Vec2 extent = area.size();
    const f32  margin = kUiStyle.margin * scale;
    const bool wide   = screen.size.x > screen.size.y;
    const f32  cx = wide ? area.min.x + (extent.x * tuning_.landscape_column_x) : area.center().x;
    const f32  column =
        wide ? extent.x * tuning_.landscape_column_width : extent.x - (2.0f * margin);
    const f32 cap = font_.metrics().cap_height;

    TitleLayout layout{.scale = scale};
    layout.top_bar = {
        .min = {area.min.x + margin, area.min.y + margin},
        .max = {area.max.x - margin, area.min.y + margin + (kStyle.top_bar.height * scale)},
    };

    // From the bottom: the row, its labels hanging under it, then « Touchez
    // pour jouer ».
    const MenuStyle::Button& button = kStyle.button;
    const f32                size   = button.size * scale;
    const f32                hang   = button.label.size * scale * cap * 0.6f;
    const f32                row_cy = area.max.y - margin - hang - (size * 0.5f);
    layout.credits                  = centred({cx, row_cy}, {size, size});
    layout.credits_touch            = inflated(layout.credits, tuning_.touch_slop * scale);

    const MenuStyle::TapToPlay& tap = kStyle.tap_to_play;
    const f32                   tap_size =
        std::min(tap.size * scale,
                 tap.size * scale * column / ui::measure(font_, tap.text, tap.size * scale));
    const f32 tap_cy = row_cy - (size * 0.5f) - (tap.gap * scale) - (tap.size * scale * cap * 0.5f);
    layout.tap = centred({cx, tap_cy}, {ui::measure(font_, tap.text, tap_size), tap_size * cap});

    // From the top: the logo, as big as the room between the top bar and the
    // plane allows, then the ribbon.
    const MenuStyle::Logo& logo         = kStyle.logo;
    const f32              top          = layout.top_bar.max.y + (tuning_.logo_gap * scale);
    const f32              ribbon_space = (logo.ribbon.height + tuning_.ribbon_room) * scale;
    const f32              room         = wide ? tap_cy - (tap.size * scale) - top - ribbon_space
                                               : extent.y * tuning_.portrait_logo_room;
    const f32              fitted = logo_size((wide ? logo.landscape_size : logo.size) * scale,
                                              column * tuning_.tilt_room, room);
    layout.logo                   = {
        .min = {cx - (column * 0.5f), top},
        .max = {cx + (column * 0.5f), top + logo_height(fitted)},
    };

    const f32 ribbon_size = logo.ribbon.size * scale;
    const f32 ribbon_w =
        ui::measure(font_, kRibbonText, ribbon_size) + (2.0f * logo.ribbon.padding * scale);
    const f32 ribbon_top = layout.logo.max.y + (tuning_.ribbon_gap * scale);
    layout.ribbon        = {
        .min = {cx - (ribbon_w * 0.5f), ribbon_top},
        .max = {cx + (ribbon_w * 0.5f), ribbon_top + (logo.ribbon.height * scale)},
    };
    return layout;
}

void TitleScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    buttons_.clear();
    layout_                         = layout_on(screen);
    const std::optional<Looks> look = looks(screen.scale);
    if (!look) {
        return;
    }
    draw_logo(look->logo.dy, look->logo.alpha);
    draw_tap(look->tap);
    draw_credits(look->row);
    if (screen_ == GameScreen::Title) {
        buttons_.add(kCredits, screen.normalized(layout_.credits_touch));
    }
}

void TitleScreen::line(std::string_view text, Vec2 center, const ui::TextStyle& style,
                       f32 alpha) noexcept {
    const f32 width    = ui::measure(font_, text, style.size, style.digits);
    const f32 baseline = center.y + (font_.metrics().cap_height * style.size * 0.5f);
    static_cast<void>(
        batch_.text(font_, text, {center.x - (width * 0.5f), baseline}, ui::faded(style, alpha)));
}

void TitleScreen::title(std::span<const Part> parts, f32 x, f32 baseline, f32 alpha) noexcept {
    const f32 relief = kStyle.title.relief;
    f32       pen    = x;
    for (const Part& part : parts) {
        static_cast<void>(batch_.text(font_, part.text, {pen, baseline + (relief * part.size)},
                                      ui::faded(relief_style(part.size), alpha)));
        pen += ui::measure(font_, part.text, part.size);
    }
    pen = x;
    for (const Part& part : parts) {
        pen += batch_.text(
            font_, part.text, {pen, baseline},
            ui::faded(title_style(part.size, ui::Digits::Proportional, part.top, part.bottom),
                      alpha));
    }
}

void TitleScreen::draw_logo(f32 dy, f32 alpha) noexcept {
    if (alpha <= 0.0f) {
        return;
    }
    const MenuStyle::Logo&   logo   = kStyle.logo;
    const MenuStyle::Accent& accent = logo.accent;
    const MenuStyle::Title&  look   = kStyle.title;
    const f32                cap    = font_.metrics().cap_height;
    const f32                cx     = layout_.logo.center().x;
    const f32                top    = layout_.logo.min.y + dy;
    // The size the layout fitted, back from its height.
    const f32 size = layout_.logo.size().y / logo_height(1.0f);
    const f32 tilt = radians(look.tilt);

    const f32 first  = ui::measure(font_, logo.lines[0], size);
    const f32 second = ui::measure(font_, accent.text, size * accent.scale) +
                       ui::measure(font_, logo_rest(), size);
    const f32 base1  = top + (cap * size * accent.scale * 0.9f);
    const f32 base2  = base1 + (logo.line_gap * size);
    const f32 mid_y  = (base1 - (cap * size) + base2) * 0.5f;
    batch_.rotated(tilt, {cx, mid_y}, [&] {
        const std::array first_line{Part{logo.lines[0], size, look.top, look.bottom}};
        title(first_line, cx - ((first + (logo.shift * size)) * 0.5f), base1, alpha);
        const std::array second_line{
            Part{accent.text, size * accent.scale, accent.top, accent.bottom},
            Part{logo_rest(), size, look.top, look.bottom},
        };
        title(second_line, cx - ((second - (logo.shift * size)) * 0.5f), base2, alpha);
    });

    // The ribbon under it.
    const MenuStyle::Ribbon& ribbon = logo.ribbon;
    const f32                scale  = layout_.scale;
    const Rect               band   = moved(layout_.ribbon, dy);
    batch_.rotated(tilt, band.center(), [&] {
        batch_.icon(ui::Icon::Ribbon, band.center(), band.size(),
                    ui::faded(
                        ui::IconStyle{
                            .top     = ui::rgba(ribbon.top),
                            .bottom  = ui::rgba(ribbon.bottom),
                            .outline = outline(ribbon.outline, scale),
                        },
                        alpha));
        line(kRibbonText, band.center(), text_style(ribbon.size * scale), alpha);
    });
}

void TitleScreen::draw_tap(const Presence& look) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const MenuStyle::TapToPlay& tap = kStyle.tap_to_play;
    const f32 pulse = 1.0f + (tap.pulse.amount *
                              std::sin(2.0f * std::numbers::pi_v<f32> * pulse_ / tap.pulse.period));
    const f32 press = tapping_ && screen_ == GameScreen::Title ? tuning_.tap_press : 1.0f;
    const f32 size  = layout_.tap.size().y / font_.metrics().cap_height * pulse * press;
    const Vec2 center = layout_.tap.center() + Vec2{0.0f, look.dy};
    batch_.rotated(radians(tap.tilt), center, [&] {
        line(tap.text, center,
             text_style(size, kUiStyle.text.color, ui::Digits::Proportional, kStyle.title.outline),
             look.alpha);
    });
}

void TitleScreen::draw_credits(const Presence& look) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const MenuStyle::Button& button = kStyle.button;
    const f32                scale  = layout_.scale;
    const Rect               rect   = moved(layout_.credits, look.dy);
    const f32                size   = rect.size().x;
    const bool               held   = screen_ == GameScreen::Title && buttons_.held(kCredits);
    const f32                sink   = button_sink(held, button.held.sink, scale);
    const Rect               face   = moved(rect, sink);
    batch_.box(face, ui::faded(view::button(menu_face(button.colors.violet), size * button.radius,
                                            held, scale),
                               look.alpha));

    const ui::Rgba ink  = ui::rgba(button.icon.color, button.icon.opacity);
    const f32      icon = size * button.icon.size;
    batch_.icon(kCreditsIcon, {face.center().x, face.min.y + (size * 0.44f)}, {icon, icon},
                ui::faded(ui::IconStyle{.top = ink, .bottom = ink}, look.alpha));

    // The label across the bottom edge, shrunk to fit under the button.
    const f32 wanted = button.label.size * scale;
    const f32 room   = size + (button.gap * scale * tuning_.label_room);
    const f32 label  = std::min(wanted, wanted * room / ui::measure(font_, kCreditsLabel, wanted));
    line(kCreditsLabel, {face.center().x, face.max.y},
         text_style(label, button.label.color, ui::Digits::Proportional, kStyle.title.outline),
         look.alpha);
}

} // namespace g2t::view
