#include <g2t/anim/ease.hpp>
#include <g2t/core/assert.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/settings_screen.hpp>

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

namespace g2t::view {
namespace {

constexpr const MenuStyle& kStyle = kMenuStyle;

constexpr ui::ButtonId kCredits     = 0;
constexpr ui::ButtonId kBack        = 1;
constexpr ui::ButtonId kQualityBack = 2; // the selector's left arrow
constexpr ui::ButtonId kQualityNext = 3; // its right arrow
constexpr ui::ButtonId kQuality     = 4; // the rest of its row: forward
constexpr ui::ButtonId kAccount     = 5;
constexpr std::array   kButtons{
    SquareButton{
        .face  = kStyle.button.colors.green,
        .icon  = ui::Icon::Person,
        .label = "Compte",
    },
    SquareButton{
        .face  = kStyle.button.colors.violet,
        .icon  = ui::Icon::List,
        .label = "Crédits",
    },
    SquareButton{
        .face  = kStyle.button.colors.blue,
        .icon  = ui::Icon::Back,
        .label = "Retour",
    },
};
constexpr std::string_view                           kTitle = "Réglages";
constexpr std::array<std::string_view, kSettingRows> kLabels{"Musique", "Effets", "Graphismes"};
static_assert(kMenuStyle.settings.selector.values.size() == kQualityChoices);

[[nodiscard]] constexpr bool is_slider(SettingRow row) noexcept {
    return row != SettingRow::Quality;
}

// An event the screen took: maybe a value changed, maybe a trial.
[[nodiscard]] SettingsInput taken(std::optional<SettingRow> changed = std::nullopt,
                                  bool                      trial   = false) noexcept {
    return {.claimed = true, .intent = std::nullopt, .changed = changed, .trial = trial};
}

[[nodiscard]] std::optional<SettingRow> if_changed(bool changed, SettingRow row) noexcept {
    return changed ? std::optional{row} : std::nullopt;
}

[[nodiscard]] constexpr usize index(SettingRow row) noexcept {
    return static_cast<usize>(row);
}

} // namespace

SettingsScreen::SettingsScreen(ui::Font font, const SettingsTuning& tuning)
    : font_{std::move(font)}, tuning_{tuning} {
    set_values(values_);
}

void SettingsScreen::set_values(const SettingsValues& values) noexcept {
    // At rest: the knobs at their levels.
    values_ = values;
    for (const SettingRow row : {SettingRow::Music, SettingRow::Effects}) {
        from_.at(index(row)) = static_cast<f32>(std::as_const(*this).level(row));
    }
    slid_.fill(kStyle.settings.track.slide.duration);
    quality_from_ = values.quality;
    quality_time_ = 1e9f;
}

void SettingsScreen::step_quality(i32 step) noexcept {
    const auto count = static_cast<i32>(kQualityChoices);
    const i32  at    = static_cast<i32>(values_.quality);
    quality_from_    = values_.quality;
    quality_dir_     = step;
    quality_time_    = 0.0f;
    values_.quality  = static_cast<QualityChoice>((((at + step) % count) + count) % count);
}

u8& SettingsScreen::level(SettingRow row) noexcept {
    G2T_ASSERT(is_slider(row));
    return row == SettingRow::Music ? values_.music : values_.effects;
}

u8 SettingsScreen::level(SettingRow row) const noexcept {
    return row == SettingRow::Music ? values_.music : values_.effects;
}

f32 SettingsScreen::knob(SettingRow row) const noexcept {
    if (!is_slider(row)) {
        return 0.0f;
    }
    if (drag_ && drag_->row == row && drag_->moved) {
        return drag_->level; // under the finger
    }
    const auto& slide = kStyle.settings.track.slide;
    const usize at    = index(row);
    const f32   u     = anim::ease(slide.ease, saturate(slid_.at(at) / slide.duration));
    return lerp(from_.at(at), static_cast<f32>(level(row)), u);
}

f32 SettingsScreen::along(SettingRow row, Vec2 points) const noexcept {
    const Vec2 span = layout_.notches.at(index(row));
    const f32  u    = span.y > span.x ? saturate((points.x - span.x) / (span.y - span.x)) : 0.0f;
    return u * static_cast<f32>(kTopLevel);
}

bool SettingsScreen::set_level(SettingRow row, u8 value, f32 from) noexcept {
    u8& now = level(row);
    if (value == now) {
        return false;
    }
    from_.at(index(row)) = from;
    slid_.at(index(row)) = 0.0f;
    now                  = value;
    return true;
}

SettingsInput SettingsScreen::feed(const input::Event& event) noexcept {
    const bool up = clock_.screen == GameScreen::Settings;
    if (!up && drag_) {
        drag_.reset(); // the screen left under the finger
    }
    if (up && event.is_pointer()) {
        const SettingsInput slider = feed_slider(event);
        if (slider.claimed) {
            return slider;
        }
    }
    if (up && event.type == input::EventType::KeyDown) {
        const SettingsInput key = feed_key(event);
        if (key.claimed) {
            return key;
        }
    }
    const ui::ButtonResult result = buttons_.feed(event);
    SettingsInput          input{
        .claimed = result.claimed,
        .intent  = std::nullopt,
        .changed = std::nullopt,
        .trial   = false,
    };
    if (result.pressed == kBack) {
        input.intent = FlowIntent::Back;
    } else if (result.pressed == kAccount) {
        input.intent = FlowIntent::Account;
    } else if (result.pressed == kCredits) {
        input.intent = FlowIntent::Credits;
    } else if (result.pressed == kQualityBack || result.pressed == kQualityNext ||
               result.pressed == kQuality) {
        step_quality(result.pressed == kQualityBack ? -1 : 1);
        chosen_       = SettingRow::Quality;
        input.changed = SettingRow::Quality;
    }
    return input;
}

SettingsInput SettingsScreen::feed_slider(const input::Event& event) noexcept {
    const Vec2 points = event.position * size_;
    if (event.type == input::EventType::PointerDown) {
        if (drag_) {
            return {};
        }
        for (usize i = 0; i < kSettingRows; ++i) {
            const auto row = static_cast<SettingRow>(i);
            if (!is_slider(row) || !layout_.touches.at(i).contains(points)) {
                continue;
            }
            const f32 at = along(row, points);
            drag_        = Drag{
                .row     = row,
                .kind    = event.kind,
                .pointer = event.pointer,
                .level   = at,
            };
            chosen_ = row;
            // A touch picks the nearest notch at once.
            const bool changed = set_level(row, static_cast<u8>(std::lround(at)), knob(row));
            return taken(if_changed(changed, row));
        }
        return {};
    }
    if (!drag_ || drag_->kind != event.kind || drag_->pointer != event.pointer) {
        return {};
    }
    const SettingRow row = drag_->row;
    if (event.type == input::EventType::PointerMove) {
        drag_->level = along(row, points);
        drag_->moved = true;
        // The level follows the finger from notch to notch (the knob does not slide meanwhile).
        const bool changed = set_level(row, static_cast<u8>(std::lround(drag_->level)), knob(row));
        return taken(if_changed(changed, row));
    }
    // Let go (or taken by the system): the knob slides from the finger to its notch.
    const f32 from = knob(row);
    drag_.reset();
    from_.at(index(row)) = from;
    slid_.at(index(row)) = 0.0f;
    return taken(std::nullopt, row == SettingRow::Effects);
}

SettingsInput SettingsScreen::feed_key(const input::Event& event) noexcept {
    const auto rows = static_cast<i32>(kSettingRows);
    const auto at   = static_cast<i32>(index(chosen_));
    switch (event.key) {
    case input::Key::Up:
    case input::Key::Down: {
        const i32 step = event.key == input::Key::Up ? -1 : 1;
        // The first key shows the row it changes, without moving.
        if (keyed_) {
            chosen_ = static_cast<SettingRow>(std::clamp(at + step, 0, rows - 1));
        }
        keyed_ = true;
        return taken();
    }
    case input::Key::Left:
    case input::Key::Right: {
        keyed_         = true;
        const i32 step = event.key == input::Key::Left ? -1 : 1;
        if (chosen_ == SettingRow::Quality) {
            if (event.repeat) {
                return taken(); // held: one step, not a round of shadow maps (C32 T5)
            }
            step_quality(step);
            return taken(chosen_);
        }
        const i32 value = std::clamp(i32{level(chosen_)} + step, 0, i32{kTopLevel});
        if (!set_level(chosen_, static_cast<u8>(value), knob(chosen_))) {
            return taken(); // at an end
        }
        return taken(chosen_, chosen_ == SettingRow::Effects);
    }
    default: return {};
    }
}

void SettingsScreen::update(GameScreen screen, GameScreen previous, f32 dt) noexcept {
    clock_.update(screen, previous, dt);
    if (screen == GameScreen::Settings && clock_.time == 0.0f && previous == GameScreen::Title) {
        keyed_  = false; // each visit from the title starts without the keys' mark
        chosen_ = SettingRow::Music;
    }
    for (f32& slid : slid_) {
        slid = std::min(slid + dt, kStyle.settings.track.slide.duration);
    }
    quality_time_ = std::min(quality_time_ + dt, 1e9f);
}

SettingsLayout SettingsScreen::layout_on(const ui::Screen& screen) const noexcept {
    const MenuStyle::Settings& look   = kStyle.settings;
    const f32                  scale  = screen.scale;
    const Rect                 area   = screen.safe;
    const f32                  margin = kUiStyle.margin * scale;
    const bool                 wide   = screen.size.x > screen.size.y;
    const f32                  cx =
        wide ? area.min.x + (area.size().x * tuning_.landscape_column_x) : area.center().x;

    SettingsLayout layout{
        .scale      = scale,
        .title_size = kStyle.title.size * scale * (wide ? look.wide_title : 1.0f),
    };
    layout.title = {cx, area.min.y + margin + (layout.title_size * tuning_.title_line)};

    // The panel: a row each, the labels in a column, the controls lined up.
    const f32 width =
        std::min(kStyle.panel.width * scale * (wide ? tuning_.wide_width : tuning_.width),
                 area.size().x - (2.0f * margin));
    const f32 pad = kStyle.panel.padding * scale;
    const f32 row = (wide ? look.row.wide_height : look.row.height) * scale;
    const f32 top = layout.title.y + (layout.title_size * tuning_.panel_below);
    layout.panel  = {
        .min = {cx - (width * 0.5f), top},
        .max = {cx + (width * 0.5f), top + (2.0f * pad) + (row * kSettingRows)},
    };
    const f32 inner = width - (2.0f * pad);
    f32       label = 0.0f;
    for (const std::string_view text : kLabels) {
        label = std::max(label, ui::measure(font_, text, look.row.size * scale));
    }
    layout.label_width = std::min(inner * tuning_.label_share, label);
    const f32 gap      = look.label_gap * scale;
    const f32 tx       = layout.panel.min.x + pad + layout.label_width + gap;
    const f32 th       = look.track.height * scale;
    const f32 inset    = look.track.inset * scale;
    const f32 knob     = th - (2.0f * inset);
    for (usize i = 0; i < kSettingRows; ++i) {
        const f32 y       = top + pad + (row * static_cast<f32>(i));
        layout.rows.at(i) = {
            .min = {layout.panel.min.x, y},
            .max = {layout.panel.max.x, y + row},
        };
        layout.tracks.at(i) = {
            .min = {tx, y + ((row - th) * 0.5f)},
            .max = {layout.panel.max.x - pad, y + ((row + th) * 0.5f)},
        };
        // The track and a little around it, the row's whole height: the
        // label is not part of it (a touch there would set the level to 0).
        layout.touches.at(i) = {
            .min = {tx - (gap * 0.5f), y},
            .max = {layout.panel.max.x, y + row},
        };
        const Rect& track    = layout.tracks.at(i);
        layout.notches.at(i) = {
            track.min.x + inset + (knob * 0.5f),
            track.max.x - inset - (knob * 0.5f),
        };
    }
    // The selector's arrows: a square of the track's height at each end.
    const Rect& selector = layout.tracks.at(index(SettingRow::Quality));
    layout.previous      = {.min = selector.min, .max = {selector.min.x + th, selector.max.y}};
    layout.next          = {.min = {selector.max.x - th, selector.min.y}, .max = selector.max};

    // The optional account button joins the existing row.
    const f32                         size = square_size(false, scale);
    std::array<Rect, kButtons.size()> placed{};
    const usize                       start = account_ ? 0 : 1;
    static_cast<void>(
        square_row(std::span(kButtons).subspan(start),
                   {cx, layout.panel.max.y + (tuning_.button_below * scale) + (size * 0.5f)}, scale,
                   std::span(placed).subspan(start)));
    if (account_) {
        layout.account       = placed[0];
        layout.account_touch = inflated(layout.account, tuning_.touch_slop * scale);
    }
    layout.credits       = placed[1];
    layout.back          = placed[2];
    layout.credits_touch = inflated(layout.credits, tuning_.touch_slop * scale);
    layout.back_touch    = inflated(layout.back, tuning_.touch_slop * scale);
    return layout;
}

void SettingsScreen::build(const ui::Screen& screen, bool account) noexcept {
    account_ = account;
    batch_.clear();
    buttons_.clear();
    size_   = screen.size;
    layout_ = layout_on(screen);

    const f32 t     = clock_.time;
    const f32 slide = kStyle.transition.slide * screen.scale;
    switch (clock_.screen) {
    case GameScreen::Settings:
        draw(presence(t, tuning_.enter, 1e9f, {.slide = slide}), true);
        if (account_) {
            buttons_.add(kAccount, screen.normalized(layout_.account_touch));
        }
        buttons_.add(kBack, screen.normalized(layout_.back_touch));
        buttons_.add(kCredits, screen.normalized(layout_.credits_touch));
        // The arrows first: a touch elsewhere on the row goes forward.
        buttons_.add(kQualityBack, screen.normalized(layout_.previous));
        buttons_.add(kQualityNext, screen.normalized(layout_.next));
        buttons_.add(kQuality, screen.normalized(layout_.rows.at(index(SettingRow::Quality))));
        return;
    case GameScreen::Title:
    case GameScreen::Account:
    case GameScreen::Credits:
        if (clock_.previous == GameScreen::Settings && t < kStyle.transition.leave.duration) {
            draw(presence(t, -1.0f, 0.0f, {.slide = slide}), false);
        }
        return;
    default: return;
    }
}

void SettingsScreen::draw(const Presence& look, bool touchable) noexcept {
    if (look.alpha <= 0.0f) {
        return;
    }
    const f32 scale = layout_.scale;
    centred_title(batch_, font_, kTitle, layout_.title + Vec2{0.0f, look.dy}, layout_.title_size,
                  look.alpha);

    batch_.box(moved(layout_.panel, look.dy), ui::faded(panel(scale), look.alpha));
    const f32 pad = kStyle.panel.padding * scale;
    const f32 cap = font_.metrics().cap_height;
    for (usize i = 0; i < kSettingRows; ++i) {
        const auto row  = static_cast<SettingRow>(i);
        const Rect area = moved(layout_.rows.at(i), look.dy);
        const f32  size = fitted_size(font_, kLabels.at(i), kStyle.settings.row.size * scale,
                                      layout_.label_width);
        // The row the keys change, once they are used: in the headings' yellow.
        const u32 color = keyed_ && chosen_ == row ? kStyle.heading.color : kUiStyle.text.color;
        const ui::TextStyle style = ui::faded(text_style(size, color), look.alpha);
        static_cast<void>(batch_.text(font_, kLabels.at(i),
                                      {area.min.x + pad, area.center().y + (cap * size * 0.5f)},
                                      style));
        const Rect track = moved(layout_.tracks.at(i), look.dy);
        if (!is_slider(row)) {
            i32 held = 0;
            if (touchable && buttons_.held(kQualityBack)) {
                held = -1;
            } else if (touchable && (buttons_.held(kQualityNext) || buttons_.held(kQuality))) {
                held = 1;
            }
            draw_selector(track, held, look.alpha);
            continue;
        }
        const bool held = touchable && drag_ && drag_->row == row;
        draw_slider(track, knob(row), held, look.alpha);
    }

    constexpr std::array kIds{kAccount, kCredits, kBack};
    const std::array     rects{layout_.account, layout_.credits, layout_.back};
    for (usize i = account_ ? 0 : 1; i < kButtons.size(); ++i) {
        const ui::ButtonId id   = kIds.at(i);
        const Rect&        rect = rects.at(i);
        square_button(batch_, font_, moved(rect, look.dy), kButtons.at(i),
                      touchable && buttons_.held(id), look.alpha, scale);
    }
}

void SettingsScreen::draw_slider(const Rect& track, f32 knob, bool held, f32 alpha) noexcept {
    const MenuStyle::Track&  look   = kStyle.settings.track;
    const MenuStyle::Slider& slider = kStyle.settings.slider;
    const f32                scale  = layout_.scale;
    const f32                th     = track.size().y;
    const f32                inset  = look.inset * scale;
    const f32                d      = th - (2.0f * inset);
    const f32                x0     = track.min.x + inset + (d * 0.5f);
    const f32                x1     = track.max.x - inset - (d * 0.5f);
    const f32                last   = static_cast<f32>(kTopLevel);
    const f32                kx     = lerp(x0, x1, saturate(knob / last));
    const f32                cy     = track.center().y;

    // The night blue track, then the green from its left end to past the
    // knob: it fades in over the first notch, none at 0 (the switch off).
    batch_.box(track, ui::faded(button(menu_face(look.off), th * 0.5f, false, scale), alpha));
    const f32 lit = saturate(knob);
    if (lit > 0.001f) {
        ui::BoxStyle green = button(menu_face(kStyle.button.colors.green), th * 0.5f, false, scale);
        green.outline      = {};
        green.shadow       = {};
        batch_.box({.min = track.min, .max = {kx + (d * 0.5f) + inset, track.max.y}},
                   ui::faded(green, lit * alpha));
    }
    // A dot at each notch.
    const f32 n = slider.notch.size * scale;
    for (u32 i = 0; i <= kTopLevel; ++i) {
        const f32             x = lerp(x0, x1, static_cast<f32>(i) / last);
        const MenuStyle::Dot& dot =
            static_cast<f32>(i) <= knob ? slider.notch.on : slider.notch.off;
        batch_.box(
            {.min = {x - (n * 0.5f), cy - (n * 0.5f)}, .max = {x + (n * 0.5f), cy + (n * 0.5f)}},
            ui::BoxStyle{
                .top    = ui::rgba(dot.color, dot.opacity * alpha),
                .bottom = ui::rgba(dot.color, dot.opacity * alpha),
                .radius = n * 0.5f,
            });
    }
    draw_knob({kx, cy}, d * (held ? slider.held.grow : 1.0f), alpha);
}

void SettingsScreen::draw_selector(const Rect& track, i32 held, f32 alpha) noexcept {
    const MenuStyle::Track&    look     = kStyle.settings.track;
    const MenuStyle::Selector& selector = kStyle.settings.selector;
    const f32                  scale    = layout_.scale;
    const f32                  th       = track.size().y;
    const f32                  inset    = look.inset * scale;
    const f32                  d        = th - (2.0f * inset);
    const f32                  cy       = track.center().y;
    batch_.box(track, ui::faded(button(menu_face(look.off), th * 0.5f, false, scale), alpha));

    // A white knob at each end, a dark arrow on it (the « play » icon,
    // turned half a turn for « back »); held, it sinks.
    const ui::Rgba ink = ui::rgba(selector.arrow.color, selector.arrow.opacity);
    for (const i32 side : {-1, 1}) {
        const f32 kx =
            side < 0 ? track.min.x + inset + (d * 0.5f) : track.max.x - inset - (d * 0.5f);
        const f32  sink = button_sink(held == side, kStyle.button.held.sink, scale);
        const Vec2 at{kx, cy + sink};
        draw_knob(at, d, alpha);
        const f32 icon = d * selector.arrow.size;
        batch_.rotated(side < 0 ? kPi : 0.0f, at, [&] {
            batch_.icon(ui::Icon::Play, at, {icon, icon},
                        ui::faded(ui::IconStyle{.top = ink, .bottom = ink}, alpha));
        });
    }

    // The value between the knobs; on a change the old one slides out, the new one in.
    const f32  room  = track.size().x - (2.0f * (inset + d)) - (2.0f * inset);
    const f32  shift = selector.shift * scale;
    const f32  u     = saturate(quality_time_ / look.slide.duration);
    const f32  k     = anim::ease(look.slide.ease, u);
    const auto dir   = static_cast<f32>(quality_dir_);
    const auto value = [&](QualityChoice choice, f32 dx, f32 seen) {
        if (seen <= 0.0f) {
            return;
        }
        const std::string_view text = selector.values.at(static_cast<usize>(choice));
        const f32              size = fitted_size(font_, text, selector.size * scale, room);
        centred_text(batch_, font_, text, {track.center().x + dx, cy},
                     ui::faded(text_style(size), alpha * seen));
    };
    value(values_.quality, (1.0f - k) * shift * dir, k);
    if (u < 1.0f) {
        value(quality_from_, -k * shift * dir, 1.0f - k);
    }
}

void SettingsScreen::draw_knob(Vec2 center, f32 size, f32 alpha) noexcept {
    const MenuStyle::Knob& look  = kStyle.settings.track.knob;
    const f32              scale = layout_.scale;
    const Vec2             half{size * 0.5f, size * 0.5f};
    batch_.box({.min = center - half, .max = center + half},
               ui::faded(
                   ui::BoxStyle{
                       .top    = ui::rgba(look.top),
                       .bottom = ui::rgba(look.bottom),
                       .radius = size * 0.5f,
                       .outline =
                           {
                               .width = kUiStyle.pause.outline.width * scale,
                               .color = ui::rgba(look.outline),
                           },
                       .shadow =
                           {
                               .offset = look.shadow.offset * scale,
                               .blur   = look.shadow.blur * scale,
                               .color  = ui::rgba(0x000000, look.shadow.opacity),
                           },
                   },
                   alpha));
}

} // namespace g2t::view
