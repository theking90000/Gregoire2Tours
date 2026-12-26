#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/title_screen.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle& kStyle    = kMenuStyle;
constexpr ui::ButtonId     kNews     = 0;
constexpr ui::ButtonId     kSettings = 1;
constexpr ui::ButtonId     kHangar   = 2;
constexpr ui::ButtonId     kMissions = 3;
constexpr ui::ButtonId     kRanking  = 4;
constexpr ui::ButtonId     kUpgrades = 5;
// The « ×N » that changes (C37).
constexpr const MenuStyle::BadgeChange& kChange    = kMenuStyle.celebration.title;
constexpr u64                           kSparkSeed = 71; // the gallery's
constexpr auto                          kOrange    = kUiStyle.power_ups.kinds.afterburner;
constexpr MenuStyle::Face  kUpgradeFace{kOrange.top, kOrange.bottom, kUiStyle.tutorial.ivory};
constexpr std::string_view kUpgradeLabel = "Améliorations";

// « 2Tours » without its « 2 », drawn bigger in its own gradient.
[[nodiscard]] constexpr std::string_view logo_rest() noexcept {
    return kStyle.logo.lines[1].substr(kStyle.logo.accent.text.size());
}

} // namespace

TitleScreen::TitleScreen(ui::Font font, const TitleTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
}

TitleInput TitleScreen::feed(const input::Event& event) noexcept {
    const ui::ButtonResult result = buttons_.feed(event);
    if (!result.claimed && clock_.screen == GameScreen::Title) {
        if (event.type == input::EventType::PointerDown) {
            tapping_ = event.pointer;
        } else if ((event.type == input::EventType::PointerUp ||
                    event.type == input::EventType::PointerCancel) &&
                   tapping_ == event.pointer) {
            tapping_.reset();
        }
    }
    std::optional<FlowIntent> intent;
    if (result.pressed == kNews) {
        intent = FlowIntent::News;
    } else if (result.pressed == kSettings) {
        intent = FlowIntent::Settings;
    } else if (result.pressed == kHangar) {
        intent = FlowIntent::Shop;
    } else if (result.pressed == kUpgrades) {
        intent = FlowIntent::Upgrades;
    } else if (result.pressed == kMissions) {
        intent = FlowIntent::Missions;
    } else if (result.pressed == kRanking) {
        intent = FlowIntent::Ranking;
    }
    return {.claimed = result.claimed, .intent = intent};
}

void TitleScreen::update(GameScreen screen, GameScreen previous, const TitleFrame& frame,
                         f32 dt) noexcept {
    clock_.update(screen, previous, dt);
    online_ = frame.online;
    best_   = text_line("{}", frame.best); // no thousands separator (choice 12)
    coins_  = text_line("{}", frame.coins);
    badge_  = frame.multiplier > 0 ? text_line("×{}", frame.multiplier) : TextLine{};
    if (screen != GameScreen::Title) {
        tapping_.reset();
    }
    // C37: a series ended (the multiplier rose off the title) shows as the
    // title comes back from the end; a « Rejouer » drops it.
    cues_.clear();
    if (frame.multiplier != multiplier_) {
        if (multiplier_ > 0 && frame.multiplier > multiplier_ && screen != GameScreen::Title) {
            pending_ = multiplier_;
        }
        multiplier_ = frame.multiplier;
    }
    if (screen == GameScreen::Title && previous == GameScreen::Over && pending_) {
        const u32 from = pending_.value_or(0);
        pending_.reset();
        change_ = from;
        before_ = text_line("×{}", from);
    } else if (screen == GameScreen::Departure) {
        pending_.reset();
    }
    if (screen != GameScreen::Title || previous != GameScreen::Over) {
        change_.reset();
    } else if (change_ && clock_.time - dt < kChange.delay && clock_.time >= kChange.delay) {
        cues_.add(Cheer::Mission);
    }
    pulse_ = beat_clock(pulse_, dt, kStyle.tap_to_play.pulse);
}

std::optional<TitleScreen::Looks> TitleScreen::looks(f32 scale) const noexcept {
    constexpr f32 kNever = 1e9f;
    const f32     slide  = kStyle.transition.slide * scale;
    // Back from the shop, it arrives as the camera ends its glide (C15).
    const f32 t = clock_.screen == GameScreen::Title && clock_.previous == GameScreen::Shop
                      ? clock_.time - tuning_.after_shop
                      : clock_.time;
    switch (clock_.screen) {
    case GameScreen::Title: {
        const f32 far = tuning_.enter_slide * scale;
        return Looks{
            .bar  = presence(t, tuning_.bar_enter, kNever, {.side = -1.0f, .slide = slide}),
            .logo = presence(t, tuning_.logo_enter, kNever, {.side = -1.0f, .slide = far}),
            .tap  = presence(t, tuning_.tap_enter, kNever, {.side = 1.0f, .slide = slide}),
            .row  = presence(t, tuning_.row_enter, kNever, {.side = 1.0f, .slide = far}),
        };
    }
    case GameScreen::Departure:
        // Thrown off the screen at the tap, speeding up, without fading.
        if (clock_.previous != GameScreen::Title || t >= kStyle.transition.leave.duration) {
            return std::nullopt;
        }
        return Looks{
            .bar  = presence(t, -1.0f, 0.0f,
                             {.side = -1.0f, .slide = tuning_.bar_throw * scale, .fade = false}),
            .logo = presence(t, -1.0f, 0.0f,
                             {.side = -1.0f, .slide = tuning_.logo_throw * scale, .fade = false}),
            .tap  = presence(t, -1.0f, 0.0f,
                             {.side = 1.0f, .slide = tuning_.tap_throw * scale, .fade = false}),
            .row  = presence(t, -1.0f, 0.0f,
                             {.side = 1.0f, .slide = tuning_.row_throw * scale, .fade = false}),
        };
    case GameScreen::Ranking:
    case GameScreen::News:
    case GameScreen::Settings:
    case GameScreen::Missions:
    case GameScreen::Shop:
        // Leaving for the news (NewsScreen), the settings (SettingsScreen),
        // the missions (MissionsScreen, C31) or the shop, as the camera starts gliding to the
        // hangar (C15); back in the settings from the credits, it has left already.
        if (clock_.previous != GameScreen::Title || t >= kStyle.transition.leave.duration) {
            return std::nullopt;
        }
        return Looks{
            .bar  = presence(t, -1.0f, 0.0f, {.side = -1.0f, .slide = slide}),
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
    const f32 round = kStyle.top_bar.height * scale;
    layout.settings = {.min = layout.top_bar.min, .max = layout.top_bar.min + Vec2{round, round}};
    layout.settings_touch = inflated(layout.settings, tuning_.touch_slop * scale);

    // The best score and the coins (the mock-up's drawTopBar, without the
    // shop's « + »): an icon and a number in a pill each; the numbers shrink
    // when both pills do not fit beside the button (small phones).
    const MenuStyle::TopBar& bar  = kStyle.top_bar;
    const f32                pad  = bar.padding * scale;
    const f32                icon = bar.icon * scale;
    const f32                gap  = bar.gap * scale;
    const f32  fixed  = round + (2.0f * gap) + (2.0f * (pad + icon + gap)) + (2.0f * pad);
    const f32  wanted = bar.size * scale;
    const auto number = [&](f32 at) {
        return ui::measure(font_, best_.view(), at, ui::Digits::Tabular) +
               ui::measure(font_, coins_.view(), at, ui::Digits::Tabular);
    };
    layout.number_size    = fitted_size(wanted, number(wanted), layout.top_bar.size().x - fixed);
    const auto pill_width = [&](std::string_view text) {
        return pad + icon + gap +
               ui::measure(font_, text, layout.number_size, ui::Digits::Tabular) + pad;
    };
    const f32 best_x = layout.settings.max.x + gap;
    layout.best      = {
        .min = {best_x, layout.top_bar.min.y},
        .max = {best_x + pill_width(best_.view()), layout.top_bar.max.y},
    };
    layout.coins = {
        .min = {layout.top_bar.max.x - pill_width(coins_.view()), layout.top_bar.min.y},
        .max = layout.top_bar.max,
    };

    // Two rows sharing one size. Stop the touch margins halfway across the gaps.
    const f32  grid_gap = tuning_.grid_gap * scale;
    const f32  width    = std::min(column, tuning_.grid_width * scale);
    const f32  height   = wide ? tuning_.landscape_height : tuning_.button_height;
    const Vec2 cell{(width - grid_gap) * 0.5f, std::max(44.0f, height * scale)};
    const f32  left       = cx - width * 0.5f;
    const f32  right      = cx + grid_gap * 0.5f;
    const f32  lower      = area.max.y - margin - cell.y;
    const f32  upper      = lower - grid_gap - cell.y;
    const auto place      = [cell](Vec2 origin) { return Rect{origin, origin + cell}; };
    layout.missions       = place({left, upper});
    layout.news           = place({right, upper});
    layout.hangar         = place({left, lower});
    layout.upgrades       = place({right, lower});
    const f32 slop        = std::min(grid_gap * 0.5f, tuning_.touch_slop * scale);
    layout.missions_touch = inflated(layout.missions, slop);
    layout.news_touch     = inflated(layout.news, slop);
    layout.hangar_touch   = inflated(layout.hangar, slop);
    layout.upgrades_touch = inflated(layout.upgrades, slop);

    // Fit the longest label between the icon and the right padding.
    const f32 text_width =
        cell.x - cell.y * kStyle.button.icon.size - 3.0f * tuning_.button_padding * scale;
    layout.label_size =
        fitted_size(font_, kUpgradeLabel, kStyle.button.label.size * scale, text_width);
    if (badge_.size > 0) {
        // « ×N » in a small pill over « Missions »' top right corner (C31).
        const f32  h = tuning_.badge_height * scale;
        const f32  w = std::max(h, ui::measure(font_, badge_.view(), tuning_.badge_size * scale) +
                                       (tuning_.badge_padding * scale));
        const Vec2 at{
            layout.missions.max.x - w,
            layout.missions.min.y - (h * tuning_.badge_up),
        };
        layout.badge = {.min = at, .max = at + Vec2{w, h}};
    }

    const MenuStyle::TapToPlay& tap = kStyle.tap_to_play;
    const f32                   tap_size =
        fitted_size(font_, tap.text, tap.size * scale, column / (1.0f + tap.pulse.amount));
    const f32 tap_cy = upper - (tap.gap * scale) - (tap.size * scale * cap * 0.5f);
    layout.tap = centred({cx, tap_cy}, {ui::measure(font_, tap.text, tap_size), tap_size * cap});

    // From the top: the logo, as big as the room between the top bar and the
    // plane allows, then the ribbon.
    const MenuStyle::Logo& logo      = kStyle.logo;
    const f32              top       = layout.top_bar.max.y + (tuning_.logo_gap * scale);
    const f32              available = tap_cy - tap.size * scale - top;
    const f32              ribbon_scale =
        wide ? clamp(available / tuning_.ribbon_full_room, 0.5f * scale, scale) : scale;
    const f32 ribbon_space = (logo.ribbon.height + tuning_.ribbon_room) * ribbon_scale;
    const f32 room =
        wide ? available - ribbon_space
             : std::min(available - ribbon_space, extent.y * tuning_.portrait_logo_room);
    const f32 fitted = logo_size((wide ? logo.landscape_size : logo.size) * scale,
                                 column * tuning_.tilt_room, std::max(0.0f, room));
    // As in the gallery, measure the gap from the relief of the second line.
    const f32 bottom = top + fitted * (cap * logo.accent.scale * 0.9f + logo.line_gap +
                                       kStyle.title.relief + kStyle.title.outline.width);
    layout.logo_size = fitted;
    layout.logo      = {
        .min = {cx - (column * 0.5f), top},
        .max = {cx + (column * 0.5f), bottom},
    };

    const f32 ribbon_size = logo.ribbon.size * ribbon_scale;
    const f32 ribbon_w =
        ui::measure(font_, kRibbonText, ribbon_size) + (2.0f * logo.ribbon.padding * ribbon_scale);
    const f32 ribbon_top = bottom + tuning_.ribbon_gap * ribbon_scale;
    layout.ribbon        = {
        .min = {cx - (ribbon_w * 0.5f), ribbon_top},
        .max = {cx + (ribbon_w * 0.5f), ribbon_top + (logo.ribbon.height * ribbon_scale)},
    };
    return layout;
}

void TitleScreen::build(const ui::Screen& screen) noexcept {
    batch_.clear();
    sparks_.begin();
    buttons_.clear();
    layout_                         = layout_on(screen);
    const std::optional<Looks> look = looks(screen.scale);
    if (!look) {
        return;
    }
    draw_logo(look->logo.dy, look->logo.alpha);
    draw_tap(look->tap);
    draw_grid(look->row);
    draw_badge(look->row);
    draw_settings(look->bar);
    draw_numbers(look->bar);
    // Its buttons (back from the shop, once they show: they arrive late).
    const bool gliding = clock_.previous == GameScreen::Shop && clock_.time < tuning_.after_shop;
    if (clock_.screen == GameScreen::Title && !gliding) {
        buttons_.add(kMissions, screen.normalized(layout_.missions_touch));
        if (badge_.size > 0) {
            buttons_.add(kMissions, screen.normalized(layout_.badge));
        }
        buttons_.add(kUpgrades, screen.normalized(layout_.upgrades_touch));
        buttons_.add(kHangar, screen.normalized(layout_.hangar_touch));
        buttons_.add(kNews, screen.normalized(layout_.news_touch));
        buttons_.add(kSettings, screen.normalized(layout_.settings_touch));
        if (online_) {
            buttons_.add(kRanking, screen.normalized(layout_.best));
        }
    }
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
    const f32                size   = layout_.logo_size;
    const f32                tilt   = radians(look.tilt);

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
    const f32                scale  = layout_.ribbon.size().y / ribbon.height;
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
        centred_text(batch_, font_, kRibbonText, band.center(),
                     ui::faded(text_style(ribbon.size * scale), alpha));
    });
}

void TitleScreen::draw_tap(const Presence& look) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const MenuStyle::TapToPlay& tap   = kStyle.tap_to_play;
    const f32                   pulse = beat(pulse_, tap.pulse);
    const f32  press  = tapping_ && clock_.screen == GameScreen::Title ? tuning_.tap_press : 1.0f;
    const f32  size   = layout_.tap.size().y / font_.metrics().cap_height * pulse * press;
    const Vec2 center = layout_.tap.center() + Vec2{0.0f, look.dy};
    batch_.rotated(radians(tap.tilt), center, [&] {
        centred_text(batch_, font_, tap.text, center,
                     ui::faded(text_style(size, kUiStyle.text.color, ui::Digits::Proportional,
                                          kStyle.title.outline),
                               look.alpha));
    });
}

void TitleScreen::draw_grid(const Presence& look) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const auto&    style = kStyle.button;
    const f32      scale = layout_.scale;
    const f32      pad   = tuning_.button_padding * scale;
    const f32      size  = layout_.missions.size().y * style.icon.size;
    const ui::Rgba ink   = ui::rgba(style.icon.color, style.icon.opacity);
    const auto     text  = ui::faded(text_style(layout_.label_size, style.label.color,
                                                ui::Digits::Proportional, kStyle.title.outline),
                                     look.alpha);
    const auto draw = [&](ui::ButtonId id, Rect rect, const MenuStyle::Face& face, ui::Icon icon,
                          std::string_view label) {
        const bool held = clock_.screen == GameScreen::Title && buttons_.held(id);
        rect            = moved(rect, look.dy + button_sink(held, style.held.sink, scale));
        const f32 cy    = rect.center().y;
        batch_.box(rect,
                   ui::faded(button(menu_face(face), rect.size().y * style.radius, held, scale),
                             look.alpha));
        batch_.icon(icon, {rect.min.x + pad + size * 0.5f, cy}, {size, size},
                    ui::faded(ui::IconStyle{.top = ink, .bottom = ink}, look.alpha));
        centred_text(batch_, font_, label, {rect.center().x + (pad + size) * 0.5f, cy}, text);
    };
    draw(kMissions, layout_.missions, style.colors.green, ui::Icon::Flag, "Missions");
    draw(kNews, layout_.news, style.colors.violet, ui::Icon::List, "Nouveautés");
    draw(kHangar, layout_.hangar, style.colors.blue, ui::Icon::Plane, "Hangar");
    draw(kUpgrades, layout_.upgrades, kUpgradeFace, ui::Icon::Upgrade, kUpgradeLabel);
}

void TitleScreen::draw_badge(const Presence& look) noexcept {
    if (badge_.size == 0 || look.alpha <= 0.0f) {
        return;
    }
    // It sinks with its button.
    const f32  scale = layout_.scale;
    const bool held  = clock_.screen == GameScreen::Title && buttons_.held(kMissions);
    const Rect badge =
        moved(layout_.badge, look.dy + button_sink(held, kStyle.button.held.sink, scale));
    // C37: it swells and its number changes, the old one sliding up and
    // out, the new one up and in.
    const f32  since  = change_ ? clock_.time - kChange.delay : 1e9f;
    const f32  grow   = 1.0f + swell_of(kChange.swell, since);
    const Vec2 centre = badge.center();
    const Rect grown  = centred(centre, badge.size() * grow);
    const f32  size   = tuning_.badge_size * scale;
    const u32  color  = kUiStyle.score.multiplier.color;
    batch_.box(grown, ui::faded(pill(grown, scale), look.alpha));
    if (since < 0.0f) {
        centred_text(batch_, font_, before_.view(), centre,
                     ui::faded(text_style(size, color), look.alpha));
    } else if (since < kChange.flip.duration) {
        const f32 u     = anim::ease(kChange.flip.ease, since / kChange.flip.duration);
        const f32 shift = grown.size().y * 0.6f;
        centred_text(batch_, font_, before_.view(), centre - Vec2{0.0f, u * shift},
                     ui::faded(text_style(size * grow, color), look.alpha * (1.0f - u)));
        centred_text(batch_, font_, badge_.view(), centre + Vec2{0.0f, (1.0f - u) * shift},
                     ui::faded(text_style(size * grow, color), look.alpha * u));
    } else {
        centred_text(batch_, font_, badge_.view(), centre,
                     ui::faded(text_style(size * grow, color), look.alpha));
    }
    if (change_) {
        sparks_.draw(batch_, scale, kMenuStyle.celebration.sparks.chip, kSparkSeed, centre, since,
                     look.alpha);
    }
}

void TitleScreen::draw_settings(const Presence& look) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    // A round blue button, a white gear (the mock-up's top bar).
    const f32  scale = layout_.scale;
    const bool held  = clock_.screen == GameScreen::Title && buttons_.held(kSettings);
    const Rect face =
        moved(layout_.settings, look.dy + button_sink(held, kStyle.button.held.sink, scale));
    const f32 round = face.size().x * 0.5f;
    batch_.box(face, ui::faded(button(menu_face(kStyle.button.colors.blue), round, held, scale),
                               look.alpha));
    const f32 icon = kStyle.top_bar.icon * scale;
    batch_.icon(ui::Icon::Gear, face.center(), {icon, icon},
                ui::faded(
                    ui::IconStyle{
                        .top     = ui::rgba(0xFFFFFF),
                        .bottom  = ui::rgba(0xFFFFFF),
                        .outline = outline(kUiStyle.pause.outline, scale),
                    },
                    look.alpha));
}

void TitleScreen::draw_numbers(const Presence& look) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const MenuStyle::TopBar& bar    = kStyle.top_bar;
    const f32                scale  = layout_.scale;
    const f32                pad    = bar.padding * scale;
    const f32                icon   = bar.icon * scale;
    const f32                gap    = bar.gap * scale;
    const ui::TextStyle      digits = ui::faded(
        text_style(layout_.number_size, kUiStyle.text.color, ui::Digits::Tabular), look.alpha);

    // The best score: a trophy, the number against the pill's right end.
    const Rect best       = moved(layout_.best, look.dy);
    const auto background = online_ ? button(menu_face(kStyle.button.colors.blue),
                                             best.size().y * 0.5f, buttons_.held(kRanking), scale)
                                    : pill(best, scale);
    batch_.box(best, ui::faded(background, look.alpha));
    batch_.icon(ui::Icon::Trophy, {best.min.x + pad + (icon * 0.5f), best.center().y}, {icon, icon},
                ui::faded(trophy_style(scale), look.alpha));
    const f32 best_w = ui::measure(font_, best_.view(), layout_.number_size, ui::Digits::Tabular);
    centred_text(batch_, font_, best_.view(), {best.max.x - pad - (best_w * 0.5f), best.center().y},
                 digits);

    // The coins: our coin, the number after it.
    const Rect coins = moved(layout_.coins, look.dy);
    batch_.box(coins, ui::faded(pill(coins, scale), look.alpha));
    batch_.coin({coins.min.x + pad + (icon * 0.5f), coins.center().y}, icon,
                ui::faded(coin_style(scale), look.alpha));
    const f32 coins_w = ui::measure(font_, coins_.view(), layout_.number_size, ui::Digits::Tabular);
    centred_text(batch_, font_, coins_.view(),
                 {coins.min.x + pad + icon + gap + (coins_w * 0.5f), coins.center().y}, digits);
}

} // namespace g2t::view
